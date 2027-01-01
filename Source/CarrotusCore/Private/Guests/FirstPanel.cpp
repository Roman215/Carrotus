#include "FirstPanel.h"

#include "FirstJazzPictures.h"
#include "Guests/OpenFirstPanel.h"
#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Play/Panel.h"
#include "Jazz2/Mods/GameArt.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/PlayState.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Portrait.h"
#include "SecondGameFiles.h"

#include <algorithm>

namespace Carrotus
{
	TResult<std::unique_ptr<Jazz2::IPlayPanel>> OpenFirstPanel(const FInstalledEdition& FirstGame, const FGameFolder& SecondGame, const Jazz2::FAnimationLibrary& Animations)
	{
		const FGameFolder Folder = FirstGame.Files();
		TResult<Jazz1::FPanelPictures> Pictures = Jazz1::LoadPanelPictures(Folder);
		if (!Pictures)
		{
			return Pictures.Error();
		}
		// The panel's numbers are the same colours in all levels.
		const TResult<Jazz1::FBlocks> Blocks = Jazz1::LoadBlocks(Folder, "000");
		if (!Blocks)
		{
			return Blocks.Error();
		}
		// So are the letters', which every level is read with.
		const TResult<std::vector<uint8>> Program = Folder.Read(FirstGame.Program.filename().string());
		if (!Program)
		{
			return Program.Error();
		}
		const TResult<Jazz1::FProgramTables> Tables = Jazz1::ReadProgramTables(Program.Value());
		if (!Tables)
		{
			return Tables.Error();
		}
		const TResult<Jazz1::FPlayWorld> AnyLevel = Jazz1::LoadPlayWorld(Folder, Tables.Value(), 0, 0);
		if (!AnyLevel)
		{
			return AnyLevel.Error();
		}
		const TResult<FColourSet> FigureColours = Jazz2::ReadFigureColours(SecondGame);
		if (!FigureColours)
		{
			return FigureColours.Error();
		}
		const TResult<std::shared_ptr<const Jazz2::FAnimationSet>> Ammo = Animations.ReadSet(Jazz2::AnimationSet::Ammo);
		if (!Ammo)
		{
			return Ammo.Error();
		}
		FColourSet Colours;
		std::ranges::transform(Blocks.Value().Colours, Colours.begin(), Guests::InAllShades);
		const Guests::FWeaponWindows Windows = Guests::AddWeaponWindows(Pictures.Value(), Colours, *Ammo.Value(), FigureColours.Value());
		return std::unique_ptr<Jazz2::IPlayPanel>(std::make_unique<Guests::FFirstPanel>(
			std::move(Pictures.Value()), Windows, Guests::FFirstGreeting(AnyLevel.Value().Sprites, Tables.Value().Words.GetReady), Colours, FigureColours.Value()));
	}
}

namespace Carrotus::Guests
{
	namespace
	{
		constexpr int32 StepsASecond = 70;
		constexpr int32 Toaster = 5;
		/** The second game counts the flames of one shot. */
		constexpr int32 FlamesOfShot = 32;

		/** The first game's health in which its panel has a look for each of the second one's hearts. */
		int16 HealthOf(int32 Hearts)
		{
			constexpr int32 HealthOfHeart = 8;
			constexpr int32 MostHearts = 5;
			return static_cast<int16>(Hearts > 0 ? (std::min(Hearts, MostHearts) - 1) * HealthOfHeart : -1);
		}
	}

	FFirstPanel::FFirstPanel(Jazz1::FPanelPictures InPictures, const FWeaponWindows& InWindows, FFirstGreeting InGreeting, const FColourSet& InColours, const FColourSet& InFigureColours)
		: Pictures(std::move(InPictures))
		, Windows(InWindows)
		, Greeting(std::move(InGreeting))
		, OwnColours(InColours)
		, FigureColours(InFigureColours)
		, Faces{FPanelFace(Jazz2::Character::Jazz), FPanelFace(Jazz2::Character::Spaz), FPanelFace(Jazz2::Character::Lori)}
	{
		State.Difficulty = Jazz1::EDifficulty::Easy;
	}

	void FFirstPanel::PutOn(FImageSheet& Sheet, const Jazz2::FLook* Look)
	{
		Images = Jazz1::FPanelImages(Sheet, Pictures);
		for (FPanelFace& Face : Faces)
		{
			Face.PutOn(Sheet);
		}
		FaceOfLook.reset();
		if (const std::shared_ptr<const Jazz2::FAnimationSet> Theirs = Look != nullptr ? Look->Find(Jazz2::AnimationSet::Explosions) : nullptr)
		{
			FaceOfLook.emplace(Look->Character);
			FaceOfLook->Take(PortraitOf(*Theirs, Look->Character), Look->Colours.In(FigureColours));
			FaceOfLook->PutOn(Sheet);
		}
		else if (Look != nullptr && Look->FirstJazz != nullptr && !Look->FirstJazz->OnPanel.empty())
		{
			FaceOfLook.emplace(Look->Character);
			FaceOfLook->Take(Look->FirstJazz->OnPanel, Jazz2::FFirstJazz::FirstColour);
			FaceOfLook->PutOn(Sheet);
		}
		Greeting.PutOn(Sheet);
		Shown = -1;
	}

