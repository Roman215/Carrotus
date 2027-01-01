#include "SecondHud.h"

#include "Guests/WeaponPairs.h"
#include "Guests/OpenSecondHud.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/StepContext.h"
#include "Mods/Characters.h"
#include "SecondGameFiles.h"

namespace Carrotus
{
	namespace
	{
		namespace Set = Jazz2::AnimationSet;

		/** Some animations of a set, one after the other. */
		struct FRun
		{
			int32 Set;
			std::size_t First;
			std::size_t Count;
		};

		/** All that the second game's panel shows here: letters large and small, the signs of the weapons, a heart, faces, and a boss's sign with its bar. */
		constexpr FRun Needed[] = {{Set::Font, 0, 2}, {Set::Pickups, 0x1d, 2}, {Set::Pickups, 0x29, 1}, {Set::Ammo, 0x19, 1}, {Set::Ammo, 0x1d, 1}, {Set::Ammo, 0x22, 1},
			{Set::Ammo, 0x31, 1}, {Set::Ammo, 0x39, 1}, {Set::Ammo, 0x3b, 1}, {Set::Ammo, 0x3e, 1}, {Set::Ammo, 0x44, 1}, {Set::Explosions, 3, 3}, {Set::BonusSign + 1, 0, 1}, {Jazz2::Character::FirstJazz, Jazz2::FFirstJazz::Face, 1}};

		/** The set with nothing of the pictures that are not needed, so that they take no room on a level's sheet. */
		std::shared_ptr<const Jazz2::FAnimationSet> NeededOf(int32 Number, const Jazz2::FAnimationSet& From)
		{
			Jazz2::FAnimationSet Kept{From.Animations, std::vector<Jazz2::FSprite>(From.Sprites.size()), From.Rows, From.Codes, From.FirstSample, {}};
			for (const FRun& Run : Needed)
			{
				for (std::size_t Each = Run.First; Run.Set == Number && Each < std::min(Run.First + Run.Count, From.Animations.size()); ++Each)
				{
					const Jazz2::FAnimation& Animation = From.Animations[Each];
					std::copy_n(From.Sprites.begin() + Animation.First, Animation.Count, Kept.Sprites.begin() + Animation.First);
				}
			}
			return std::make_shared<const Jazz2::FAnimationSet>(std::move(Kept));
		}
	}

	TResult<std::unique_ptr<Jazz1::IPlayHud>> OpenSecondHud(Guests::FGuestGames& Games, std::string_view Language, uint32 Seed, const Mods::FCharacter* Own)
	{
		const Guests::TRead<Guests::FSecondGameFiles> Files = Games.SecondGame();
		if (!Files)
		{
			return Files.Error();
		}
		TResult<Jazz2::FLanguageFile> Words = Guests::ReadWords(Games.SecondInstalled(), Language);
		if (!Words)
		{
			return Words.Error();
		}
		std::shared_ptr<const Jazz2::FLook> Look;
		const bool bLikeFirstJazz = Own != nullptr && Own->Base == Mods::EPlaysLike::FirstJazz;
		if (Own != nullptr && !bLikeFirstJazz)
		{
			const Guests::TRead<Jazz2::FLook> Theirs = Games.LookOf(*Own);
			if (!Theirs)
			{
				return Theirs.Error();
			}
			Look = Theirs.Value();
		}
		Jazz2::FAnimationBank Bank;
		for (const FRun& Run : Needed)
		{
			if (Run.Set == Jazz2::Character::FirstJazz || Bank.IsLoaded(Run.Set))
			{
				continue;
			}
			const Guests::TRead<Jazz2::FAnimationSet> Read = Files.Value()->SetWith(Look.get(), Run.Set);
			if (!Read)
			{
				return Read.Error();
			}
			Bank.Add(Run.Set, NeededOf(Run.Set, *Read.Value()));
		}
		std::shared_ptr<const Jazz2::FFirstJazz> FirstJazz;
		if (Games.HasFirstGame())
		{
			const Guests::TRead<Jazz2::FFirstJazz> Jazz = Games.FirstJazz(bLikeFirstJazz ? Own : nullptr);
			if (!Jazz)
			{
				return Jazz.Error();
			}
			FirstJazz = Jazz.Value();
			Bank.Add(Jazz2::Character::FirstJazz, NeededOf(Jazz2::Character::FirstJazz, FirstJazz->Set));
		}
		return std::unique_ptr<Jazz1::IPlayHud>(
			std::make_unique<Guests::FSecondHud>(Files.Value()->Tables, std::move(Bank), std::move(FirstJazz), std::move(Words.Value()), Files.Value()->ColoursWith(Look.get()), Seed));
	}
}

namespace Carrotus::Guests
{
	namespace
	{
		constexpr std::size_t BossObject = 1;
		constexpr uint8 BossEvent = 1;

		std::string TimeText(const Jazz1::FHudContent& Now)
		{
			// The letter stands for no end.
			return Now.bEndlessTime ? "^" : Jazz2::Filled("%u:%02u:%u", {Now.Seconds / 60, Now.Seconds % 60, Now.Tenths});
		}
	}

