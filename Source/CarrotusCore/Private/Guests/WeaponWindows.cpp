#include "WeaponWindows.h"

#include "Guests/WeaponPairs.h"

#include <algorithm>
#include <limits>
#include <string_view>

namespace Carrotus::Guests
{
	namespace
	{
		constexpr int32 Width = Jazz1::FPanelPictures::WeaponWidth;
		constexpr int32 Height = Jazz1::FPanelPictures::WeaponHeight;

		constexpr uint8 Black = 31;
		constexpr uint8 Ground = 30;
		constexpr uint8 GroundLine = 15;
		constexpr int32 LinesApart = 4;

		constexpr int32 LetterHeight = 5;
		/** The names shine as those of the first game's weapons do, from their upper to their lower edge. */
		constexpr std::array<uint8, LetterHeight> LetterShades{75, 75, 76, 78, 77};
		constexpr int32 NameTop = 19;

		struct FLetter
		{
			char Letter;
			std::array<std::string_view, LetterHeight> Rows;
		};

		constexpr FLetter Letters[] = {
			{'B', {"####.", "#...#", "####.", "#...#", "####."}},
			{'E', {"#####", "#....", "####.", "#....", "#####"}},
			{'F', {"#####", "#....", "####.", "#....", "#...."}},
			{'I', {"###", ".#.", ".#.", ".#.", "###"}},
			{'M', {"#...#", "##.##", "#.#.#", "#...#", "#...#"}},
			{'P', {"####.", "#...#", "####.", "#....", "#...."}},
			{'R', {"####.", "#...#", "####.", "#..#.", "#...#"}},
			{'S', {".####", "#....", ".###.", "....#", "####."}},
			{'T', {"#####", "..#..", "..#..", "..#..", "..#.."}},
			{'a', {".##.", "#..#", "####", "#..#", "#..#"}},
			{'c', {".###", "#...", "#...", "#...", ".###"}},
			{'e', {".##.", "#..#", "####", "#...", ".###"}},
			{'i', {"#", ".", "#", "#", "#"}},
			{'k', {"#..#", "#.#.", "##..", "#.#.", "#..#"}},
			{'l', {"#", "#", "#", "#", "#"}},
			{'n', {"###.", "#..#", "#..#", "#..#", "#..#"}},
			{'o', {".##.", "#..#", "#..#", "#..#", ".##."}},
			{'p', {"###.", "#..#", "###.", "#...", "#..."}},
			{'r', {"#.##", "##..", "#...", "#...", "#..."}},
			{'s', {".###", "#...", ".##.", "...#", "###."}},
			{'t', {".#.", "###", ".#.", ".#.", ".##"}},
			{'u', {"#..#", "#..#", "#..#", "#..#", ".###"}},
			{'-', {"...", "...", "###", "...", "..."}},
		};

		/** A weapon in the second game's order, its signs there, and its picture in the first game where that has it. */
		struct FArm
		{
			int32 Weapon;
			std::string_view Name;
			int32 Sign;
			int32 PoweredSign;
			int32 Known = -1;
			/** Its shots bounce. */
			bool bBounces = false;
		};

		constexpr int32 BlasterOfSpaz = 0x13;
		constexpr FArm Arms[] = {
			{0, "Blaster", 0, 0x12, 0},
			{1, "Bouncer", 0x19, 0x18, -1, true},
			{2, "Ice", 0x1d, 0x1c},
			{3, "Seeker", 0x22, 0x21},
			{4, "RF-Missile", 0x31, 0x30, 2},
			{5, "Toaster", 0x39, 0x38, 1},
			{6, "TNT", 0x3b, 0x3b, 5},
			{7, "Pepper", 0x3e, 0x3d},
			{8, "Electro", 0x44, 0x43},
		};

		class FWindow
		{
		public:
			FWindow()
			{
				for (int32 Y = 0; Y < Height; ++Y)
				{
					for (int32 X = 0; X < Width; ++X)
					{
						At(X, Y) = X % LinesApart == 0 || Y % LinesApart == LinesApart - 1 ? GroundLine : Ground;
					}
				}
			}