	void FFirstPanel::Take(const Jazz2::FPlayWorld& World, const Jazz2::FPlayState& Play, int32 Step)
	{
		constexpr int32 MostSeconds = 599;
		constexpr int32 ScoreOfDigit = 10;
		const Jazz2::FPlayer& P = Play.Players[0];
		const auto Weapon = static_cast<std::size_t>(P.Weapon);
		const int32 Ammo = P.Ammo[Weapon];
		State.Player.Health = HealthOf(P.Health);
		State.Player.Lives = static_cast<decltype(State.Player.Lives)>(std::clamp(P.Lives, 0, 99));
		State.Player.Weapon = Windows.Of(P);
		State.Panel.Score = P.ScoreShown / ScoreOfDigit;
		State.Panel.Ammo = static_cast<uint16>(std::max(P.Weapon == Toaster ? Ammo / FlamesOfShot : Ammo, 0));
		State.Panel.bEndless = World.IsEndless(P.Weapon);
		State.SecondsLeft = static_cast<int16>(std::min(Step / StepsASecond, MostSeconds));
		State.TimerCount = static_cast<decltype(State.TimerCount)>(Step % StepsASecond);
		State.Step = static_cast<decltype(State.Step)>(Step);
		State.bOddStep = Step % 2 != 0;
		State.Worlds = static_cast<decltype(State.Worlds)>(Place.Episode);
	}

	void FFirstPanel::GoTo(const Jazz2::FPlayWorld& World, const Jazz2::FPlayState& Play, const Jazz2::FPlaceInGame& InGame)
	{
		const int32 Now = Play.Players[0].Character;
		// A frog and a bird have no face there: it stays that of who has been turned into them.
		const int32 Known = Now == Jazz2::Character::Frog || Now == Jazz2::Character::Bird ? Play.Players[0].OwnCharacter : Now;
		Character = Known;
		Place = InGame;
		if (Shown < 0 || Play.Steps < Shown || Play.Steps - Shown > StepsASecond)
		{
			Take(World, Play, Play.Steps);
			State.Panel.Weapon = State.Player.Weapon;
			State.Panel.WeaponTurn = Jazz1::FPanel::WeaponTurned;
			Picture.Begin(State);
			// Whoever goes on with a kept game, or takes this panel on the way, is not at a level's beginning.
			Play.Steps < StepsASecond ? Greeting.Begin() : Greeting.Leave();
			Shown = Play.Steps;
			return;
		}
		while (Shown < Play.Steps)
		{
			Take(World, Play, ++Shown);
			Jazz1::FPlayOutput Output;
			Output.WeaponPicture = Jazz1::TurnIn(State.Panel, State.Player.Weapon);
			Picture.Step(State, Output);
			Greeting.Step(State.bOddStep);
		}
	}

	void FFirstPanel::Show(uint8 ColoursOfPanel, uint8 ColoursOfLook, std::vector<FFrameItem>& Items) const
	{
		static_assert(FaceColumn == Jazz1::FPanelPicture::Face.X);
		FFrame Frame;
		Picture.Draw(Place.Level, State, Images, 0, Frame);
		const std::size_t FirstOfFace = Frame.Items.size();
		for (FFrameItem& Item : Frame.Items)
		{
			Item.Ink.Colours = ColoursOfPanel;
			Item.CutBy += Item.CutBy != FFrameItem::None ? static_cast<int32>(Items.size()) : 0;
		}
		constexpr uint8 LevelColours = 0;
		if (FaceOfLook && FaceOfLook->IsOf(Character))
		{
			FaceOfLook->Show(ColoursOfLook, ColoursOfPanel, Frame.Items);
		}
		else if (const auto Face = std::ranges::find_if(Faces, [this](const FPanelFace& Each) { return Each.IsOf(Character); }); Face != Faces.end())
		{
			Face->Show(LevelColours, ColoursOfPanel, Frame.Items);
		}
		for (FFrameItem& Item : std::span(Frame.Items).subspan(FirstOfFace))
		{
			Item.X += Jazz1::FPanelPicture::Face.X;
			Item.Y += Jazz1::FPanelPicture::Face.Y;
		}
		Items.insert(Items.end(), Frame.Items.begin(), Frame.Items.end());
	}
}
