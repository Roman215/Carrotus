#include "Episodes/LevelText.h"

#include "Foundation/KeyValueText.h"
#include "Mods/WordFile.h"

#include <algorithm>
#include <charconv>

namespace Carrotus::Episodes
{
	namespace
	{
		constexpr std::string_view Blanks = " \t\r";
		constexpr char AsItWas = '.';
		constexpr char Times = '*';

		/** Cuts a piece off the front, up to a sign, which goes as well. */
		std::string_view TakeUpTo(std::string_view& Text, std::string_view Signs)
		{
			const std::size_t End = std::min(Text.find_first_of(Signs), Text.size());
			const std::string_view Piece = Text.substr(0, End);
			Text.remove_prefix(std::min(End + 1, Text.size()));
			return Piece;
		}

		std::string_view Trimmed(std::string_view Text)
		{
			const std::size_t First = Text.find_first_not_of(Blanks);
			return First == std::string_view::npos ? std::string_view() : Text.substr(First, Text.find_last_not_of(Blanks) - First + 1);
		}

		std::optional<int32> NumberIn(std::string_view Text)
		{
			int32 Number = 0;
			const auto Read = std::from_chars(Text.data(), Text.data() + Text.size(), Number);
			return Read.ec == std::errc() && Read.ptr == Text.data() + Text.size() && Number >= 0 ? std::optional(Number) : std::nullopt;
		}

		template <typename TEntries>
		auto Find(TEntries& Entries, std::string_view Name)
		{
			return std::ranges::find(Entries, Name, [](const auto& Entry) { return std::string_view(Entry.first); });
		}

		/** Adds a stretch of equal cells to a row. */
		void AddStretch(std::string& Row, const std::string& Cell, int32 Count)
		{
			Row += ' ' + Cell;
			if (Count > 1)
			{
				Row += Times + std::to_string(Count);
			}
		}
	}

	FLevelText::FLevelText(std::span<const uint8> File)
	{
		std::string_view Text = Mods::TextOf(File);
		std::string* Section = nullptr;
		while (!Text.empty())
		{
			const std::string_view Line = Trimmed(TakeUpTo(Text, "\n"));
			if (Line.empty() || Line.front() == '#')
			{
				continue;
			}
			if (Line.front() == '[' && Line.back() == ']')
			{
				Section = &Sections.emplace_back(Trimmed(Line.substr(1, Line.size() - 2)), std::string()).second;
			}
			else if (Section != nullptr)
			{
				*Section += std::string(Line) + '\n';
			}
			else
			{
				const FKeyValueReader Alone(Line);
				for (const auto& [Name, Value] : Alone.Prefixed(""))
				{
					SetWord(Name, Mods::Unquoted(Value));
				}
			}
		}
	}

	std::optional<std::string> FLevelText::Word(std::string_view Name) const
	{
		const auto Found = Find(Words, Name);
		return Found != Words.end() ? std::optional(Found->second) : std::nullopt;
	}

	void FLevelText::SetWord(std::string_view Name, std::string Text)
	{
		if (const auto Found = Find(Words, Name); Found != Words.end())
		{
			Found->second = std::move(Text);
			return;
		}
		Words.emplace_back(Name, std::move(Text));
	}

	void FLevelText::DropWord(std::string_view Name)
	{
		std::erase_if(Words, [Name](const auto& Entry) { return Entry.first == Name; });
	}

	std::string_view FLevelText::Section(std::string_view Name) const
	{
		const auto Found = Find(Sections, Name);
		return Found != Sections.end() ? std::string_view(Found->second) : std::string_view();
	}

	void FLevelText::SetSection(std::string_view Name, std::string Lines)
	{
		const auto Found = Find(Sections, Name);
		if (Lines.empty())
		{
			std::erase_if(Sections, [Name](const auto& Entry) { return Entry.first == Name; });
		}
		else if (Found != Sections.end())
		{
			Found->second = std::move(Lines);
		}
		else
		{
			Sections.emplace_back(Name, std::move(Lines));
		}
	}

	std::vector<uint8> FLevelText::Write(std::string_view Heading) const
	{
		FKeyValueWriter Writer(Heading);
		for (const auto& [Name, Text] : Words)
		{
			Writer.Line(Name, Mods::Quoted(Text));
		}
		std::string Out = std::move(Writer).Text();
		for (const auto& [Name, Lines] : Sections)
		{
			Out += "\n[" + Name + "]\n" + Lines;
		}
		return {Out.begin(), Out.end()};
	}

	std::string WriteCells(int32 Width, std::span<const uint32> Was, std::span<const uint32> Is, const FCellWords& Words)
	{
		std::string Out;
		const std::size_t Across = static_cast<std::size_t>(Width);
		for (std::size_t Row = 0; (Row + 1) * Across <= std::min(Was.size(), Is.size()); ++Row)
		{
			const std::span<const uint32> Before = Was.subspan(Row * Across, Across);
			const std::span<const uint32> Now = Is.subspan(Row * Across, Across);
			const auto IsAsBefore = [&](std::size_t Column) { return Before[Column] == Now[Column]; };
			std::string Line;
			for (std::size_t Column = 0; Column < Across;)
			{
				std::size_t End = Column + 1;
				if (IsAsBefore(Column))
				{
					for (; End < Across && IsAsBefore(End); ++End)
					{
					}
					if (End < Across)
					{
						AddStretch(Line, std::string(1, AsItWas), static_cast<int32>(End - Column));
					}
				}
				else
				{
					for (; End < Across && !IsAsBefore(End) && Now[End] == Now[Column]; ++End)
					{
					}
					AddStretch(Line, Words.Say(Now[Column]), static_cast<int32>(End - Column));
				}
				Column = End;
			}
			if (!Line.empty())
			{
				Out += std::to_string(Row) + ':' + Line + '\n';
			}
		}
		return Out;
	}

	int32 ReadCells(std::string_view Lines, int32 Width, std::span<uint32> Cells, const FCellWords& Words)
	{
		int32 Unread = 0;
		const std::size_t Across = static_cast<std::size_t>(Width);
		while (!Lines.empty())
		{
			std::string_view Line = TakeUpTo(Lines, "\n");
			const std::optional<int32> Row = NumberIn(Trimmed(TakeUpTo(Line, ":")));
			if (!Row || (static_cast<std::size_t>(*Row) + 1) * Across > Cells.size())
			{
				++Unread;
				continue;
			}
			const std::span<uint32> Now = Cells.subspan(static_cast<std::size_t>(*Row) * Across, Across);
			std::size_t Column = 0;
			while (!Line.empty())
			{
				std::string_view Stretch = TakeUpTo(Line, Blanks);
				if (Stretch.empty())
				{
					continue;
				}
				const std::string_view Cell = TakeUpTo(Stretch, std::string_view(&Times, 1));
				const std::optional<int32> Count = Stretch.empty() ? 1 : NumberIn(Stretch);
				const bool bStays = Cell == std::string_view(&AsItWas, 1);
				const std::optional<uint32> Is = bStays ? std::nullopt : Words.Read(Cell);
				if (!Count || (!bStays && !Is) || Column + static_cast<std::size_t>(*Count) > Across)
				{
					++Unread;
					// Where the rest of the row belongs is not known without the count.
					Column += static_cast<std::size_t>(Count.value_or(1));
					if (!Count || Column > Across)
					{
						break;
					}
					continue;
				}
				if (Is)
				{
					std::ranges::fill(Now.subspan(Column, static_cast<std::size_t>(*Count)), *Is);
				}
				Column += static_cast<std::size_t>(*Count);
			}
		}
		return Unread;
	}
}
