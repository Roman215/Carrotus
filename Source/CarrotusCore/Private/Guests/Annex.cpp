#include "Annex.h"

#include "Jazz1/Play/Contacts.h"
#include "Jazz1/Play/LevelEnd.h"
#include "Jazz1/Play/Places.h"
#include "Jazz1/Play/Waking.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace Carrotus::Guests
{
	using Jazz2::Pixel;

	namespace
	{
		/** What the annex itself remembers of a player: their guest knows nothing of it. */
		struct FRemembered
		{
			explicit FRemembered(const Jazz2::FPlayer& V)
				: WokenTileX(V.WokenTileX), WokenTileY(V.WokenTileY), HomeX(V.HomeX), HomeY(V.HomeY), SugarRush(V.SugarRush), Eaten(V.Eaten), Defeats(V.Defeats), Gems(V.Gems),
				  bHasBird(V.bHasBird)
			{
			}

			void GiveTo(Jazz2::FPlayer& V) const
			{
				V.WokenTileX = WokenTileX;
				V.WokenTileY = WokenTileY;
				V.HomeX = HomeX;
				V.HomeY = HomeY;
				V.SugarRush = SugarRush;
				V.Eaten = Eaten;
				V.Defeats = Defeats;
				V.Gems = Gems;
				V.bHasBird = bHasBird;
			}

			int32 WokenTileX;
			int32 WokenTileY;
			int32 HomeX;
			int32 HomeY;
			int32 SugarRush;
			int32 Eaten;
			int32 Defeats;
			std::array<int32, Jazz2::FPlayer::GemKinds> Gems;
			bool bHasBird;
		};

		bool IsEnding(const Jazz1::FPlayState& S) { return S.End.Phase != Jazz1::EEndPhase::None || S.LeaveTime != 0; }

		/** What the guest's own step must not find changed: it is the annex's, or in the numbers of its pictures. */
		void TakeOwn(Jazz2::FPlayer& Is, const Jazz2::FPlayer& Own, const FSameSets& Back, const Jazz2::FPlayer& Before)
		{
			Is.Animation = Is.Animation == Before.Animation ? Own.Animation : Back.Animation(Is.Animation);
			Is.Frame = Own.Frame;
			Is.CameraX = Own.CameraX;
			Is.CameraY = Own.CameraY;
			Is.Messages = Own.Messages;
			Is.SugarRush = 0;
			Is.bHasBird = false;
		}
	}

	FAnnex::FAnnex(FGuestFiles Files, Jazz2::FAnimationBank Drawn)
		: Ground(std::move(Files.Tables), std::move(Files.Bank), std::move(Files.FirstJazz))
		, Pictures(std::move(Drawn), Files.Colours, Ground.World.Tables.Gems)
		, Voice(std::move(Files.Samples), 0)
	{
		// What is in ice looks as bright as its colours are.
		Ground.World.Tileset.Colours = Pictures.Colours();
	}

	void FAnnex::EnterLevel(const Jazz1::FPlayWorld& World, const Jazz1::FPlayState& State, std::span<Jazz1::IGuest* const> Guests)
	{
		Ground.World.PlayerCount = State.PlayerCount;
		Ground.World.Mode = State.PlayerCount > 1 ? Jazz2::EGameMode::Cooperative : Jazz2::EGameMode::Single;
		Ground.Begin(World.Level, static_cast<std::size_t>(Jazz2::FPlayState::ObjectsTogether));
		if (World.Level.Lent != nullptr)
		{
			Ground.TakeLent(*World.Level.Lent, State.Difficulty);
		}
		Jazz2::MakeTemplates(Ground.World, Ground.World.Templates);
		Arms.EnterLevel(Ground.State.Objects.size());
		Voice.Silence();
		SetGuests(Guests);
	}

	void FAnnex::SetGuests(std::span<Jazz1::IGuest* const> Guests)
	{
		Jazz2::FStepContext Here = Things();
		for (std::size_t Index = 0; Index < Visitors.size(); ++Index)
		{
			FVisitor& Visitor = Visitors[Index];
			Visitor = {};
			Visitor.Guest = Index < Guests.size() && Guests[Index] != nullptr ? Guests[Index]->Rabbit() : nullptr;
			if (Visitor.Guest != nullptr)
			{
				const Jazz2::FAnimationBank& Theirs = Visitor.Guest->OwnGround().World.Bank;
				Visitor.There = FSameSets(Theirs, Ground.World.Bank);
				Visitor.Back = FSameSets(Ground.World.Bank, Theirs);
				const FRemembered Known(Here.Player(static_cast<int32>(Index)));
				Jazz2::ResetPlayer(Here, static_cast<int32>(Index), Visitor.Guest->Player().Character);
				Known.GiveTo(Here.Player(static_cast<int32>(Index)));
				Visitor.Guest->GoWith(Ground.State);
			}
			Here.Player(static_cast<int32>(Index)).bPlays = false;
		}
	}

	void FAnnex::GoOn(std::span<const uint8> Kept)
	{
		const std::shared_ptr<const Jazz2::FPlayState> Read = Jazz2::ReadKeptPlay(Kept);
		const Jazz2::FPlayState& Now = Ground.State;
		if (Read == nullptr || Read->Objects.size() != Now.Objects.size() || Read->Events.size() != Now.Events.size() || Read->Groups.size() != Now.Groups.size())
		{
			return;
		}
		Ground.State = *Read;
		for (FVisitor& Visitor : Visitors)
		{
			if (Visitor.Guest != nullptr)
			{
				Visitor.Guest->GoWith(Ground.State);
				Visitor.bIsNew = false;
			}
		}
	}

	void FAnnex::WakeAround(Jazz1::FPlayContext& C, Jazz2::FStepContext& Here)
	{
		/** Nobody walks as far in a step. */
		constexpr int32 FarTiles = 8;
		FVisitor& Visitor = VisitorOf(C);
		const Jazz2::FPlayer& V = Here.Player(C.S.Turn);
		const bool bIsFar = std::abs(Jazz2::TileOf(V.X) - V.WokenTileX) > FarTiles || std::abs(Jazz2::TileOf(V.Y) - V.WokenTileY) > FarTiles;
		if (std::exchange(Visitor.bIsNew, false) || bIsFar)
		{
			Jazz2::WakeAtStart(Here, C.S.Turn);
		}
		else
		{
			Jazz2::WakeAround(Here, C.S.Turn);
		}
		Jazz2::WakeInSight(Here, C.S.Turn);
	}

	void FAnnex::Arrive(Jazz1::FPlayContext& C, Jazz2::FStepContext& Here)
	{
		const Jazz1::FPlayer& Now = C.S.Player;
		FVisitor& Visitor = VisitorOf(C);
		Jazz2::FPlayer& V = Here.Player(C.S.Turn);
		V.bPlays = Visitor.Guest != nullptr && !Now.bOut;
		Visitor.bIsHere = V.bPlays && C.S.IsStanding();
		if (!Visitor.bIsHere)
		{
			// What is around the place where they were stays awake, but meets nobody.
			V.Frame = 0;
			V.bHasBird = V.bHasBird && V.bPlays;
			return;
		}
		const FRemembered Known(V);
		V = Visitor.Guest->SetOut(Now);
		Known.GiveTo(V);
		V.bPlays = true;
		V.Animation = Visitor.There.Animation(V.Animation);
		V.Frame = Visitor.There.Frame(V.Frame);
		V.Frame = Visitor.Guest->GoesFirstWay() ? Jazz2::FrameOfFirstWay(Here, V) : V.Frame;
		V.CameraX = C.ViewColumn() * Jazz1::PixelsPerColumn * Pixel;
		V.CameraY = C.ViewTop() * Pixel;
		Equip(V, Now);
		Visitor.Before = V;
		WakeAround(C, Here);
	}

	void FAnnex::EndLevel(Jazz1::FPlayContext& C, bool bIsSecret)
	{
		constexpr int32 LeftOf = 0x94;
		constexpr int32 Above = 0x64;
		const Jazz1::FLevel& Level = C.World.Level;
		if (IsEnding(C.S))
		{
			return;
		}
		if (bIsSecret && Level.SecretWorld != 0)
		{
			Jazz1::LeaveFor(C, Level.SecretLevel, Level.SecretWorld);
			return;
		}
		Jazz1::StartLevelEnd(C, C.S.Player.X - LeftOf, C.S.Player.Y - Above);
	}

	void FAnnex::HeedSigns(Jazz1::FPlayContext& C)
	{
		if (Ground.State.LevelEnd == Jazz2::ELevelEnd::NotYet || IsEnding(C.S))
		{
			return;
		}
		// Whoever can still walk goes on.
		bool bAnybody = false;
		C.ForEachPlayer(
			[&]
			{
				if (C.S.IsStanding() && !std::exchange(bAnybody, true))
				{
					EndLevel(C, Ground.State.Destination == Jazz2::EDestination::SecretLevel);
				}
			});
	}

	void FAnnex::MeetTile(Jazz1::FPlayContext& C, Jazz2::FStepContext& Here)
	{
		namespace Event = Jazz2::Event;
		const Jazz2::FPlayer& V = Here.Player(C.S.Turn);
		const int32 TileX = Jazz2::TileOf(V.X);
		const int32 TileY = Jazz2::TileOf(V.Y);
		switch (Here.EventAt(TileX, TileY))
		{
		case Event::LevelEnds:
			EndLevel(C, Here.EventParameter(TileX, TileY, 0, 1) != 0);
			break;
		case Event::LevelEndsByWarp:
			EndLevel(C, false);
			break;
		case Event::RockRolls:
			Jazz2::RollRocks(Here, Here.EventParameter(TileX, TileY, 0, 8));
			break;
		case Event::FlyOff:
			Jazz1::LoseBoard(C);
			break;
		default:
			break;
		}
	}

	void FAnnex::Depart(Jazz1::FPlayContext& C, Jazz2::FStepContext& Here)
	{
		/** Beyond what a step of a tube or a fall can take somebody. */
		constexpr int32 FarPixels = 0x80;
		FVisitor& Visitor = VisitorOf(C);
		if (!Visitor.bIsHere)
		{
			return;
		}
		Jazz1::FPlayer& Now = C.S.Player;
		Jazz2::FPlayer& V = Here.Player(C.S.Turn);
		Jazz2::FPlayState& Own = Visitor.Guest->OwnGround().State;
		GiveWhatWasTaken(C, Visitor.Before, V);
		Jazz2::FPlayer Is = V;
		TakeOwn(Is, Visitor.Guest->Player(), Visitor.Back, Visitor.Before);
		Visitor.Guest->ComeBack(Is, Now);
		MeetTile(C, Here);
		// The rabbit's own step knows the ends of a level too, and would take its bow.
		Own.LevelEnd = Jazz2::ELevelEnd::NotYet;
		Own.LevelEndSteps = 0;
		if (Here.Out.Struck[static_cast<std::size_t>(C.S.Turn)] || Visitor.Guest->OwnGround().Output.Struck[0])
		{
			Jazz1::HurtPlayer(C);
		}
		C.Out.Blast = std::max(C.Out.Blast, Here.Out.Blast[static_cast<std::size_t>(C.S.Turn)]);
		if (std::abs(Now.X - C.S.Camera.X - Jazz1::PictureWidth / 2) > FarPixels + C.World.AwakeWidth || std::abs(Now.Y - C.S.Camera.Y) > FarPixels + C.World.AwakeHeight)
		{
			Jazz1::PlaceView(C.S.Camera, std::max(Now.X - 0x92, 0), std::max(Now.Y - Jazz1::ViewAbovePlayer, 0));
			C.Out.bViewPut = true;
			Jazz1::WakeWindow(C);
		}
		Visitor.Guest->ShowAfterVisit();
	}

	/** Too much of a good thing: nothing can harm whoever has eaten it, and it is over sooner than one would like. */
	void FAnnex::StepRush(Jazz1::FPlayContext& C)
	{
		bool bAnyRush = false;
		bool bEnds = false;
		for (Jazz2::FPlayer& V : Ground.State.Players)
		{
			if (V.SugarRush > 0)
			{
				bEnds = --V.SugarRush == 0 || bEnds;
				bAnyRush = bAnyRush || V.SugarRush > 0;
			}
		}
		if (bAnyRush || bEnds)
		{
			bool bAnyFast = false;
			C.ForEachView([&] { bAnyFast = bAnyFast || (!C.S.Player.bOut && C.S.Player.FastFeet != 0); });
			C.Out.MusicPace = bAnyRush || bAnyFast ? Jazz1::EMusicPace::Fast : Jazz1::EMusicPace::Normal;
		}
	}

	/** The second game's own song for a rush would play into the level's. */
	void FAnnex::MakeHeard(Jazz2::FStepContext& Here)
	{
		constexpr int32 SongOfRush = 0x198;
		Here.StepSounds();
		Heard.clear();
		std::ranges::copy_if(Here.Out.Sounds, std::back_inserter(Heard), [](const Jazz2::FSoundOrder& Order) { return Order.Sample != SongOfRush; });
		Voice.Take(Heard);
	}

	void FAnnex::Step(Jazz1::FPlayContext& C)
	{
		C.ForEachPlayer([&] { Ground.Follow(C.World, C.S, true); });
		Ground.World.ViewHeight = C.World.AwakeHeight;
		Ground.World.ViewBelow = C.World.AwakeBelow;
		Ground.World.ScreenWidth = Ground.World.ViewWidth;
		Ground.World.ScreenHeight = Ground.World.ViewHeight;
		Ground.Output.Clear();
		++Ground.State.Steps;
		Ground.State.Random.Deal(Ground.World.Tables.Luck, static_cast<uint32>(Ground.State.Steps));
		if (IsEnding(C.S))
		{
			// Nobody is hurt any more.
			Ground.State.LevelEnd = Jazz2::ELevelEnd::Finished;
		}
		Jazz2::FStepContext Here = Things();
		Here.FreeFinishedSounds();
		C.ForEachView([&] { Arrive(C, Here); });
		Jazz2::StepObjects(Here);
		HeedSigns(C);
		C.ForEachPlayer([&] { Depart(C, Here); });
		StepRush(C);
		Jazz2::StepParticles(Here);
		C.ForEachView([&] { Jazz2::SeeParticles(Here, Here.Player(C.S.Turn)); });
		MakeHeard(Here);
		C.ShowAnnex();
	}
}