	FSecondHud::FSecondHud(
		Jazz2::FProgramTables Tables, Jazz2::FAnimationBank Bank, std::shared_ptr<const Jazz2::FFirstJazz> FirstJazz, Jazz2::FLanguageFile Words, const FColourSet& InShades, uint32 Seed)
		: World{.Bank = std::move(Bank), .Tables = std::move(Tables), .FirstJazz = std::move(FirstJazz)}
		, Images(World.Bank, 0)
		, ColourSets(InShades, {}, World.FirstJazz)
		, Shields({})
		, Art{.Fire = {}, .Words = std::move(Words)}
		, Shades(InShades)
	{
		Luck.Deal(World.Tables.Luck, Seed);
		State.Objects.resize(BossObject + 1);
		State.Objects[BossObject].Number = BossEvent;
		State.ObjectEnd = static_cast<int32>(BossObject + 1);
		SetHero(Jazz1::EHero::Jazz);
	}

	void FSecondHud::SetHero(Jazz1::EHero Hero)
	{
		const int32 Character = CharacterOf(Hero);
		State.Players[0].Character = World.Bank.IsLoaded(Character) || Character != Jazz2::Character::FirstJazz ? Character : Jazz2::Character::Jazz;
	}

	void FSecondHud::PutOn(FImageSheet& Sheet)
	{
		const std::vector<Jazz2::FSheetPicture> There = Jazz2::PutSprites(Sheet, World.Bank);
		OnSheet.clear();
		for (std::size_t Number = 0; Number < There.size(); ++Number)
		{
			if (const int32 Image = Images.Sprite(static_cast<int32>(Number)).Image; Image != FFrameItem::None)
			{
				OnSheet.resize(std::max(OnSheet.size(), static_cast<std::size_t>(Image) + 1), FFrameItem::None);
				OnSheet[static_cast<std::size_t>(Image)] = There[Number].Image;
			}
		}
	}

	void FSecondHud::Begin()
	{
		State.Steps = 0;
		State.Players[0].Boss = 0;
		State.Players[0].MessagesShown = {};
		Shown = {};
	}

	void FSecondHud::Greet()
	{
		using FLine = Jazz2::FMessage;
		State.Players[0].MessagesShown[0] = {.Kind = FLine::Hint, .Time = FLine::HintLasts, .Amount = static_cast<int32>((Luck.Next() & 0xff) % FLine::Hints)};
	}

	void FSecondHud::StepBoss(const Jazz1::FHudContent& Now)
	{
		Jazz2::FPlayer& P = State.Players[0];
		const bool bWasThere = Shown.BossHealth > 0;
		if (Now.BossHealth > 0)
		{
			P.BossSong = 1;
			P.Boss = static_cast<int32>(BossObject);
			World.Templates[BossEvent].Health = static_cast<decltype(World.Templates[BossEvent].Health)>(Now.BossStrongest);
			State.Objects[BossObject].Health = static_cast<decltype(State.Objects[BossObject].Health)>(Now.BossHealth);
		}
		else if (bWasThere)
		{
			P.Boss = Jazz2::FPlayer::BossBeaten;
		}
		else if (P.Boss < 0)
		{
			--P.Boss;
		}
	}

	void FSecondHud::Step(const Jazz1::FHudContent& Now)
	{
		Jazz2::FPlayer& P = State.Players[0];
		StepBoss(Now);
		if (Jazz2::FMessage& Greeting = P.MessagesShown[0]; Greeting.Kind != 0 && --Greeting.Time == 0)
		{
			Greeting = {};
		}
		Shown = Now;
		++State.Steps;
		// What it has no sign for shows as the blaster.
		const int32 Weapon = std::max(SecondWeaponOf(static_cast<uint8>(Now.Weapon)), 0);
		P.ScoreShown = Now.Score;
		P.Health = Now.Hearts;
		P.Lives = Now.Lives;
		P.Weapon = static_cast<decltype(P.Weapon)>(Weapon);
		World.Endless = {};
		if (Now.bEndless && Weapon != 0)
		{
			World.Endless.Turn(static_cast<EArm>(Weapon - 1));
		}
		P.Ammo[static_cast<std::size_t>(Weapon)] = static_cast<std::remove_reference_t<decltype(P.Ammo[0])>>(Now.Ammo * AmmoOfShot(Weapon));
	}

	void FSecondHud::Show(int32 Width, int32 Height, std::vector<FFrameItem>& Items)
	{
		Frame.Clear();
		Jazz2::FRandomNumbers Unused;
		const Jazz2::FViewContext C{{World.Bank, Images, ColourSets, Frame, {0, 0, Width, Height}}, World, State, Output, Shields, nullptr, nullptr, Art, nullptr, 0, Unused};
		Jazz2::AddPanel(C);
		// Where the second game shows the time of a lap.
		const bool bLarge = Width > 400;
		Jazz2::FLetters(C, bLarge ? Jazz2::EFont::Large : Jazz2::EFont::Small).Write(Jazz2::FTextPlace::Left(4, bLarge ? 36 : 24), TimeText(Shown));
		for (FFrameItem& Item : Frame.Items)
		{
			if (Item.Image == FFrameItem::None)
			{
				continue;
			}
			Item.Image = OnSheet[static_cast<std::size_t>(Item.Image)];
			Item.Ink.Colours = Item.Ink.Colours == 0 ? OwnColours : HeroColours;
			Item.X /= Jazz2::Pixel;
			Item.Y /= Jazz2::Pixel;
			Items.push_back(Item);
		}
	}
}
