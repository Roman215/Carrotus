#include "Jazz2/Picture/ScreenPictures.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** What a player is told at the edges of their view, each line with a key for its letters. */
		class FMessagePictures : public FPanelPictures
		{
		public:
			using FPanelPictures::FPanelPictures;

			void AddWords(const FMessage& Message, uint32 Key) const
			{
				constexpr int32 Arrives = 40;
				constexpr int32 Leaves = 0x400;
				int32 Right = Width * 2 / 3;
				int32 Y = Height - 2 * Margin;
				if (Message.Time < Arrives)
				{
					Right += Message.Time - Arrives;
					Y += Arrives / 2 - Message.Time / 2;
				}
				else if (Message.Time >= Leaves)
				{
					Right += Message.Time - Leaves;
					Y += (Message.Time - Leaves) / 2;
				}
				FLetters(C, Font, Key).WriteBefore(Right, Y, Text(Message.Number));
			}

			/** A life for gems: its words rise from below to stand over the number of gems, and a face comes from the right to that of the others. */
			void AddLife(const FMessage& Message, uint32 Key) const
			{
				constexpr int32 Arrives = FMessage::LifeArrives;
				constexpr int32 Leaves = 0x20;
				constexpr int32 WordsRise = 0x70;
				constexpr uint32 OneMoreKey = 0x80;
				constexpr uint32 PictureKey = 0xff;
				constexpr std::string_view OneMore = "+1";
				/** Over the number of lives, which the program's own places for it are not; that of a panel lies below the view. */
				constexpr int32 Beside = 32;
				const int32 Above = C.bHasPanel ? 14 : 28;
				const int32 Time = Message.Time;
				const int32 Left = std::max(Leaves - Time, 0);
				// The program has them in the middle of the gems' line, where it never came to show them.
				const int32 WordsY = std::max(Height + Apart(Time - WordsRise), Height - Apart(20)) + Apart(2 * Left);
				FLetters(C, Font, Key).Write(FTextPlace::Middle(0, WordsY), Text(TextNumber::NewLife));
				const int32 X = C.FaceColumn + std::max(Time - Arrives, 0) * (Width - C.FaceColumn) / Arrives;
				FLetters(C, EFont::Small, Key + OneMoreKey).Write(FTextPlace::Left(X + Beside, Height - Above + (C.bHasPanel ? Apart(2 * Left) : -Left / 2)), OneMore);
				if (Time > Arrives)
				{
					ShowFace(X).Key = Key + PictureKey;
				}
			}

			/** Coins or gems that are taken fly to where their number stands; or the coins that a warp still wants. */
			void AddCoins(const FMessage& Message, int32 Earlier, uint32 Key) const
			{
				constexpr int32 Arrives = 16;
				constexpr int32 Leaves = 0x800;
				constexpr int32 PictureKey = 0xff;
				const FPlayer& P = C.Player();
				const bool bMissing = Message.Number < 0;
				int32 X = Width - Apart(150);
				int32 Y = Height - Margin - 5 - Earlier * Margin;
				if (Message.Time < Arrives)
				{
					X += Arrives - Message.Time;
					Y += Arrives - Message.Time;
				}
				else if (Message.Time >= Leaves)
				{
					X += Message.Time - Leaves;
					Y += Message.Time - Leaves;
				}
				const FLetters Letters(C, Font, Key);
				const int32 Which = std::max(Message.Number, 0) % 10;
				const int32 Gem = Which % 5;
				const int32 Has = Gem == 0 ? P.Coins : C.World.Mode == EGameMode::TreasureHunt ? P.Gems[0] : P.Gems[static_cast<std::size_t>(Gem - 1)];
				Letters.Write(FTextPlace::Left(X + 12, Y), "x" + std::to_string(bMissing ? Message.Amount : Has));
				if (bMissing)
				{
					Letters.Write(FTextPlace::Left(X - (bLarge ? 90 : 60), Y), Text(TextNumber::Need));
				}
				FFrameItem& Item = ShowSign(Which, Gem, Key + PictureKey);
				Item.X = X * Pixel;
				Item.Y = Y * Pixel;
				if (Message.Time < Arrives && !bMissing)
				{
					const int32 FromX = C.OnScreenX(Message.X);
					const int32 FromY = C.OnScreenY(Message.Y);
					Item.X = (Item.X - FromX) / Arrives * Message.Time + FromX;
					Item.Y = (Item.Y - FromY) / Arrives * Message.Time + FromY;
				}
				if (bMissing && C.Art.bEnglish)
				{
					Letters.Write(FTextPlace::Left(X + 60, Y), C.World.Tables.More);
				}
			}

			/** A line of comfort after a death. One that begins with a space stands small at the bottom, the others large in the middle. */
			void AddHint(const FMessage& Message, uint32 Key) const
			{
				constexpr int32 Lasts = FMessage::HintLasts;
				constexpr int32 LargeFrom = 320;
				const int32 Time = Lasts - Message.Time;
				const int32 Away = StepsAway(Time, Lasts);
				const std::string_view Words = Text(TextNumber::FirstHint + Message.Amount);
				if (Time >= Lasts)
				{
					return;
				}
				if (Words.starts_with(' '))
				{
					FLetters(C, EFont::Small, Key).Write(FTextPlace::Middle(Aside(Away), Height - 20), Words.substr(1));
					return;
				}
				FLetters(C, Width < LargeFrom ? EFont::Small : EFont::Large, Key)
					.WriteCircling(FTextPlace::Middle(Aside(Away), Height / 2), Time * 0x10, Wilder(0x4000, Away), Words);
			}

			/** What a sign in the level says. */
			void AddHelp(const FMessage& Message, uint32 Key) const
			{
				constexpr int32 Lasts = 0x1a4;
				const int32 Time = Lasts + Message.Time;
				const int32 Away = StepsAway(Time, Lasts);
				if (Time < Lasts && Message.Number >= 0 && Message.Number < FLevelFile::HelpTexts)
				{
					FLetters(C, EFont::Small, Key).WriteCircling(FTextPlace::Middle(Aside(Away), 10), Time * 0x10, Wilder(0x8000, Away),
						C.World.Level.Help[static_cast<std::size_t>(Message.Number)]);
				}
			}

		private:
			static int32 Aside(int32 Away) { return Away * std::abs(Away) / 20; }
			/** The further a line is from its place, the more its letters swing. */
			static int32 Wilder(int32 Calm, int32 Away) { return Calm - std::abs(Away) * 220; }

			/** 0 is a coin and 5 the big one; the others are four kinds of gems, single ones and those of a ring. */
			FFrameItem& ShowSign(int32 Which, int32 Gem, uint32 Key) const
			{
				constexpr int32 Coin = 84;
				constexpr int32 BigCoin = 37;
				constexpr int32 SingleGem = 35;
				constexpr int32 RingGem = 22;
				const int32 Number = Which == 0 ? Coin : Which == 5 ? BigCoin : Which < 5 ? SingleGem : RingGem;
				const int32 Frame = FrameAfter(AnimationOf(AnimationSet::Pickups, Number), C.State.Steps / 4);
				return Gem == 0 ? Show(0, 0, Frame, Key) : ShowGem(0, 0, Frame, Gem - 1, Key);
			}
		};
	}

	void AddMessages(const FViewContext& C)
	{
		constexpr uint32 FirstKey = 0x80000000;
		const FMessagePictures Pictures(C);
		const auto& Messages = C.Player().MessagesShown;
		int32 CoinLines = 0;
		for (std::size_t Slot = 0; Slot < Messages.size(); ++Slot)
		{
			const FMessage& Message = Messages[Slot];
			const uint32 Key = FirstKey + (static_cast<uint32>(Message.Kind) << 12) + (static_cast<uint32>(Slot) << 8);
			switch (Message.Kind)
			{
			case FMessage::Words:
				Pictures.AddWords(Message, Key);
				break;
			case FMessage::Coins:
				Pictures.AddCoins(Message, CoinLines++, Key);
				break;
			case FMessage::Hint:
				// With another game's panel its greeting stands over a level's beginning, and nothing after a death.
				if (!C.bIsCovered && !C.bHasPanel)
				{
					Pictures.AddHint(Message, Key);
				}
				break;
			case FMessage::Text:
				Pictures.AddHelp(Message, Key);
				break;
			case FMessage::Life:
				if (C.World.Fixes.bLifeForGems)
				{
					Pictures.AddLife(Message, Key);
				}
				break;
			default:
				break;
			}
		}
	}
}
