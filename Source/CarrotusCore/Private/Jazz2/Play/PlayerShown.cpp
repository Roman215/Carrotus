#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 PlayerLayer = 3;
		constexpr int32 BeforePlayers = 4;

		enum class EPart : uint32
		{
			Body,
			Muzzle,
			Shine,
			Shield,
			ShieldBehind,
			Saucer,
			Arrow,
		};

		/** Objects and their parts have the numbers below. */
		uint32 KeyOf(int32 Index, EPart Part)
		{
			return 0x40000000 + static_cast<uint32>(Index) * 16 + static_cast<uint32>(Part);
		}

		/** The picture with the look that a player wears. */
		int32 SeenOn(const FStepContext& C, int32 Index, int32 Frame) { return C.World.Bank.Seen(C.World.Wears[static_cast<std::size_t>(Index)], Frame); }

		bool IsBlinkedAway(const FStepContext& C, const FPlayer& P)
		{
			return P.Blinking != 0 && ((C.S.Steps * 1000 / 70) >> 6 & 1) == 0;
		}

		void ShowMuzzle(FStepContext& C, int32 Index)
		{
			constexpr int32 FlashAnimation = 0x10;
			const FPlayer& P = C.Player(Index);
			const FLoadedFrame& Frame = C.Frame(P.Frame);
			const int32 Aside = P.Direction < 0 ? Frame.Gun.X - Frame.Hot.X : Frame.Hot.X - Frame.Gun.X;
			C.ShowFrame(P.X + Aside * Pixel, P.Y + (Frame.Hot.Y - Frame.Gun.Y) * Pixel + BoardSway(C, P), PlayerLayer, P.Direction,
				EDrawMode::Plain, 0, C.FrameAt(C.AnimationOf(AnimationSet::Ammo, FlashAnimation), 0), KeyOf(Index, EPart::Muzzle));
		}

		void ShowShields(FStepContext& C, int32 Index)
		{
			constexpr int32 FadesOut = -0x80;
			constexpr int32 FirstShield = static_cast<int32>(EDrawMode::FirstShield);
			FPlayer& P = C.Player(Index);
			const auto ShowOne = [&](int32 Layer, int32 Kind, EPart Part) { C.ShowShield(0, 0, Layer, FirstShield + Kind, 0, Index, KeyOf(Index, Part)); };
			if (P.Invincible > 0)
			{
				ShowOne(PlayerLayer, 1, EPart::Shine);
			}
			if (P.ShieldTime == 0)
			{
				P.ShieldEndX = P.X;
				P.ShieldEndY = P.Y;
			}
			if (P.ShieldTime <= FadesOut || P.Shield < 1 || P.Shield > 3)
			{
				return;
			}
			if (P.Shield == 2)
			{
				ShowOne(PlayerLayer, 0, EPart::Shield);
				return;
			}
			const int32 Kind = P.Shield == 1 ? 2 : 3;
			ShowOne(BeforePlayers, Kind, EPart::ShieldBehind);
			ShowOne(PlayerLayer, Kind, EPart::Shield);
		}

		/** Now and then an arrow points to the others' flag, or home while that is taken. */
		void ShowArrow(FStepContext& C, int32 Index)
		{
			constexpr int32 ShownFor = 0x40;
			constexpr int32 HiddenFor = 0xd2;
			constexpr int32 LongestWait = 0x118;
			constexpr int32 Largest = 0x70;
			const FPlayer& P = C.Player(Index);
			int32& From = C.S.ArrowsFrom;
			if (From > C.S.Steps + LongestWait)
			{
				From = C.S.Steps;
			}
			const int32 Time = C.S.Steps - From;
			if (Time > ShownFor)
			{
				From = C.S.Steps + HiddenFor;
			}
			if (Time <= 0 || Time > ShownFor)
			{
				return;
			}
			const int32 Others = (P.Team - 1) & 1;
			const int32 Team = C.S.FlagHolders[static_cast<std::size_t>(Others)] != 0 ? P.Team : Others;
			const FObject& Base = C.Object(C.S.FlagBases[static_cast<std::size_t>(Team)]);
			const int32 Turned = (-AngleOf((Base.X - P.X) / 0x100, (Base.Y - P.Y) / 0x100) - 0x36) & 0x3ff;
			C.ShowTurned(0, P.X + Sine(Turned + 0x136) * 0x20, P.Y + BoardSway(C, P) + Sine(Turned - 0x1ca) * 0x20, PlayerLayer, Turned / 4, Largest - Sine(Time * 8) / 0x400,
				C.FrameAt(C.AnimationOf(AnimationSet::Flag, 0), Team), 0).Key = KeyOf(Index, EPart::Arrow);
		}

		/** Glitter flies round a player who becomes somebody else. */
		void ShowChange(FStepContext& C, const FPlayer& P)
		{
			constexpr int32 AtFirst = 0x811;
			constexpr std::array<int32, 4> Glitter{0x06, 0x07, 0x47, 0x52};
			if (P.Changing == 0 || P.Character == Character::Frog || (P.Changing > 0 && P.Changing <= AtFirst))
			{
				return;
			}
			const auto Scatter = [&C] { return (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x40; };
			const int32 Down = Scatter();
			const int32 Aside = Scatter();
			AddEffect(C, P.X + Aside, P.Y + Down, C.AnimationOf(AnimationSet::Ammo, Glitter[static_cast<std::size_t>(P.Changing & 3)]));
		}

		/** Light trails behind who is fast by whatever means. */
		void StepLightTrail(const FStepContext& C, FPlayer& P)
		{
			constexpr int32 Longest = 20;
			constexpr int32 FastFall = 0xa0000;
			constexpr int32 SpecialIsOn = 11;
			const bool bFast = P.Hanging == 0
				&& (P.RunCharge != 0 || P.Dash < 0 || P.SpeedY >= FastFall || P.Spring != 0 || P.SugarRush != 0 || P.Special >= SpecialIsOn);
			if ((C.S.Steps & 1) != 0)
			{
				P.LightTrail = bFast ? std::max(P.LightTrail, std::min(P.LightTrail + 1, Longest)) : std::min(P.LightTrail, std::max(P.LightTrail - 1, 0));
			}
		}

		/** The saucer that has come for Spaz is seen from afar at first. */
		void ShowSaucer(FStepContext& C, int32 Index)
		{
			constexpr int32 Gone = 0x8c;
			constexpr int32 SaucerAnimation = 2;
			const FPlayer& P = C.Player(Index);
			if (P.SaucerTime < 1 || P.IdleTime >= Gone)
			{
				return;
			}
			const int32 X = (Gone - P.SaucerTime) * 0x100000 / 21 + (45 - P.SinceSaucer) * 4 * Pixel + P.X;
			const int32 Y = (16 - P.SinceSaucer) * Pixel - Sine(P.SaucerTime + 0x74) * 100 + P.Y;
			C.ShowFrame(X, Y, PlayerLayer, 1, EDrawMode::Plain, 0, SeenOn(C, Index, C.FrameAt(C.AnimationOf(AnimationSet::SpazTwo, SaucerAnimation), P.IdleTime / 8 & 7)), KeyOf(Index, EPart::Saucer));
		}
	}

	int32 BoardSway(const FStepContext& C, const FPlayer& P)
	{
		return P.Riding == FPlayer::RidesAirboard ? Sine((C.S.Steps * 3 & 0xff) * 4) * 8 - 8 * Pixel : 0;
	}

	void ShowPlayer(FStepContext& C, int32 Index)
	{
		constexpr int32 FlashesFor = 4;
		constexpr int32 TntWeapon = 6;
		FPlayer& P = C.Player(Index);
		const int32 Shown = SeenOn(C, Index, P.Frame);
		if (P.Frozen != 0)
		{
			C.ShowFrame(P.X, P.Y, PlayerLayer, P.Direction, EDrawMode::Frozen, 0, Shown, KeyOf(Index, EPart::Body));
			ShowSaucer(C, Index);
			return;
		}
		StepLightTrail(C, P);
		if (C.World.Mode == EGameMode::CaptureTheFlag)
		{
			ShowArrow(C, Index);
		}
		if (!IsBlinkedAway(C, P))
		{
			const bool bOwnColours = P.OwnColours != 0 || IsFirstJazz(P);
			C.ShowFrame(P.X, P.Y + BoardSway(C, P), PlayerLayer, P.Direction, bOwnColours ? EDrawMode::PlayerColours : EDrawMode::Plain, bOwnColours ? Index : 0,
				Shown, KeyOf(Index, EPart::Body));
		}
		ShowShields(C, Index);
		if (IsRabbit(P) && P.SinceFire >= 0 && P.SinceFire < FlashesFor && P.Weapon != TntWeapon && P.Aim == 0)
		{
			ShowMuzzle(C, Index);
		}
		ShowChange(C, P);
		ShowSaucer(C, Index);
	}
}
