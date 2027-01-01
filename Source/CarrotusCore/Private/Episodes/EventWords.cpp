#include "EventWords.h"

#include "Episodes/ThingSource.h"
#include "Jazz2/Formats/LevelFile.h"

#include <algorithm>
#include <format>

namespace Carrotus::Episodes
{
	namespace EventWord = Jazz2::EventWord;
	static_assert(EventWord::Awake == OtherGameMark);

	namespace
	{
		constexpr char OfOtherGame = '@';

		FCellWords WordsOfSecondGame()
		{
			constexpr char Difficulty = '~';
			constexpr char Shines = '!';
			constexpr char Numbers = ':';
			return {[](uint32 Cell) {
						if ((Cell & EventWord::Awake) != 0)
						{
							return std::format("{}{:x}", RawSign, Cell);
						}
						std::string Name = std::to_string(Cell & EventWord::NumberMask);
						if (const uint32 Which = Cell >> EventWord::DifficultyShift & EventWord::DifficultyMask; Which != 0)
						{
							Name += Difficulty + std::to_string(Which);
						}
						if ((Cell & EventWord::Illuminated) != 0)
						{
							Name += Shines;
						}
						if (const uint32 Own = Cell >> EventWord::ParameterShift; Own != 0)
						{
							Name += Numbers + std::format("{:x}", Own);
						}
						return Name;
					},
				[](std::string_view Text) -> std::optional<uint32> {
					if (const std::optional<uint32> Word = RawIn(Text))
					{
						return Word;
					}
					const auto Take = [&Text] {
						constexpr std::string_view Signs = "~!:";
						const std::size_t End = std::min(Text.find_first_of(Signs, 1), Text.size());
						const std::string_view Piece = Text.substr(0, End);
						Text.remove_prefix(End);
						return Piece;
					};
					std::optional<uint32> Word = Text.empty() ? std::nullopt : NumberUpTo(Take(), EventWord::NumberMask);
					while (Word && !Text.empty())
					{
						const char Sign = Text.front();
						const std::string_view Piece = Take().substr(1);
						const std::optional<uint32> Part = Sign == Shines && Piece.empty() ? std::optional(EventWord::Illuminated)
							: Sign == Difficulty                                          ? NumberUpTo(Piece, EventWord::DifficultyMask)
																						  : NumberUpTo(Piece, ~0u >> EventWord::ParameterShift, Hexadecimal);
						const int32 Shift = Sign == Shines ? 0 : Sign == Difficulty ? EventWord::DifficultyShift : EventWord::ParameterShift;
						Word = Part ? std::optional(*Word | *Part << Shift) : std::nullopt;
					}
					return Word;
				}};
		}
	}

	FCellWords SecondEventWords()
	{
		const auto IsBrought = [](uint32 Number) { return Number >= FirstBroughtThing && Number <= LastBroughtThing; };
		return {[IsBrought](uint32 Cell) {
					const uint32 Number = Cell & ~OtherGameMark;
					return IsOfFirstGame(Cell) && IsBrought(Number) ? OfOtherGame + std::to_string(Number) : WordsOfSecondGame().Say(Cell);
				},
			[IsBrought](std::string_view Text) -> std::optional<uint32> {
				if (!Text.starts_with(OfOtherGame))
				{
					return WordsOfSecondGame().Read(Text);
				}
				const std::optional<uint32> Number = NumberUpTo(Text.substr(1), LastBroughtThing);
				return Number && IsBrought(*Number) ? std::optional(*Number | OtherGameMark) : std::nullopt;
			}};
	}

	FCellWords FirstEventWords()
	{
		return {[](uint32 Cell) { return IsOfSecondGame(Cell) ? OfOtherGame + WordsOfSecondGame().Say(Cell & ~OtherGameMark) : std::to_string(Cell); },
			[](std::string_view Text) -> std::optional<uint32> {
				if (!Text.starts_with(OfOtherGame))
				{
					return NumberUpTo(Text, LastBroughtThing);
				}
				const std::optional<uint32> Word = WordsOfSecondGame().Read(Text.substr(1));
				return Word ? std::optional(*Word | OtherGameMark) : std::nullopt;
			}};
	}
}
