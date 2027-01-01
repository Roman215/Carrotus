#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 LeavesPoles = -0x23;

		void SetLight(FPlayer& P, const FLevelFile& Level)
		{
			P.LightNow = Level.LeastLight;
			P.LightStart = Level.StartLight;
			P.LightTarget = P.LightStart;
		}

		int32 FullHealth(const FPlayWorld& World)
		{
			return World.Mode == EGameMode::CaptureTheFlag ? 3 : 5;
		}

		/** As far as the original counts them. */
		constexpr int32 MostStarts = 2048;

		/** One of the tiles whose events are starts, counted from the left upper corner. */
		void PutAtTile(FStepContext& C, FPlayer& P, auto IsStart, int32 Which)
		{
			const auto Found = std::ranges::find_if(C.S.Events, [&](uint32 Word) { return IsStart(Word) && Which-- == 0; });
			const int32 Tile = static_cast<int32>(Found - C.S.Events.begin());
			P.HomeX = P.X = Tile % C.World.TileColumns() * TileUnits;
			P.HomeY = P.Y = Tile / C.World.TileColumns() * TileUnits;
		}

		bool PutAtEvent(FStepContext& C, FPlayer& P, int32 Number, int32 Which)
		{
			const auto IsStart = [Number](uint32 Word) { return static_cast<int32>(Word & EventWord::NumberMask) == Number; };
			const int32 Count = std::min(static_cast<int32>(std::ranges::count_if(C.S.Events, IsStart)), MostStarts);
			if (Count == 0)
			{
				return false;
			}
			PutAtTile(C, P, IsStart, Which % Count);
			return true;
		}
	}

	void ChangeCharacter(FPlayer& P, int32 To)
	{
		P.IdleTime = 0;
		switch (To)
		{
		case Character::Bird:
			if (P.Character != Character::Bird)
			{
				P.IdleKind = 0x0b;
			}
			P.Character = Character::Bird;
			return;
		case Character::Jazz:
		case Character::Lori:
		case Character::FirstJazz:
			P.IdleKind = 0x1e;
			break;
		case Character::Spaz:
			P.IdleKind = 0x1f;
			break;
		case Character::Frog:
			P.IdleKind = 2;
			break;
		default:
			P.Character = P.OwnCharacter;
			return;
		}
		P.Riding = FPlayer::RidesNothing;
		P.Character = To;
	}

	void ResetPlayer(FStepContext& C, int32 Index, int32 Own)
	{
		FPlayer& P = C.Player(Index);
		const int32 Team = P.Team;
		P = {};
		P.OwnCharacter = Own;
		P.Team = C.World.Mode == EGameMode::CaptureTheFlag ? Index & 1 : Team;
		P.Lives = 3;
		P.Health = FullHealth(C.World);
		P.FireDelay = 0x23;
		ChangeCharacter(P, Own);
		P.Ammo[0] = 100;
		P.bPlays = true;
		P.SinceFire = 1000;
		P.Stomp = 0x10000;
		P.CameraJumps = 1;
		SetLight(P, C.World.Level);
		P.VPoleTime = LeavesPoles;
		P.HPoleTime = LeavesPoles;
	}

	void StartLevel(FStepContext& C, int32 Index)
	{
		constexpr int32 SafeAtStart = -0xd2;
		FPlayer& P = C.Player(Index);
		P.Health = FullHealth(C.World);
		P.JumpSpeed = FPlayer::UsualJump;
		ChangeCharacter(P, P.OwnCharacter);
		P.VPoleTime = LeavesPoles;
		P.HPoleTime = LeavesPoles;
		P.Invincible = SafeAtStart;
		P.Blinking = SafeAtStart;
		P.CameraTravel = 0;
		P.CameraTravelX = 0;
		P.CameraTravelY = 0;
		P.Dying = 0;
		P.StandsOn = 0;
		P.StandsHow = 0;
		P.SugarRush = 0;
		P.AmmoAtStart = P.Ammo;
		P.PowerUpAtStart = P.PowerUp;
		P.IdleTime = 0;
		P.SaucerTime = 0;
		P.SinceSaucer = 0;
		P.Ammo[0] = 100;
		P.Coins = 0;
		P.Gems = {};
		P.CoinsAtStart = 0;
		P.GemsAtStart = {};
		P.CameraJumps = 1;
		P.LeftEnd = 0;
		SetLight(P, C.World.Level);
		P.PushX = 0;
		P.PushY = 0;
		P.BossSong = 0;
		P.Boss = 0;
		P.bHasBird = false;
		P.Laps = 0;
		P.LapStart = 0;
		P.LapTimes = {};
		P.PanelStep = 0;
		P.Finished = 0;
	}

	void StartVersus(FStepContext& C, int32 Index)
	{
		StartLevel(C, Index);
		FPlayer& P = C.Player(Index);
		P.Lives = 3;
		P.Ammo = {};
		P.PowerUp = {};
		P.Ammo[0] = 100;
		P.AmmoAtStart = {};
		P.PowerUpAtStart = {};
		P.Shield = 0;
		P.ShieldTime = 0;
	}

	void FindStart(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		P.HomeX = P.X = 160 * Pixel;
		P.HomeY = P.Y = -32 * Pixel;
		if (P.Character == Character::Spaz && PutAtEvent(C, P, Event::SpazStart, Index))
		{
			return;
		}
		PutAtEvent(C, P, Event::JazzStart, Index);
	}

	void FindStartOfMany(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		const auto IsStart = [&](uint32 Word)
		{
			const int32 Number = static_cast<int32>(Word & EventWord::NumberMask);
			const bool bOthers = C.World.Mode == EGameMode::CaptureTheFlag && Number == Event::VersusStart &&
				P.Team != static_cast<int32>((Word >> EventWord::ParameterShift) & 1);
			return Number >= Event::JazzStart && Number <= Event::VersusStart && !bOthers;
		};
		const int32 Count = std::min(static_cast<int32>(std::ranges::count_if(C.S.Events, IsStart)), MostStarts);
		if (Count == 0)
		{
			return;
		}
		PutAtTile(C, P, IsStart, (static_cast<int32>(C.Random() & 0x7fff) + Index) % Count);
		P.HomeX = P.X += static_cast<int32>(C.Random() & 0x7fff);
		P.HomeY = P.Y += static_cast<int32>(C.Random() & 0x7fff);
	}
}
