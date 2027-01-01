#include "RabbitGuest.h"

#include "Handover.h"
#include "Jazz1/Play/Player.h"
#include "Jazz2/Picture/PictureColours.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/PlayerContacts.h"
#include "WeaponWindows.h"

#include <algorithm>

namespace Carrotus::Guests
{
	using Jazz2::Pixel;
	namespace Pose = Jazz2::Pose;

	namespace
	{
		/** A rabbit's body around its place, as its own game tests it. */
		constexpr int32 HalfWidth = 0x0c;
		constexpr int32 Width = 0x18;
		constexpr int32 HeadAbove = 4;
		constexpr int32 Height = 0x18;
	}

	FRabbitGuest::FRabbitGuest(FGuestFiles Files, int32 InCharacter)
		: Character(InCharacter)
		, Ground(std::move(Files.Tables), std::move(Files.Bank), std::move(Files.FirstJazz))
		, Face(InCharacter)
		, OwnPortrait(std::move(Files.Portrait))
		, OwnColours(Files.Colours)
		, FigureColours(Files.Colours)
		, Voice(std::move(Files.Samples), Ground.World.FirstJazz != nullptr ? Ground.World.FirstJazz->JumpSound : 0)
	{
		OwnColours[FGuestPictures::White] = OwnColours[Jazz2::SpriteWhite];
		if (Files.bHasOwnFace)
		{
			Face.Take(OwnPortrait, OwnColours);
		}
	}

	void FRabbitGuest::PutOn(FImageSheet& Sheet)
	{
		Pictures.PutOn(Sheet, Ground.World.Bank, Arms.AreOn());
		Face.PutOn(Sheet);
	}

	void FRabbitGuest::EnterLevel(const Jazz1::FPlayWorld& Level)
	{
		Ground.Begin(Level.Level);
		Arms.EnterLevel();
		Jazz2::FStepContext C = Context();
		Jazz2::ResetPlayer(C, 0, Character);
		Fresh = Me();
		Fresh.X = AsideOfCorner * Pixel;
		Fresh.Y = BelowCorner * Pixel;
		Fresh.LeftEnd = Fresh.X;
		Fresh.Animation = C.AnimationOf(Character, Pose::Stands);
		Me() = Fresh;
		Given = {};
		Blow = {};
		Things = nullptr;
		Lent.fill(0);
		bTaken = false;
		bStands = false;
		StepsStopped = 0;
		Words.fill(false);
		bSaidLastWords = false;
		BrokenIce.clear();
		Ground.Output.Quarry.clear();
		Blows = {};
		Voice.Silence();
	}

	Jazz2::FStepContext FRabbitGuest::BeginStep(const Jazz1::FPlayWorld& Level, const Jazz1::FPlayState& Play)
	{
		bIsSeenNow = IsSeen() && Play.Player.Animations == Level.Level.PlayerAnimations[0];
		Ground.Follow(Level, Play, Arms.AreOn());
		Ground.Output.Clear();
		++Ground.State.Steps;
		Ground.State.Random.Deal(Ground.World.Tables.Luck, static_cast<uint32>(Ground.State.Steps));
		Jazz2::FStepContext C = Context();
		C.FreeFinishedSounds();
		for (const FBrokenIce& Ice : BrokenIce)
		{
			Jazz2::ScatterIce(C, Ice.Place.X * Pixel, Ice.Place.Y * Pixel, Ice.bByBlow ? Jazz2::EShards::Many : Jazz2::EShards::Some);
		}
		BrokenIce.clear();
		return C;
	}

	void FRabbitGuest::EndStep(Jazz2::FStepContext& C, const Jazz1::FPlayWorld& Level, const Jazz1::FPlayer& Now)
	{
		if (Arms.AreOn())
		{
			Arms.NoteShots(C, Me().Y / Pixel - BelowCorner + Level.Level.Animations[Jazz1::AnimationToFire(Now)].MuzzleRow);
		}
		Jazz2::StepObjects(C);
		if (bIsSeenNow && Things == nullptr)
		{
			Jazz2::ShowPlayer(C, 0);
		}
		Jazz2::StepParticles(C);
		C.StepSounds();
		Voice.Take(Ground.Output.Sounds);
	}

	/** In the first game's places. */
	bool FRabbitGuest::FitsAt(int32 X, int32 Y)
	{
		Jazz2::FStepContext C = Context();
		const int32 Left = X + AsideOfCorner - HalfWidth;
		const int32 Top = Y + BelowCorner - HeadAbove;
		for (int32 Row = 0; Row < Height; ++Row)
		{
			if (C.TestRow(Left, Width, Top + Row) && C.S.LastEvent != Jazz2::Event::OneWay)
			{
				return false;
			}
		}
		return true;
	}

	bool FRabbitGuest::IsStopped() const
	{
		// Who has only just begun to walk is not fast enough for a pixel yet.
		constexpr int32 LongEnough = 8;
		return StepsStopped >= LongEnough;
	}