			void Put(int32 X, int32 Y, uint8 Number)
			{
				if (X >= 0 && X < Width && Y >= 0 && Y < Height)
				{
					At(X, Y) = Number;
				}
			}

			/** In the middle, every letter with its shadow below it. */
			void Write(std::string_view Name)
			{
				int32 X = (Width - WidthOf(Name)) / 2;
				for (const char Each : Name)
				{
					const FLetter& Shown = Find(Each);
					const auto IsSet = [&Shown](int32 Column, int32 Row)
					{ return Row >= 0 && Row < LetterHeight && Shown.Rows[static_cast<std::size_t>(Row)][static_cast<std::size_t>(Column)] == '#'; };
					const int32 Across = static_cast<int32>(Shown.Rows[0].size());
					for (int32 Column = 0; Column < Across; ++Column)
					{
						for (int32 Row = 0; Row <= LetterHeight; ++Row)
						{
							if (IsSet(Column, Row))
							{
								Put(X + Column, NameTop + Row, LetterShades[static_cast<std::size_t>(Row)]);
							}
							else if (IsSet(Column, Row - 1))
							{
								Put(X + Column, NameTop + Row, Black);
							}
						}
					}
					X += Across + LetterGap;
				}
			}

			/** Points to the right. */
			void PutArrow(int32 X, int32 Middle)
			{
				constexpr std::array<uint8, ArrowWidth> Shaft{78, 77, 75, 75, 77};
				for (int32 Column = 0; Column < ArrowWidth; ++Column)
				{
					Put(X + Column, Middle, Shaft[static_cast<std::size_t>(Column)]);
				}
				Put(X + ArrowWidth - 2, Middle - 1, 77);
				Put(X + ArrowWidth - 2, Middle + 1, 77);
			}

			std::span<const uint8> Pixels() const { return All; }
			static constexpr int32 ArrowWidth = 5;

		private:
			static constexpr int32 LetterGap = 1;

			static const FLetter& Find(char Letter) { return *std::ranges::find(Letters, Letter, &FLetter::Letter); }
			static int32 WidthOf(std::string_view Name)
			{
				int32 Across = -LetterGap;
				for (const char Each : Name)
				{
					Across += static_cast<int32>(Find(Each).Rows[0].size()) + LetterGap;
				}
				return Across;
			}
			uint8& At(int32 X, int32 Y) { return All[static_cast<std::size_t>(Y * Width + X)]; }

			std::array<uint8, static_cast<std::size_t>(Width) * Height> All{};
		};

		class FPainter
		{
		public:
			FPainter(std::span<const Jazz1::FPanelInk> InInks, const Jazz2::FAnimationSet& InAmmo, const FColourSet& InFigures) : Inks(InInks), Ammo(InAmmo), Figures(InFigures) {}

			FWindow Paint(const FArm& Arm, int32 Sign) const
			{
				constexpr int32 Gap = 2;
				constexpr int32 Between = Gap + FWindow::ArrowWidth + Gap;
				constexpr int32 Middle = 8;
				constexpr int32 MostSigns = 3;
				constexpr int32 Rise = 3;
				const Jazz2::FSprite& Sprite = Ammo.Sprites[Ammo.Animations[static_cast<std::size_t>(Sign)].First];
				const int32 Across = Sprite.Width;
				const int32 Count = std::clamp((Width + Between) / (Across + Between), 1, MostSigns);
				FWindow Window;
				int32 X = (Width - Count * Across - (Count - 1) * Between) / 2;
				for (int32 Number = 0; Number < Count; ++Number)
				{
					const int32 Up = !Arm.bBounces ? 0 : Number == 1 ? Rise : -Rise;
					PutSign(Window, Sprite, X, Middle - Up);
					X += Across;
					if (Number + 1 < Count)
					{
						Window.PutArrow(X + Gap, Middle);
					}
					X += Between;
				}
				Window.Write(Arm.Name);
				return Window;
			}

		private:
			/** The first game's pixels are taller than wide, the second one's are not. */
			static constexpr int32 TallRows = 6;
			static constexpr int32 TallColumns = 5;

