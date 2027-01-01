#include "Mods/WordFile.h"

#include "Foundation/KeyValueText.h"
#include "Mods/ModFiles.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <format>

namespace Carrotus::Mods
{
	namespace
	{
		constexpr uint8 FirstOdd = 0x80;
		/** What Windows has at 80h to 9fh, where Latin-1 has nothing one could read; 0 for the few that are nothing here either. */
		constexpr std::array<uint16, 32> Odd{0x20ac, 0, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017d, 0, 0,
			0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0, 0x017e, 0x0178};

		/** The letter's number among all of the world's; 0 for none. */
		uint32 CodeOf(uint8 Letter)
		{
			const std::size_t InOdd = static_cast<std::size_t>(Letter) - FirstOdd;
			return Letter >= FirstOdd && InOdd < Odd.size() ? Odd[InOdd] : Letter;
		}

		void AppendUtf8(std::string& Out, uint32 Code)
		{
			if (Code < 0x80)
			{
				Out += static_cast<char>(Code);
			}
			else if (Code < 0x800)
			{
				Out += {static_cast<char>(0xc0 | Code >> 6), static_cast<char>(0x80 | (Code & 0x3f))};
			}
			else
			{
				Out += {static_cast<char>(0xe0 | Code >> 12), static_cast<char>(0x80 | (Code >> 6 & 0x3f)), static_cast<char>(0x80 | (Code & 0x3f))};
			}
		}

		/** Takes a letter off the front of a text in UTF-8; as the game has it, or a question mark for one it has not. */
		char TakeLetter(std::string_view& Text)
		{
			const auto First = static_cast<uint8>(Text.front());
			const std::size_t Size = First < 0x80 ? 1 : First < 0xe0 ? 2 : First < 0xf0 ? 3 : 4;
			uint32 Code = Size == 1 ? First : First & (0x7fu >> Size);
			for (std::size_t Index = 1; Index < std::min(Size, Text.size()); ++Index)
			{
				Code = Code << 6 | (static_cast<uint8>(Text[Index]) & 0x3fu);
			}
			Text.remove_prefix(std::min(Size, Text.size()));
			if (Code < FirstOdd || (Code >= FirstOdd + Odd.size() && Code <= 0xff))
			{
				return static_cast<char>(Code);
			}
			const auto Found = std::ranges::find(Odd, Code);
			return Found != Odd.end() ? static_cast<char>(FirstOdd + (Found - Odd.begin())) : '?';
		}

		/** What stands behind a backslash. */
		char TakeSign(std::string_view& Text)
		{
			const char Sign = Text.empty() ? '\\' : Text.front();
			Text.remove_prefix(Text.empty() ? 0 : 1);
			if (Sign == 'n')
			{
				return '\n';
			}
			constexpr std::size_t Digits = 2;
			uint8 Letter = 0;
			if (Sign == 'x' && Text.size() >= Digits && std::from_chars(Text.data(), Text.data() + Digits, Letter, 16).ptr == Text.data() + Digits)
			{
				Text.remove_prefix(Digits);
				return static_cast<char>(Letter);
			}
			return Sign;
		}
	}

	std::string Quoted(std::string_view Text)
	{
		std::string Out = "\"";
		for (const char Each : Text)
		{
			const auto Letter = static_cast<uint8>(Each);
			const uint32 Code = CodeOf(Letter);
			if (Each == '\n')
			{
				Out += "\\n";
			}
			else if (Each == '\\')
			{
				Out += "\\\\";
			}
			else if (Letter < ' ' || Letter == 0x7f || Code == 0)
			{
				Out += std::format("\\x{:02x}", Letter);
			}
			else
			{
				AppendUtf8(Out, Code);
			}
		}
		return Out + "\"";
	}

	std::string Unquoted(std::string_view Text)
	{
		if (Text.size() >= 2 && Text.front() == '"' && Text.back() == '"')
		{
			Text = Text.substr(1, Text.size() - 2);
		}
		std::string Out;
		while (!Text.empty())
		{
			if (Text.front() == '\\')
			{
				Text.remove_prefix(1);
				Out += TakeSign(Text);
			}
			else
			{
				Out += TakeLetter(Text);
			}
		}
		return Out;
	}

	std::string_view TextOf(std::span<const uint8> File)
	{
		constexpr std::string_view Mark = "\xef\xbb\xbf";
		std::string_view Text(reinterpret_cast<const char*>(File.data()), File.size());
		Text.remove_prefix(Text.starts_with(Mark) ? Mark.size() : 0);
		return Text;
	}

	std::vector<uint8> WriteWords(std::string_view Heading, std::span<const FNamedWord> Words)
	{
		FKeyValueWriter Writer(Heading);
		for (const FNamedWord& Word : Words)
		{
			Writer.Line(Word.Name, Quoted(*Word.Text));
		}
		return {Writer.Text().begin(), Writer.Text().end()};
	}

	void ReadWords(std::span<const uint8> File, std::span<const FNamedWord> Words)
	{
		const FKeyValueReader Reader(TextOf(File));
		for (const FNamedWord& Word : Words)
		{
			if (const std::string* const Found = Reader.Find(Word.Name))
			{
				*Word.Text = Unquoted(*Found);
			}
		}
	}

	std::vector<uint8> LinesOtherwise(std::span<const uint8> Game, std::span<const uint8> Own)
	{
		const std::string_view GameText = TextOf(Game);
		const FKeyValueReader InGame(GameText);
		std::string Otherwise;
		std::string_view Rest = TextOf(Own);
		while (!Rest.empty())
		{
			const std::size_t End = std::min(Rest.find('\n'), Rest.size());
			const std::string_view Line = Rest.substr(0, End);
			Rest.remove_prefix(std::min(End + 1, Rest.size()));
			const FKeyValueReader Alone(Line);
			for (const auto& [Name, Text] : Alone.Prefixed(""))
			{
				const std::string* const Known = InGame.Find(Name);
				if (Known == nullptr || Unquoted(*Known) != Unquoted(Text))
				{
					Otherwise += std::string(Name) + " = " + std::string(Text) + "\n";
				}
			}
		}
		return {Otherwise.begin(), Otherwise.end()};
	}

	void PutOver(const FModFiles& Mods, std::string_view Name, std::span<const FNamedWord> Words)
	{
		for (const FModFiles::FFile& File : Mods.For(std::string(Folder::Words) + "/" + std::string(Name)))
		{
			ReadWords(Mods.Read(File), Words);
		}
	}
}