	/** Within what the first game lets its player reach. */
	void FRabbitGuest::StayInLevel()
	{
		constexpr int32 Last = (Jazz1::LevelColumns * Jazz2::TileSize - Jazz2::TileSize + AsideOfCorner) * Pixel;
		Jazz2::FPlayer& P = Me();
		if (P.X > Last)
		{
			P.X = Last;
			P.SpeedX = std::min(P.SpeedX, 0);
		}
		if (P.Y < Fresh.Y)
		{
			P.Y = Fresh.Y;
			P.SpeedY = std::max(P.SpeedY, 0);
		}
	}

	/** Their own game lets them stand a pixel higher than they need to, but has no ways so low that the head meets the ceiling then. */
	void FRabbitGuest::SettleUnderCeiling(Jazz2::FStepContext& C)
	{
		Jazz2::FPlayer& P = Me();
		const int32 Left = P.X / Pixel - HalfWidth;
		const int32 Below = P.Y / Pixel - HeadAbove + Height;
		if (!P.bRoomBelow && (!P.bRoomLeft || !P.bRoomRight) && C.TestRow(Left, Width, Below + 1) && !C.TestRow(Left, Width, Below))
		{
			P.Y += Pixel;
		}
	}

	void FRabbitGuest::Move(const Jazz1::FPlayWorld& Level, Jazz1::FPlayState& Play)
	{
		Jazz2::FStepContext C = BeginStep(Level, Play);
		Jazz2::FPlayer& P = Me();
		TakeOver(C, Play);
		SayLastWords(C, Play);
		Borrow();
		Jazz2::ControlPlayer(C, 0);
		Blow = {P.Special, P.Stomp, P.SpeedX, P.SpeedY};
		const bool bStruckBefore = IsStriking(P);
		Jazz2::StepPlayer(C, 0);
		HandBack();
		if (Arms.Fires(Play.Player.Weapon))
		{
			Arms.Unload(P, Play.Player);
		}
		Blows.Follow(bStruckBefore || IsStriking(P));
		SettleUnderCeiling(C);
		StayInLevel();
		bStands = !P.bRoomBelow;
		EndStep(C, Level, Play.Player);
		const int32 XBefore = Play.Player.X;
		GiveBack(Play);
		StepsStopped = P.Input.X != 0 && Play.Player.X == XBefore ? StepsStopped + 1 : 0;
	}

	Jazz1::FPoint FRabbitGuest::Gun()
	{
		/** A picture without a weapon has its spot anywhere. */
		constexpr int32 LeastAhead = 16;
		const Jazz2::FStepContext C = Context();
		const Jazz2::FPlayer& P = Me();
		const Jazz2::FLoadedFrame* Frame = &C.Frame(P.Frame);
		if (Frame->Hot.X - Frame->Gun.X < LeastAhead)
		{
			Frame = &C.Frame(C.FrameAt(C.AnimationOf(Character, Pose::Shoots), 0));
		}
		return {static_cast<int16>(Frame->Hot.X - Frame->Gun.X), static_cast<int16>(BelowCorner + Frame->Hot.Y - Frame->Gun.Y + Jazz2::BoardSway(C, P) / Pixel)};
	}

	void FRabbitGuest::Shoot(Jazz1::IGuestTargets& Targets)
	{
		if (Arms.AreOn())
		{
			Jazz2::FStepContext C = Context();
			Arms.Shoot(C, Targets);
			Ground.Output.Quarry.clear();
			FGuestArms::FindQuarry(Ground.State, Targets, Ground.Output.Quarry);
		}
	}

	FColourSet FRabbitGuest::InIce(const FColourSet& Colours) const
	{
		return Jazz2::InIce(Colours);
	}

	std::vector<uint8> FRabbitGuest::PaintWindows(std::span<const Jazz1::FPanelInk> Inks) const
	{
		const Jazz2::FAnimationBank& Bank = Ground.World.Bank;
		const Jazz2::FLoadedAnimation& Ammo = Bank.Animation(Bank.First(Jazz2::AnimationSet::Ammo));
		return PaintLentWindows(Inks, Bank.SetOf(Bank.Drawn(Ammo.FirstFrame)), FigureColours);
	}

	Jazz1::EGuestTouch FRabbitGuest::Touch(int32 Object, bool bInIce)
	{
		return TouchOf(Blows, Me(), Object, bInIce, Ground.State.Steps);
	}

	void FRabbitGuest::EndStrike(bool bGoesOn)
	{
		Jazz2::FPlayer& P = Me();
		if (bGoesOn)
		{
			P.Special = Blow.Special;
			P.Stomp = Blow.Stomp;
			P.SpeedX = Blow.SpeedX;
			P.SpeedY = Blow.SpeedY;
		}
		else if (Blow.Stomp < Jazz2::FPlayer::NoStomp)
		{
			Jazz2::HopOffStomp(P);
		}
	}
}
