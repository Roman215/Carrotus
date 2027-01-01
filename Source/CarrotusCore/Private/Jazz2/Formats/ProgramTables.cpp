#include "Jazz2/Formats/ProgramTables.h"

#include "Jazz2/Formats/ByteReader.h"

#include <algorithm>
#include <bit>
#include <utility>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** A program this reader knows, told by the time it was built, and where in memory its tables stand. */
		struct FKnownProgram
		{
			uint32 BuildTime;
			uint32 Luck;
			uint32 Gems;
			uint32 More;
			uint32 Go;
			uint32 Cheats;
			uint32 Version;
			uint32 MenuSounds;
			uint32 EpisodeWord;
			uint32 SelectLevel;
			uint32 StandardLevel;
			uint32 CustomLevel;
			uint32 ScoreNames;
			uint32 GameLevels;
			uint32 LanguageFiles;
			uint32 LogoKeys;
			uint32 CreditsFade;
			uint32 AmigaPeriods;
			uint32 AmigaRates;
			uint32 TitlePicture;
			/** Only the edition for Christmas has one. */
			uint32 Headline;
		};

		constexpr FKnownProgram KnownPrograms[] = {
			{0x376a194c, 0x4d0538, 0x4ce290, 0x4c68ec, 0x4c68c8, 0x4cd548, 0x4c9bec, 0x4cc72c, 0x4cc54c, 0x4cc7b4, 0x4cc7a4, 0x4cc794, 0x4cc5c8, 0x4c169c, 0x4c68f8, 0x4cc910,
				0x4c1620, 0x4dcc58, 0x4dcd20, 0x4cc780, 0},
			{0x383a85e8, 0x4d03f8, 0x4ce1c0, 0x4c6914, 0x4c68f0, 0x4cd478, 0x4c9af0, 0x4cc64c, 0x4cc49c, 0x4cc6e0, 0x4cc6d0, 0x4cc6c0, 0x4cc4e4, 0x4c169c, 0x4c6920, 0x4cc840,
				0x4c1620, 0x4dcb18, 0x4dcbe0, 0x4cc6ac, 0x4cc698},
		};

		constexpr uint32 ImageBase = 0x400000;

		/** Finds what stands at an address once the program is loaded; nothing where the file holds none of it. */
		std::span<const uint8> AtAddress(std::span<const uint8> Program, std::size_t Header, uint32 Address, std::size_t Size)
		{
			constexpr std::size_t FileHeaderSize = 24;
			constexpr std::size_t SectionSize = 40;
			FByteReader Reader(Program, Header + 6);
			const std::size_t SectionCount = Reader.U16();
			Reader.Skip(12);
			const std::size_t OptionalSize = Reader.U16();
			const std::size_t Sections = Header + FileHeaderSize + OptionalSize;
			for (std::size_t Index = 0; Index < SectionCount; ++Index)
			{
				FByteReader Section(Program, Sections + Index * SectionSize + 12);
				const uint32 Start = Section.U32() + ImageBase;
				const uint32 StoredSize = Section.U32();
				const uint32 Offset = Section.U32();
				if (Section.Ok() && Address >= Start && Address - Start + Size <= StoredSize && Offset + (Address - Start) + Size <= Program.size())
				{
					return Program.subspan(Offset + (Address - Start), Size);
				}
			}
			return {};
		}

		void ReadLogoKeys(std::span<const uint8> Found, std::span<FLogoKey> Keys)
		{
			FByteReader Reader(Found);
			for (FLogoKey& Key : Keys)
			{
				Key.Time = Reader.S32();
				Key.bWhirls = Reader.U32() != 0;
				for (FLogoKey::FPlace* const Place : {&Key.Turn, &Key.Eye, &Key.Light})
				{
					std::ranges::generate(*Place, [&] { return std::bit_cast<float>(Reader.U32()); });
				}
			}
		}

		void ReadNumbers(std::span<const uint8> Found, std::span<uint16> Numbers)
		{
			FByteReader Reader(Found);
			std::ranges::generate(Numbers, [&] { return Reader.U16(); });
		}

		std::string WordOf(std::span<const uint8> Found)
		{
			return {Found.begin(), std::ranges::find(Found, uint8{0})};
		}
	}

	TResult<FProgramTables> ReadProgramTables(std::span<const uint8> Program)
	{
		constexpr std::size_t HeaderOffsetPlace = 0x3c;
		const std::size_t Header = FByteReader(Program, HeaderOffsetPlace).U32();
		FByteReader Reader(Program, Header);
		constexpr uint32 ProgramMark = 0x4550;
		const bool bIsProgram = Reader.U32() == ProgramMark;
		Reader.Skip(sizeof(uint32));
		const uint32 BuildTime = Reader.U32();
		const FKnownProgram* Known = std::find_if(std::begin(KnownPrograms), std::end(KnownPrograms),
			[BuildTime](const FKnownProgram& Each) { return Each.BuildTime == BuildTime; });
		FProgramTables Tables;
		if (!bIsProgram || !Reader.Ok() || Known == std::end(KnownPrograms))
		{
			return MakeError("the game's program is not one this reader knows");
		}
		constexpr std::size_t NumberSize = 4;
		constexpr std::size_t GemSize = 8 * NumberSize;
		const std::span<const uint8> Luck = AtAddress(Program, Header, Known->Luck, Tables.Luck.size());
		const std::span<const uint8> Gems = AtAddress(Program, Header, Known->Gems, Tables.Gems.size() * GemSize);
		const std::span<const uint8> Sounds = AtAddress(Program, Header, Known->MenuSounds, Tables.MenuSounds.size() * NumberSize);
		constexpr std::size_t LogoKeySize = 11 * NumberSize;
		const std::span<const uint8> Logo = AtAddress(Program, Header, Known->LogoKeys, Tables.LogoKeys.size() * LogoKeySize);
		const std::span<const uint8> Fade = AtAddress(Program, Header, Known->CreditsFade, Tables.CreditsFade.size());
		const std::span<const uint8> Periods = AtAddress(Program, Header, Known->AmigaPeriods, sizeof(FAmigaTuning::Periods));
		const std::span<const uint8> Rates = AtAddress(Program, Header, Known->AmigaRates, sizeof(FAmigaTuning::Rates));
		const auto Shorter = [] { return MakeError("the game's program is shorter than it should be"); };
		if (Luck.empty() || Gems.empty() || Sounds.empty() || Logo.empty() || Fade.empty() || Periods.empty() || Rates.empty())
		{
			return Shorter();
		}
		const auto WordAt = [&](uint32 Address)
		{
			constexpr std::size_t LongestWord = 32;
			return WordOf(AtAddress(Program, Header, Address, LongestWord));
		};
		const std::pair<std::string*, uint32> Words[] = {{&Tables.More, Known->More}, {&Tables.Go, Known->Go}, {&Tables.Version, Known->Version}, {&Tables.EpisodeWord, Known->EpisodeWord},
			{&Tables.SelectLevel, Known->SelectLevel}, {&Tables.StandardLevel, Known->StandardLevel}, {&Tables.CustomLevel, Known->CustomLevel},
			{&Tables.TitlePicture, Known->TitlePicture}};
		for (const auto& [Word, Address] : Words)
		{
			*Word = WordAt(Address);
			if (Word->empty())
			{
				return Shorter();
			}
		}
		Tables.bIsForChristmas = Known->Headline != 0;
		Tables.Headline = Tables.bIsForChristmas ? WordAt(Known->Headline) : std::string();
		std::ranges::copy(Luck, Tables.Luck.begin());
		std::ranges::copy(Fade, Tables.CreditsFade.begin());
		ReadLogoKeys(Logo, Tables.LogoKeys);
		ReadNumbers(Periods, Tables.AmigaTuning.Periods);
		ReadNumbers(Rates, Tables.AmigaTuning.Rates);
		for (std::size_t Gem = 0; Gem < Tables.Gems.size(); ++Gem)
		{
			for (std::size_t Each = 0; Each < Tables.Gems[Gem].size(); ++Each)
			{
				Tables.Gems[Gem][Each] = Gems[Gem * GemSize + Each * NumberSize];
			}
		}
		FByteReader SoundReader(Sounds, 0);
		std::ranges::generate(Tables.MenuSounds, [&] { return static_cast<int32>(SoundReader.U32()); });
		const auto ReadList = [&](uint32 Address, std::span<std::string> List)
		{
			FByteReader Places(AtAddress(Program, Header, Address, List.size() * NumberSize), 0);
			std::ranges::generate(List, [&] { return WordAt(Places.U32()); });
			return std::ranges::none_of(List, &std::string::empty);
		};
		const uint32 LanguageNames = Known->LanguageFiles + FProgramTables::LanguageCount * NumberSize;
		if (!ReadList(Known->Cheats, Tables.Cheats) || !ReadList(Known->ScoreNames, Tables.ScoreNames) || !ReadList(Known->GameLevels, Tables.GameLevels)
			|| !ReadList(Known->LanguageFiles, Tables.LanguageFiles) || !ReadList(LanguageNames, Tables.LanguageNames))
		{
			return Shorter();
		}
		return Tables;
	}
}
