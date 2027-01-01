#include "Guests/FirstStep.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/Game.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** The bosses, who have a line of their own in the panel. */
		constexpr int32 BossSets[] = {0x4b, 0x50, 0x07, 0x71, 0x0e, 0x68, 0x69, 0x1b, 0x56, 0x65, 0x4e};

		/** What the players say when a level is done. The original loads it only then. */
		constexpr int32 LastWords[] = {0x22, 0x23, 0x24};

		TResult<bool> LoadSets(FPlayWorld& World, const FAnimationLibrary& Library)
		{
			TResult<bool> Loaded = true;
			const auto Load = [&](int32 Set)
			{
				if (Loaded && Set != NoSet)
				{
					Loaded = World.Bank.Load(Library, Set);
				}
			};
			std::ranges::for_each(UsualSets(), Load);
			if (World.Mode == EGameMode::CaptureTheFlag)
			{
				Load(AnimationSet::Flag);
			}
			for (int32 TileY = 0; TileY < World.TileRows(); ++TileY)
			{
				for (int32 TileX = 0; TileX < World.TileColumns(); ++TileX)
				{
					uint32& Word = World.Level.Events[static_cast<std::size_t>(TileY * World.TileColumns() + TileX)];
					if (IsLeftOut(Word, World))
					{
						Word = 0;
					}
					// The numbers of events in the last column and row are never read.
					const bool bAtEnd = TileX == World.TileColumns() - 1 || TileY == World.TileRows() - 1;
					Load(SetOfWord(bAtEnd ? Word & EventWord::NumberMask : Word));
				}
			}
			if (std::ranges::any_of(BossSets, [&](int32 Set) { return World.Bank.IsLoaded(Set); }))
			{
				Load(AnimationSet::BirdCompanion);
			}
			if (World.Bank.IsLoaded(AnimationSet::Witch))
			{
				Load(AnimationSet::Frog);
			}
			std::ranges::for_each(LastWords, Load);
			// The original loads it when a cheat asks for it.
			Load(AnimationSet::Frog);
			return Loaded;
		}

		void MakeMasks(FPlayWorld& World)
		{
			World.SolidRows.assign(std::size_t{2} * TileNumbers * TileSize, 0);
			for (std::size_t Tile = 0; Tile < std::min<std::size_t>(World.Tileset.Tiles.size(), TileNumbers); ++Tile)
			{
				const FTile Mirrored = Flipped(World.Tileset.Tiles[Tile]);
				std::ranges::copy(World.Tileset.Tiles[Tile].Solid, World.SolidRows.begin() + static_cast<std::ptrdiff_t>(Tile * TileSize));
				std::ranges::copy(Mirrored.Solid, World.SolidRows.begin() + static_cast<std::ptrdiff_t>((TileNumbers + Tile) * TileSize));
			}
		}

		/** Spells out the waits between an animated tile's rounds; where they are up to luck, four rounds are drawn once and for all. */
		std::vector<uint16> MakeCycle(const FAnimatedTile& Tile, FRandomNumbers& Random)
		{
			std::vector<uint16> Cycle;
			if (Tile.FrameCount == 0)
			{
				return Cycle;
			}
			for (int32 Rounds = Tile.RandomWait != 0 ? 4 : 1; Rounds != 0; --Rounds)
			{
				const int32 Extra = (static_cast<int32>(Random.Next() & 0x7fff) - 0x3fff) * Tile.RandomWait / 0x4000;
				const auto Wait = static_cast<std::size_t>(std::max(Tile.Wait + Extra, 0));
				const auto Frames = std::span(Tile.Frames).first(Tile.FrameCount);
				Cycle.insert(Cycle.end(), Frames.begin(), Frames.end());
				if (Tile.bPingPong)
				{
					Cycle.insert(Cycle.end(), Tile.PingPongWait, Frames.back());
					Cycle.insert(Cycle.end(), Frames.rbegin(), Frames.rend());
				}
				Cycle.insert(Cycle.end(), Wait, Cycle.back());
			}
			// Its length is kept in a byte.
			Cycle.resize(Cycle.size() & 0xff);
			return Cycle;
		}
	}

	namespace
	{
		/** Each team has a colour of its own, on another part of Spaz than of the others. */
		void WearTeamColours(FPlayer& P)
		{
			constexpr uint32 Painted = 0x28201810;
			const uint32 Team = (P.Team & 1) != 0 ? 0x18 : 0x20;
			const uint32 Worn = P.OwnColours != 0 ? P.OwnColours : Painted;
			P.OwnColours = P.Character == Character::Spaz ? (Worn & 0xff00ff00) + Team * 0x10001 : (Worn & 0xff0000ff) + Team * 0x10100;
		}
	}

	namespace
	{
		/** Two who are the same share one look. */
		void DressPlayers(FPlayWorld& World, std::span<const std::shared_ptr<const FLook>> Looks)
		{
			for (std::size_t Index = 0; Index < Looks.size(); ++Index)
			{
				if (Looks[Index] == nullptr)
				{
					continue;
				}
				auto Found = std::ranges::find(World.Looks, Looks[Index]);
				const auto Number = static_cast<int32>(Found - World.Looks.begin()) + 1;
				World.Wears[Index] = Number;
				if (Found != World.Looks.end())
				{
					continue;
				}
				World.Looks.push_back(Looks[Index]);
				for (const FLook::FSet& Set : Looks[Index]->Sets)
				{
					World.Bank.AddLook(Number, Set.Number, Set.Shown);
				}
			}
		}
	}

	void SettlePlayers(const FPlayWorld& World, FPlayState& State)
	{
		if (World.FirstJazz != nullptr)
		{
			return;
		}
		for (FPlayer& P : State.Players)
		{
			if (P.OwnCharacter == Character::FirstJazz)
			{
				P.OwnCharacter = Character::Jazz;
			}
			if (IsFirstJazz(P))
			{
				P.Character = Character::Jazz;
				P.Animation = World.Bank.First(Character::Jazz) + Pose::Stands;
				P.AnimationStep = 0;
				P.AnimationHolds = 0;
			}
		}
	}

	TResult<FPlayWorld> MakePlayWorld(FPlaySetup Setup, const FAnimationLibrary& Library)
	{
		FPlayWorld World;
		World.Level = std::move(Setup.Level);
		World.Tileset = std::move(Setup.Tileset);
		World.Tables = Setup.Tables;
		World.Mode = Setup.Mode;
		World.bSideLevel = Setup.bSideLevel;
		World.GemsToWin = Setup.GemsToWin;
		World.Difficulty = Setup.Difficulty;
		World.PlayerCount = Setup.PlayerCount;
		World.ViewWidth = Setup.ViewWidth;
		World.ViewHeight = Setup.ViewHeight;
		World.SignWidth = Setup.ViewWidth;
		World.ScreenWidth = Setup.ScreenWidth;
		World.ScreenHeight = Setup.ScreenHeight;
		if (const TResult<bool> Loaded = LoadSets(World, Library); !Loaded)
		{
			return Loaded.Error();
		}
		if (Setup.FirstJazz != nullptr)
		{
			World.FirstJazz = std::move(Setup.FirstJazz);
			World.Bank.Add(Character::FirstJazz, PicturesOf(World.FirstJazz));
		}
		Guests::LoadFirstThings(Library, World);
		World.Samples = World.Bank.SampleLengths();
		DressPlayers(World, Setup.Looks);
		MakeTemplates(World, World.Templates);
		MakeMasks(World);
		return World;
	}

	void BeginLevel(const FPlayWorld& World, FPlayState& State, std::span<const FEntrant> Entrants)
	{
		State = {};
		State.Events = World.Level.Events;
		State.Groups = World.Level.Groups;
		State.Objects.resize(static_cast<std::size_t>(World.Mode == EGameMode::Single ? FPlayState::ObjectsAlone : FPlayState::ObjectsTogether));
		State.Random.Deal(World.Tables.Luck, 0);
		for (const FAnimatedTile& Tile : World.Level.AnimatedTiles)
		{
			State.TileCycles.push_back(MakeCycle(Tile, State.Random));
		}
		StepTiles(World, State);

		FPlayOutput Unheard;
		FStepContext C{World, State, Unheard};
		for (int32 Index = 0; Index < std::min(static_cast<int32>(Entrants.size()), MostPlayers); ++Index)
		{
			const FEntrant& Entrant = Entrants[static_cast<std::size_t>(Index)];
			if (Entrant.Before != nullptr)
			{
				C.Player(Index) = *Entrant.Before;
				C.Player(Index).Messages.fill({});
			}
			else
			{
				ResetPlayer(C, Index, Entrant.Character);
				C.Player(Index).OwnColours = Entrant.Colours;
			}
			World.PlayerCount > 1 ? FindStartOfMany(C, Index) : FindStart(C, Index);
			WakeAtStart(C, Index);
			World.IsVersus() ? StartVersus(C, Index) : StartLevel(C, Index);
			if (World.Mode == EGameMode::CaptureTheFlag)
			{
				WearTeamColours(C.Player(Index));
			}
		}
		State.Random.Deal(World.Tables.Luck, 0);
		SettlePlayers(World, State);
		Guests::PlaceFirstThings(World, State);
	}

	void ReturnToLevel(const FPlayWorld& World, FPlayState& State, const FPlayState& Left)
	{
		const std::array<FPlayer, MostPlayers> Now = State.Players;
		std::array<FEntrant, MostPlayers> Entrants;
		for (std::size_t Index = 0; Index < Entrants.size(); ++Index)
		{
			Entrants[Index].Before = &Now[Index];
		}
		BeginLevel(World, State, std::span(Entrants).first(static_cast<std::size_t>(World.PlayerCount)));
		State.Objects.resize(std::max(State.Objects.size(), Left.Objects.size()));
		for (std::size_t Index = 1; Index < static_cast<std::size_t>(Left.ObjectEnd); ++Index)
		{
			// What the level's beginning has woken stays where there was nothing when it was left, as in the original.
			if (Left.Objects[Index].Behaviour != EBehaviour::None)
			{
				State.Objects[Index] = Left.Objects[Index];
			}
		}
		State.ObjectEnd = Left.ObjectEnd;
		State.Events = Left.Events;
		State.Groups = Left.Groups;
		State.Triggers = Left.Triggers;
		State.Gravity = Left.Gravity;
		State.WaterLevel = Left.WaterLevel;
		State.WaterTarget = Left.WaterTarget;
		State.Echo = Left.Echo;
		if (Left.First.Mark == State.First.Mark)
		{
			State.First = Left.First;
		}
		State.Players = Left.Players;
		for (std::size_t Index = 0; Index < static_cast<std::size_t>(World.PlayerCount); ++Index)
		{
			FPlayer& P = State.Players[Index];
			P.Score = Now[Index].Score;
			P.Lives = Now[Index].Lives;
			P.Health = Now[Index].Health;
			P.Eaten = Now[Index].Eaten;
			P.Invincible = Now[Index].Invincible;
			P.Coins = Now[Index].Coins;
			P.Gems = Now[Index].Gems;
			P.CoinsAtStart = Now[Index].CoinsAtStart;
			P.GemsAtStart = Now[Index].GemsAtStart;
			P.Ammo = Now[Index].Ammo;
			P.PowerUp = Now[Index].PowerUp;
			P.AmmoAtStart = Now[Index].AmmoAtStart;
			P.PowerUpAtStart = Now[Index].PowerUpAtStart;
			P.Messages.fill({});
		}
		SettlePlayers(World, State);
	}

	void CheerPlayers(const FPlayWorld& World, FPlayState& State, uint32 Dice)
	{
		if (World.IsVersus())
		{
			return;
		}
		for (FPlayer& Player : State.Players)
		{
			if (Player.bPlays)
			{
				Player.Messages[0] = {FMessage::Hint, FMessage::HintLasts, 0, static_cast<int32>(Dice % FMessage::Hints)};
			}
		}
	}

	void FitViews(FPlayWorld& World, FPlayState& State, int32 ScreenWidth, int32 ScreenHeight, bool bAllAwake, int32 Below)
	{
		World.ScreenWidth = ScreenWidth;
		World.ScreenHeight = ScreenHeight;
		const FViewGrid Views = World.Views();
		World.ViewWidth = ScreenWidth / Views.Across;
		World.ViewHeight = ScreenHeight / Views.Down;
		World.SignWidth = World.ViewWidth;
		World.ViewBelow = Below;
		World.AwakeWidth = bAllAwake ? std::max(World.ViewWidth, FPlayWorld::UsualWidth) : FPlayWorld::UsualWidth;
		if (World.AwakeWidth > FPlayWorld::UsualWidth && State.Objects.size() < FPlayState::ObjectsTogether)
		{
			// More of the level is more things.
			State.Objects.resize(FPlayState::ObjectsTogether);
		}
		Guests::FitViewOfFirstThings(World);
	}
}
