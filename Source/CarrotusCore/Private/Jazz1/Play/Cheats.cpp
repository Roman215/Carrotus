#include "Jazz1/Play/Cheats.h"

#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/PlayContext.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint16 FlashLength = 0x0f;
		constexpr int16 FlashWait = 0x0f;
		constexpr std::array<uint8, 3> Green{0, 0x3f, 0};
		constexpr std::array<uint8, 3> Cyan{0, 0x3f, 0x3f};
		constexpr std::array<uint8, 3> Yellow{0x3f, 0x3f, 0};
		constexpr std::array<uint8, 3> Red{0x3f, 0, 0};

		void Say(FPlayState& S, EMessage Text)
		{
			S.Message = FMessage::New(Text);
		}

		void GiveWeapons(FPlayContext& C)
		{
			constexpr uint16 Shots = 100;
			constexpr std::size_t Blast = 5;
			FPlayer& Player = C.S.Player;
			Player.RapidFireWait = 6;
			Player.bRapidFire = true;
			std::fill_n(Player.Ammo.begin() + 1, 3, Shots);
			Player.Ammo[Blast] = 5;
			Player.Weapon = 1;
			Say(C.S, EMessage::BigGun);
			C.Flash(Green, FlashLength, FlashWait);
		}

		void ChangeSafety(FPlayContext& C)
		{
			constexpr int16 LongTime = 6000;
			FPlayer& Player = C.S.Player;
			Player.Health = Player.FullHealth;
			Player.BlinkTime = 0;
			if (Player.SafeTime == 0)
			{
				Player.SafeTime = LongTime;
				C.Flash(Green, FlashLength, FlashWait);
			}
			else
			{
				Player.SafeTime = 0;
			}
		}

		void ChangeFeet(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			if (Player.FastFeet == 0)
			{
				C.Flash(Cyan, FlashLength, FlashWait);
				Player.FastFeet = EndlessFeet;
				C.Out.MusicPace = EMusicPace::Fast;
			}
			else
			{
				Player.FastFeet = 0;
				C.Out.MusicPace = EMusicPace::Normal;
			}
		}

		void ChangeBoard(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			if (Player.Flying == LastingEffect)
			{
				Player.Flying = 0;
				const FLevel& Level = C.World.Level;
				AddPiece(C, EPiece::Playing, Player.bFacesRight ? Level.BoardRight : Level.BoardLeft, Player.bFacesRight ? 1 : -1, 1,
					Player.Y + 0x1d, Player.Column);
				return;
			}
			C.Flash(Green, FlashLength, FlashWait);
			if (Player.Flying == 0)
			{
				Player.Flying = LastingEffect;
			}
		}

		void ChangeShield(FPlayer& Player)
		{
			constexpr int16 GreatShield = 4;
			if (Player.SmallShield != 0)
			{
				Player.ShieldHits = Player.SmallShield == LastingEffect ? GreatShield : Player.ShieldHits;
				Player.SmallShield = 0;
			}
			else if (Player.ShieldHits < 1)
			{
				Player.SmallShield = LastingEffect;
			}
			else
			{
				Player.ShieldHits = 0;
			}
		}

		void ToughenEnemies(FPlayContext& C)
		{
			constexpr std::size_t LastEvent = 0x7e;
			C.Flash(Red, 0x1f, 0x1f);
			for (std::size_t Number = 1; Number <= LastEvent; ++Number)
			{
				FEvent& Event = C.S.Events[Number];
				Event.MoveWait = 0;
				if (Event.Health > 0)
				{
					Event.Health = static_cast<int8>(Event.Health + 10);
				}
			}
		}

		void ChangeBird(FPlayer& Player)
		{
			if (Player.Bird != 0)
			{
				Player.Bird = 0;
				return;
			}
			Player.Bird = LastingEffect;
			Player.BirdPlace = 0;
			const int32 Last = static_cast<int32>(Player.BirdTrail.size()) - 1;
			for (int32 Place = 0; Place <= Last; ++Place)
			{
				Player.BirdTrail[static_cast<std::size_t>(Place)] = {Player.X, static_cast<int16>(Player.Y + (Last - Place) * 2)};
			}
		}

		void WarpAnywhere(FPlayContext& C)
		{
			constexpr int32 MostTries = 1000;
			constexpr uint8 Goal = 1;
			FPlayState& S = C.S;
			int32 Tries = 0;
			do
			{
				S.WarpTo.X = static_cast<int16>(C.Random(0xff));
				S.WarpTo.Y = static_cast<int16>(C.Random(0x3c));
				++Tries;
			} while (Tries <= MostTries
				&& C.EventAt(static_cast<uint32>(S.WarpTo.X), static_cast<uint32>(S.WarpTo.Y)) != Goal);
			if (Tries < MostTries)
			{
				Say(S, EMessage::Abracadabra);
				C.Flash(Cyan, FlashLength, FlashWait);
				S.bWarps = true;
				S.WarpTo = {static_cast<int16>(S.WarpTo.X << 5), static_cast<int16>(S.WarpTo.Y << 5)};
			}
		}
	}

	std::optional<ECheat> FindCheat(const FProgramTables& Tables, std::string_view Word)
	{
		const auto Found = std::ranges::find(Tables.Cheats, Word);
		return Found != Tables.Cheats.end() && !Word.empty() ? std::optional(static_cast<ECheat>(Found - Tables.Cheats.begin())) : std::nullopt;
	}

	bool IsPlayerSteered(const FPlayState& State)
	{
		return !State.Player.bThrown && State.Player.Dying == 0;
	}

	void ApplyCheat(const FPlayWorld& World, FPlayState& S, ECheat Cheat, FPlayOutput& Output)
	{
		FPlayContext C{World, S, Output};
		FPlayer& Player = S.Player;
		switch (Cheat)
		{
		case ECheat::Weapons:
			GiveWeapons(C);
			break;
		case ECheat::Safety:
			ChangeSafety(C);
			break;
		case ECheat::FastFeet:
			ChangeFeet(C);
			break;
		case ECheat::Board:
			ChangeBoard(C);
			break;
		case ECheat::Shield:
			ChangeShield(Player);
			break;
		case ECheat::ToughEnemies:
			ToughenEnemies(C);
			break;
		case ECheat::BonusStage:
			C.PlaySound(World.Level.BonusSound);
			Player.bBonusStage = true;
			C.Flash(Yellow, FlashLength, 10);
			break;
		case ECheat::LifeForLife:
			++Player.Lives;
			Player.Dying = 0x78;
			Player.DeathFrame = 0;
			break;
		case ECheat::Bird:
			ChangeBird(Player);
			break;
		case ECheat::SkipLevel:
			if (S.LeaveTime == 0)
			{
				LeavePlay(S, ELevelExit::Skipped, 0x32, FlashLength);
			}
			break;
		case ECheat::Warp:
			WarpAnywhere(C);
			break;
		case ECheat::Points:
			Say(S, EMessage::Haha);
			S.Camera.ShakeTime = 1000;
			Player.Score += 10000;
			break;
		case ECheat::Jump:
			Say(S, EMessage::Awesome);
			--Player.JumpSpeed;
			break;
		case ECheat::Leave:
		case ECheat::Figures:
		case ECheat::Greetings:
			break;
		}
	}
}