			void PutSign(FWindow& Window, const Jazz2::FSprite& Sprite, int32 X, int32 Middle) const
			{
				const int32 Rows = Sprite.Height * TallColumns / TallRows;
				const int32 Top = Middle - Rows / 2;
				for (int32 Row = 0; Row < Rows; ++Row)
				{
					Ammo.EachRun(Sprite, (2 * Row + 1) * Sprite.Height / (2 * Rows),
						[&](int32 Column, std::span<const uint8> Run)
						{
							for (const uint8 Number : Run)
							{
								Window.Put(X + Column++, Top + Row, Nearest(Figures[Number]));
							}
						});
				}
			}

			uint8 Nearest(const FColour& Colour) const
			{
				int32 Least = std::numeric_limits<int32>::max();
				uint8 Found = 0;
				for (const Jazz1::FPanelInk& Ink : Inks)
				{
					int32 Far = 0;
					constexpr std::array<int32, 3> Weights{3, 6, 1};
					for (std::size_t Part = 0; Part < Colour.size(); ++Part)
					{
						const int32 Off = Ink.Colour[Part] - Colour[Part];
						Far += Weights[Part] * Off * Off;
					}
					if (Far < Least)
					{
						Least = Far;
						Found = Ink.Number;
					}
				}
				return Found;
			}

			std::span<const Jazz1::FPanelInk> Inks;
			const Jazz2::FAnimationSet& Ammo;
			const FColourSet& Figures;
		};
	}

	uint8 FWeaponWindows::Of(const Jazz2::FPlayer& Player) const
	{
		const auto Weapon = static_cast<std::size_t>(Player.Weapon);
		if (Player.PowerUp[Weapon] == 0)
		{
			return Plain[Weapon];
		}
		return Weapon == 0 && Player.Character == Jazz2::Character::Spaz ? PoweredOfSpaz : Powered[Weapon];
	}

	FWeaponWindows AddWeaponWindows(Jazz1::FPanelPictures& Pictures, const FColourSet& PanelColours, const Jazz2::FAnimationSet& Ammo, const FColourSet& FigureColours)
	{
		std::vector<Jazz1::FPanelInk> Inks;
		for (std::size_t Number = 0; Number < PanelColours.size(); ++Number)
		{
			Inks.push_back({static_cast<uint8>(Number), PanelColours[Number]});
		}
		const FPainter Painter(Inks, Ammo, FigureColours);
		FWeaponWindows Windows;
		const auto Add = [&](const FArm& Arm, int32 Sign)
		{
			const FWindow Window = Painter.Paint(Arm, Sign);
			const auto Number = static_cast<uint8>(Pictures.Weapons.size() / Window.Pixels().size());
			Pictures.Weapons.insert(Pictures.Weapons.end(), Window.Pixels().begin(), Window.Pixels().end());
			return Number;
		};
		for (const FArm& Arm : Arms)
		{
			const auto Weapon = static_cast<std::size_t>(Arm.Weapon);
			Windows.Plain[Weapon] = Arm.Known >= 0 ? static_cast<uint8>(Arm.Known) : Add(Arm, Arm.Sign);
			Windows.Powered[Weapon] = Arm.PoweredSign == Arm.Sign ? Windows.Plain[Weapon] : Add(Arm, Arm.PoweredSign);
		}
		Windows.PoweredOfSpaz = Add(Arms[0], BlasterOfSpaz);
		return Windows;
	}

	std::vector<uint8> PaintLentWindows(std::span<const Jazz1::FPanelInk> Inks, const Jazz2::FAnimationSet& Ammo, const FColourSet& FigureColours)
	{
		const FPainter Painter(Inks, Ammo, FigureColours);
		std::vector<uint8> Pixels;
		for (int32 Weapon = Jazz1::FirstLentWeapon; Weapon < Jazz1::WeaponCount; ++Weapon)
		{
			const FArm& Arm = *std::ranges::find(Arms, SecondWeaponOf(static_cast<uint8>(Weapon)), &FArm::Weapon);
			const FWindow Window = Painter.Paint(Arm, Arm.Sign);
			Pixels.insert(Pixels.end(), Window.Pixels().begin(), Window.Pixels().end());
		}
		return Pixels;
	}
}
