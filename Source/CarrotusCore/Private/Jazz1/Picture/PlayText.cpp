#include "Jazz1/Picture/PlayText.h"

#include "Jazz1/Picture/WordLayout.h"

#include <string>
#include <string_view>

namespace Carrotus::Jazz1
{
	namespace
	{
		class FWriter
		{
		public:
			/** What is written goes into the original's lists where there is water to wet it, over all where there is none. */
			FWriter(const FPictureContext& InContext, FWaterPicture* InWater, uint32 InKey = 0)
				: C(InContext), Water(InWater), Corner(InContext.ScreenCorner()), Key(InKey)
			{
			}

			void Write(std::string_view Text, int32 X, int32 Y) const
			{
				for (std::size_t Index = 0; Index < Text.size(); ++Index)
				{
					const int32 Letter = LetterOf(Text[Index]);
					if (Letter != NoLetter)
					{
						WriteLetter(Letter, X, Y, Key != 0 ? Key + static_cast<uint32>(Index) : 0);
					}
					X += LetterWidth(C.World.Sprites, Letter);
				}
			}

			void WriteCentred(std::string_view Text, int32 Y) const { Write(Text, StartOfCentred(C.World.Sprites, Text), Y); }
			void WriteUpTo(std::string_view Text, int32 Right, int32 Y) const { Write(Text, Right - WidthOf(C.World.Sprites, Text), Y); }

		private:
			void WriteLetter(int32 Letter, int32 X, int32 Y, uint32 LetterKey) const
			{
				if (Water != nullptr && C.ScreenLiesInCells())
				{
					const FSprite& Sprite = C.World.Sprites.Sprites[static_cast<std::size_t>(Letter)];
					const int32 Beyond = Corner.X % PixelsPerColumn == 0 ? 0 : 1;
					Water->AddFirstRow(C, (Corner.X + X) / PixelsPerColumn, Corner.Y + Y, Sprite.Columns + Beyond, Sprite.Rows);
				}
				// The original can draw no part of a letter: a word is gone as soon as it reaches the picture's top.
				if (Y < 0)
				{
					return;
				}
				const FSpriteImage& Image = C.Looks.Sprites[static_cast<std::size_t>(Letter)];
				FFrameItem& Item = C.Frame.Items.emplace_back();
				Item.Layer = Water != nullptr ? PlayLayer::OnScreen : PlayLayer::OverWater;
				Item.Image = Image.Image;
				Item.Ink = FInk::Clearing(Image.Clear);
				Item.Key = LetterKey;
				Item.X = X;
				Item.Y = Y;
				Item.OffsetX = Image.Box.X;
				Item.OffsetY = Image.Box.Y;
			}

			const FPictureContext& C;
			FWaterPicture* Water;
			FScreenCorner Corner;
			/** That of the first letter of words that move; 0 for those that stand. */
			uint32 Key;
		};

		std::string SecondsText(int32 Seconds)
		{
			std::string Text = std::to_string(Seconds);
			return Text.size() == 1 ? "0" + Text : Text;
		}

		/** The sums stand in the cells of the level, so where the view came to rest moves them by up to a cell. */
		int32 InCells(const FPictureContext& C, int32 X)
		{
			const int32 Rest = C.ScreenLiesInCells() ? C.ScreenCorner().X % PixelsPerColumn : 0;
			return (Rest + X) / PixelsPerColumn * PixelsPerColumn;
		}

		void WriteSums(const FPictureContext& C, const FWriter& Writer)
		{
			const int32 Right = InCells(C, 0x11e);
			const int32 RightOfPercent = InCells(C, 0x136);
			const FLevelEnd& End = C.State.End;
			const uint32 Score = C.State.Player.Score;
			Writer.WriteUpTo(std::to_string(End.TimeBonus), Right, 0x2c);
			Writer.WriteUpTo(std::to_string(End.EnemyPercent) + "%", RightOfPercent, 0x40);
			Writer.WriteUpTo(std::to_string(End.ItemPercent) + "%", RightOfPercent, 0x54);
			Writer.WriteUpTo(std::to_string(End.PerfectBonus), Right, 0x68);
			Writer.WriteUpTo(Score == 0 ? "0" : std::to_string(Score) + "0", Right, 0x90);
		}
	}

	void AddMessage(const FPictureContext& C, FWaterPicture& Water)
	{
		constexpr int32 DemoLine = 10;
		/** Above those of things. */
		constexpr uint32 FirstKey = 0x10000;
		const FWriter Writer(C, &Water);
		const FPlayWords& Words = C.World.Tables.Words;
		if (C.State.DemoPlace >= 0)
		{
			Writer.WriteCentred(Words.Demo, DemoLine);
			return;
		}
		const FMessage& Message = C.State.Message;
		// Another game's HUD greets in its own way.
		if (Message.Y <= FMessage::Gone || (Message.Text == EMessage::GetReady && !C.bHasPanel))
		{
			if (C.Output.bPauses)
			{
				constexpr int32 PauseLine = 0x1e;
				Writer.WriteCentred(Words.Pause, PauseLine);
			}
			return;
		}
		const auto Text = [&]() -> std::string {
			switch (Message.Text)
			{
			case EMessage::GetReady:
				return Words.GetReady;
			case EMessage::TimeUp:
				return Words.TimeUp;
			case EMessage::SecondsLeft:
				return SecondsText(C.State.SecondsLeft);
			case EMessage::BigGun:
				return Words.BigGun;
			case EMessage::Haha:
				return Words.Haha;
			case EMessage::Awesome:
				return Words.Awesome;
			case EMessage::Abracadabra:
				return Words.Abracadabra;
			case EMessage::GameOver:
				return "GAME OVER";
			case EMessage::None:
				break;
			}
			return {};
		};
		FWriter(C, &Water, FirstKey + (static_cast<uint32>(Message.Text) << 8)).WriteCentred(Text(), Message.Y);
	}

	void AddCountingSums(const FPictureContext& C, FWaterPicture& Water)
	{
		WriteSums(C, FWriter(C, &Water));
	}

	void AddLevelEnd(const FPictureContext& C)
	{
		const FWriter Writer(C, nullptr);
		const FPlayWords& Words = C.World.Tables.Words;
		const int32 Left = InCells(C, 10);
		Writer.Write(Words.Time, Left, 0x28);
		Writer.Write(Words.Enemies, Left, 0x3c);
		Writer.Write(Words.Items, Left, 0x50);
		Writer.Write(Words.Perfect, Left, 0x64);
		Writer.Write(Words.Score, Left, 0x8c);
		if (C.State.End.Phase == EEndPhase::Counted)
		{
			WriteSums(C, Writer);
		}
	}
}
