#include "Jazz1/Picture/PanelPicture.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 Ground = 0x1f;
		constexpr int32 EndlessSign = 10;
		constexpr FBox HealthBox{20, 20, 64, 7};
		constexpr FBox WeaponBox{248, 3, FPanelPictures::WeaponWidth, FPanelPictures::WeaponHeight};

		/** From this health on the bar is so long and has this colour. */
		struct FHealthLook
		{
			int32 Health;
			int32 Length;
			uint8 Colour;
			bool bBlinks = false;
		};

		constexpr std::array<FHealthLook, 5> EasyLooks{
			{{0x20, 0x3f, 0x18}, {0x18, 0x32, 0x11}, {0x10, 0x25, 0x50}, {8, 0x14, 0x20}, {0, 0x0a, 0x20, true}}};
		constexpr std::array<FHealthLook, 4> MediumLooks{{{0x18, 0x3f, 0x18}, {0x10, 0x2f, 0x11}, {8, 0x1f, 0x50}, {0, 0x0f, 0x20, true}}};
		constexpr std::array<FHealthLook, 3> HardLooks{{{0x10, 0x3f, 0x18}, {8, 0x2a, 0x11}, {0, 0x15, 0x20, true}}};

		bool HoldsEndless(const FPlayState& State)
		{
			return State.Player.Weapon == 0 || State.Panel.bEndless;
		}

		std::span<const FHealthLook> LooksOf(EDifficulty Difficulty)
		{
			switch (Difficulty)
			{
			case EDifficulty::Easy:
				return EasyLooks;
			case EDifficulty::Medium:
				return MediumLooks;
			default:
				return HardLooks;
			}
		}

		auto LookOf(const FPlayState& State, std::span<const FHealthLook> Looks)
		{
			return std::find_if(Looks.begin(), Looks.end(), [&](const FHealthLook& L) { return State.Player.Health >= L.Health; });
		}

		void AddFill(FFrame& Frame, uint8 Layer, uint8 Number, const FBox& Box)
		{
			FFrameItem& Item = Frame.Items.emplace_back();
			Item.Kind = EFrameItem::Fill;
			Item.Layer = Layer;
			Item.Ink = FInk::Solid(Number);
			Item.X = Box.X;
			Item.Y = Box.Y;
			Item.Source = {0, 0, Box.Width, Box.Height};
		}

		FFrameItem& AddPart(FFrame& Frame, uint8 Layer, int32 Image, const FBox& Source, int32 X, int32 Y)
		{
			FFrameItem& Item = Frame.Items.emplace_back();
			Item.Layer = Layer;
			Item.Image = Image;
			Item.Source = Source;
			Item.X = X;
			Item.Y = Y;
			return Item;
		}

		/** The digits lie below the panel in its own picture, the two halves of the sign for endless behind the nine. */
		struct FDigits
		{
			static constexpr int32 Width = 8;

			FFrame& Frame;
			int32 Panel;
			uint8 Layer;

			void Glyph(int32 Number, int32 X, int32 Y) const { AddPart(Frame, Layer, Panel, {Number * Width + 8, 48, Width, 7}, X, Y); }

			void Number(int32 Value, int32 Count, int32 X, int32 Y) const
			{
				for (int32 Place = Count - 1; Place >= 0; --Place, Value /= 10)
				{
					Glyph(Value % 10, X + Place * Width, Y);
				}
			}

			void Endless(int32 X, int32 Y) const
			{
				Glyph(EndlessSign, X, Y);
				Glyph(EndlessSign + 1, X + Width, Y);
			}
		};
	}

	void FPanelPicture::StepHealth(const FPlayState& State, bool bAlways)
	{
		const std::span<const FHealthLook> Looks = LooksOf(State.Difficulty);
		const auto Look = LookOf(State, Looks);
		const int32 Goal = Look == Looks.end() ? 0 : Look->Length;
		if (HealthLength == Goal && Goal != Looks.back().Length && !bAlways)
		{
			return;
		}
		HealthLength += Goal > HealthLength ? 1 : Goal < HealthLength ? -1 : 0;
		HealthColour = Look == Looks.end() ? uint8{0} : static_cast<uint8>(Look->Colour + (Look->bBlinks ? State.Step & 15 : 0));
	}

	void FPanelPicture::Begin(const FPlayState& State)
	{
		Seconds = State.SecondsLeft;
		Tenths = -1;
		BossStrongest = 0;
		LastAmmo = !HoldsEndless(State) ? State.Panel.Ammo : -1;
		HealthLength = 0;
		StepHealth(State, false);
		FPlayOutput Output;
		Output.WeaponPicture = EWeaponPicture::Whole;
		StepWeapon(State, Output);
	}

	void FPanelPicture::StepWeapon(const FPlayState& State, const FPlayOutput& Output)
	{
		constexpr uint8 LastRow = FPanelPictures::WeaponHeight - 1;
		const uint8 Weapon = State.Player.Weapon;
		const auto ShowWhole = [this](uint8 Shown) {
			for (std::size_t Row = 0; Row < WeaponRows.size(); ++Row)
			{
				WeaponRows[Row] = {Shown, static_cast<uint8>(Row)};
			}
			bNoise = false;
		};
		if (Output.bBlasterShown)
		{
			ShowWhole(0);
		}
		bTurnsIn = Output.WeaponPicture == EWeaponPicture::TurnsIn;
		switch (Output.WeaponPicture)
		{
		case EWeaponPicture::Stays:
			break;
		case EWeaponPicture::TurnsIn:
		{
			// Only the rows that have come in so far move down; the picture before waits below them.
			const int32 Turn = std::min<int32>(State.Panel.WeaponTurn - 1, LastRow);
			std::copy_backward(WeaponRows.begin(), WeaponRows.begin() + Turn, WeaponRows.begin() + Turn + 1);
			WeaponRows[0] = {Weapon, static_cast<uint8>(LastRow - Turn)};
			break;
		}
		case EWeaponPicture::Whole:
			ShowWhole(Weapon);
			break;
		case EWeaponPicture::Noise:
			bNoise = true;
			Noise = Output.Noise;
			break;
		}
	}

	void FPanelPicture::Step(const FPlayState& State, const FPlayOutput& Output)
	{
		StepWeapon(State, Output);
		if (!HoldsEndless(State))
		{
			LastAmmo = State.Panel.Ammo;
		}
		if (State.End.Phase == EEndPhase::None && State.Player.RespawnWait == 0)
		{
			Seconds = std::max<int32>(State.SecondsLeft, 0);
			if (State.SecondsLeft > 0)
			{
				Tenths = State.TimerCount / 7;
			}
		}
		BossStrongest = State.Boss.Health > 0 ? std::max<int32>(BossStrongest, State.Boss.Health) : 0;
		if (State.bOddStep)
		{
			StepHealth(State, false);
		}
	}

	void FPanelPicture::DrawHealth(uint8 Layer, FFrame& Frame) const
	{
		constexpr int32 Cell = 4;
		AddFill(Frame, Layer, Ground, HealthBox);
		if (HealthLength > 0)
		{
			FBox Bar = HealthBox;
			Bar.Width = std::max(HealthLength, Cell);
			AddFill(Frame, Layer, HealthColour, Bar);
			// A bar shorter than a cell of the original's screen is a whole one with a gap at its end.
			if (HealthLength < Cell)
			{
				AddFill(Frame, Layer, Ground, {HealthBox.X + HealthLength, HealthBox.Y, 1, HealthBox.Height});
			}
		}
	}

	/** Pairs of pixels, the pairs of a cell from one number each, which run on by an amount that turns with every row. */
	void FPanelPicture::DrawNoise(uint8 Layer, FFrame& Frame) const
	{
		constexpr int32 WordsPerRow = 8;
		// What the screen had left over from the last thing it copied.
		constexpr uint8 Turned = 2;
		constexpr uint16 Least = 0x100;
		for (std::size_t Pair = 0; Pair < Noise.size(); ++Pair)
		{
			uint16 Value = static_cast<uint16>(Noise[Pair] + Least);
			uint16 Gain = Value;
			for (int32 Row = 0; Row < WeaponBox.Height; ++Row)
			{
				for (int32 Word = 0; Word < WordsPerRow; ++Word)
				{
					Value = static_cast<uint16>(Value + (Word == 0 ? 0 : Gain));
					for (int32 Half = 0; Half < 2; ++Half)
					{
						const int32 X = WeaponBox.X + (Word * 2 + Half) * PixelsPerColumn + static_cast<int32>(Pair) * 2;
						AddFill(Frame, Layer, static_cast<uint8>((Value >> 8 * Half & 0x0f) ^ Turned), {X, WeaponBox.Y + Row, 2, 1});
					}
				}
				Gain = static_cast<uint16>(Gain << 1 | Gain >> 15);
			}
		}
	}

	void FPanelPicture::DrawWeapon(const FPanelImages& Images, uint8 Layer, int32 PanelItem, FFrame& Frame) const
	{
		constexpr uint32 FirstKey = 0x20000;
		const auto At = [&](int32 Row) { return WeaponRows[static_cast<std::size_t>(Row)]; };
		// Some weapons have a window only while there is a guest to fire them.
		const auto IsShown = [&](int32 Row) { return At(Row).Weapon < Images.Weapons.size(); };
		for (int32 End = FPanelPictures::WeaponHeight, First = End - 1; End > 0; End = First, First = End - 1)
		{
			while (First > 0 && At(First - 1).Weapon == At(First).Weapon && At(First - 1).Row + 1 == At(First).Row)
			{
				--First;
			}
			if (!IsShown(First))
			{
				continue;
			}
			// The picture that comes in over this one has not come so far yet between two steps.
			const int32 Row = At(First).Row;
			const int32 RowsUnder = Row > 0 && First > 0 && IsShown(First - 1) ? 1 : 0;
			FFrameItem& Item = AddPart(Frame, Layer, Images.Weapons[At(First).Weapon], {0, Row - RowsUnder, WeaponBox.Width, End - First + RowsUnder}, WeaponBox.X, WeaponBox.Y + First - Row);
			Item.OffsetY = Row - RowsUnder;
			Item.CutBy = PanelItem;
			Item.Cut = WeaponBox;
			Item.Key = bTurnsIn && First == 0 ? FirstKey + At(First).Weapon : 0;
		}
	}

	FHudContent FPanelPicture::Content(const FPlayState& State) const
	{
		const std::span<const FHealthLook> Looks = LooksOf(State.Difficulty);
		FHudContent Now;
		Now.Score = State.Panel.Score * 10;
		Now.Seconds = Seconds;
		Now.Tenths = std::max(Tenths, 0);
		Now.bEndlessTime = State.Panel.bEndlessTime;
		Now.Hearts = static_cast<int32>(Looks.end() - LookOf(State, Looks));
		Now.Lives = std::max<int32>(State.Player.Lives, 0);
		Now.Weapon = State.Player.Weapon;
		Now.Ammo = std::max(LastAmmo, 0);
		Now.bEndless = HoldsEndless(State);
		Now.BossHealth = std::max<int32>(State.Boss.Health, 0);
		Now.BossStrongest = BossStrongest;
		return Now;
	}

	void FPanelPicture::Draw(int32 Level, const FPlayState& State, const FPanelImages& Images, uint8 Layer, FFrame& Frame) const
	{
		constexpr int32 UpperRow = 6;
		constexpr int32 LowerRow = 20;
		const FDigits Digits{Frame, Images.Panel, Layer};
		const auto PanelItem = static_cast<int32>(Frame.Items.size());
		AddPart(Frame, Layer, Images.Panel, {0, 0, FPanelPictures::Width, Height}, 0, 0);
		AddFill(Frame, Layer, Ground, {0, Height, FPanelPictures::Width, 1});
		Digits.Number(State.Panel.Score, 7, 20, UpperRow);
		if (State.Panel.bEndlessTime)
		{
			// The panel has the marks between the numbers painted on it.
			AddFill(Frame, Layer, Ground, {108, UpperRow, 40, 7});
			Digits.Endless(120, UpperRow);
		}
		else
		{
			Digits.Number(Seconds / 60, 1, 108, UpperRow);
			Digits.Number(Seconds % 60, 2, 120, UpperRow);
			if (Tenths >= 0)
			{
				Digits.Number(Tenths, 1, 140, UpperRow);
			}
		}
		DrawHealth(Layer, Frame);
		Digits.Number(std::max<int32>(State.Player.Lives, 0), 2, 108, LowerRow);
		Digits.Number(State.Worlds, 2, 168, LowerRow);
		Digits.Number(Level, 1, 188, LowerRow);
		if (LastAmmo >= 0)
		{
			Digits.Number(LastAmmo, 3, 224, LowerRow);
		}
		if (HoldsEndless(State))
		{
			// The sign is shorter than three digits: half of the last one stays.
			Digits.Endless(224, LowerRow);
			AddFill(Frame, Layer, Ground, {224 + 2 * FDigits::Width, LowerRow, PixelsPerColumn, 7});
		}
		if (bNoise)
		{
			DrawNoise(Layer, Frame);
		}
		else
		{
			DrawWeapon(Images, Layer, PanelItem, Frame);
		}
	}
}
