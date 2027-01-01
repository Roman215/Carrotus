#include "Jazz1/Formats/MenuWords.h"

#include "Jazz1/Formats/ProgramSegments.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::size_t KeysOffset = 0x14;
		constexpr std::size_t FirstNamesOffset = 0x20;
		constexpr std::size_t FirstNameSize = 8;
		constexpr std::size_t EpisodesOffset = 0x70;
		constexpr std::size_t EpisodeNameSize = 0x15;

		/** Where one of the game's programs has the words that differ from the other's; 0 for one it lacks. */
		struct FWordPlaces
		{
			std::size_t LevelOne;
			std::size_t LevelTwo;
			std::size_t LevelThree;
			std::size_t SecretLevel;
			std::size_t BossPlanet;
			std::size_t BossLevel;
			std::size_t Level;
			std::array<std::size_t, 7> Numbers;
			std::size_t BonusLevel;
			std::size_t SkippingLevel;
			std::size_t CollectAllGems;
			std::size_t MusicFile;
			/** How much earlier all those after them lie. */
			std::size_t Shift;
		};

		constexpr FWordPlaces InJazz{0xd57, 0xd6f, 0xd7a, 0xd62, 0xd87, 0xd8c, 0xd97, {0xd9f, 0xda3, 0xda7, 0xdad, 0xdb2, 0xdb7, 0xdbb},
			0xdc3, 0xdd0, 0xde7, 0x13c7, 0};
		constexpr FWordPlaces InHolidayHare{0, 0, 0, 0xd93, 0xd57, 0xd5c, 0xd67, {0xd6f, 0xd73, 0xd77, 0xd7d, 0xd82, 0xd87, 0xd8b}, 0xda0,
			0xdad, 0xdc4, 0x12dc, 0xeb};
		constexpr std::array Programs{InJazz, InHolidayHare};

		/** A program is told by the words of the high scores, which lie one after another; so long are they. */
		constexpr std::size_t ScoreWordsOffset = 0x395f;
		constexpr std::array<uint8, 7> ScoreWordLengths{11, 4, 7, 5, 6, 1, 4};

		bool LieScoreWordsAt(std::span<const uint8> Code, std::size_t Offset)
		{
			return std::ranges::all_of(ScoreWordLengths,
				[&](uint8 Length)
				{
					const bool bFits = Offset < Code.size() && Code[Offset] == Length;
					Offset += std::size_t{Length} + 1;
					return bFits;
				});
		}
	}

	TResult<FMenuWords> ReadMenuWords(std::span<const uint8> Program)
	{
		const std::span<const uint8> Data = FindProgramSegment(Program, ProgramSegment::Data);
		const std::span<const uint8> Menus = FindProgramSegment(Program, ProgramSegment::Menus);
		const std::span<const uint8> Travels = FindProgramSegment(Program, ProgramSegment::Travels);
		const auto Places = std::ranges::find_if(
			Programs, [&](const FWordPlaces& Candidate) { return LieScoreWordsAt(Menus, ScoreWordsOffset - Candidate.Shift); });
		if (Places == Programs.end() || Data.size() < EpisodesOffset + FMenuWords::EpisodeCount * EpisodeNameSize)
		{
			return MakeError("the game's program has no menus this reader knows");
		}
		const auto Early = [&](std::size_t Offset) { return Offset == 0 ? std::string() : ReadProgramWord(Menus, Offset); };
		const auto Late = [&](std::size_t Offset) { return ReadProgramWord(Menus, Offset - Places->Shift); };
		const auto Of = [](std::span<const uint8> Segment, std::size_t Offset) { return ReadProgramWord(Segment, Offset); };

		FMenuWords Words;
		Words.Loading = Early(0xd41);
		Words.LevelOne = Early(Places->LevelOne);
		Words.SecretLevel = Early(Places->SecretLevel);
		Words.LevelTwo = Early(Places->LevelTwo);
		Words.LevelThree = Early(Places->LevelThree);
		Words.BossPlanet = Early(Places->BossPlanet);
		Words.BossLevel = Early(Places->BossLevel);
		Words.Level = Early(Places->Level);
		std::ranges::transform(Places->Numbers, Words.Numbers.begin(), Early);
		Words.BonusLevel = Early(Places->BonusLevel);
		Words.SkippingLevel = Early(Places->SkippingLevel);
		Words.CollectAllGems = Early(Places->CollectAllGems);
		Words.MusicFile = Early(Places->MusicFile);

		Words.SumsTitle = Late(0x2544);
		Words.StagesFinished = Late(0x255b);
		Words.TotalGems = Late(0x256b);
		Words.AverageTime = Late(0x2576);
		Words.PressAnyKey = Late(0x2581);
		Words.Yes = Late(0x299a);
		Words.No = Late(0x299e);
		Words.ErrorTitle = Late(0x38aa);
		Words.WriteProtected = Late(0x38b0);
		Words.ScoresNotWritten = Late(0x38c5);
		Words.ScoresTitle = Late(0x395f);
		Words.ScoresName = Late(0x396b);
		Words.ScoresEpisode = Late(0x3970);
		Words.ScoresScore = Late(0x3978);
		Words.Cheated = Late(0x397e);
		Words.Point = Late(0x3985);
		Words.Millions = Late(0x3987);
		Words.EmptySlot = Late(0x5009);
		Words.LoadTitle = Late(0x500f);
		Words.BackToMenu = Late(0x5023);
		Words.DifficultyTitle = Late(0x5bb2);
		Words.Difficulties = {Late(0x5bc4), Late(0x5bc9), Late(0x5bd0), Late(0x5bd5)};
		Words.EpisodesTitle = Late(0x6ba7);
		Words.NotAvailableTitle = Late(0x6bba);
		Words.NotAvailable = {Late(0x6bd0), Late(0x6bf0), Late(0x6c12)};

		constexpr std::array<std::size_t, 9> Greetings{0x2021, 0x202f, 0x2040, 0x2051, 0x2061, 0x2070, 0x2080, 0x2090, 0x20a0};
		Words.Approaching = Of(Travels, 0xdfe);
		std::ranges::transform(Greetings, Words.Greetings.begin(), [&](std::size_t Offset) { return Of(Travels, Offset); });
		Words.PauseTitle = Of(Travels, 0x2140);
		Words.ContinueGame = Of(Travels, 0x214c);
		Words.SaveGame = Of(Travels, 0x215a);
		Words.LoadGame = Of(Travels, 0x2164);
		Words.SlowMotionOn = Of(Travels, 0x216e);
		Words.SlowMotionOff = Of(Travels, 0x217d);
		Words.Details = {Of(Travels, 0x21a7), Of(Travels, 0x218d), Of(Travels, 0x219b)};
		Words.QuitGame = Of(Travels, 0x21b2);
		Words.Music = Of(Travels, 0x21bc);
		Words.SoundEffects = Of(Travels, 0x21db);
		Words.PlaySaveTitle = Of(Travels, 0x2743);
		Words.PlayLoadTitle = Of(Travels, 0x274d);
		Words.BackToGame = Of(Travels, 0x2757);

		const std::span<const uint8> Keys = Data.subspan(KeysOffset, FMenuWords::EpisodeCount);
		Words.EpisodeKeys.assign(Keys.begin(), Keys.end());
		for (std::size_t Index = 0; Index < Words.FirstNames.size(); ++Index)
		{
			Words.FirstNames[Index] = Of(Data, FirstNamesOffset + Index * FirstNameSize);
		}
		for (std::size_t Index = 0; Index < Words.Episodes.size(); ++Index)
		{
			Words.Episodes[Index] = Of(Data, EpisodesOffset + Index * EpisodeNameSize);
		}
		return Words;
	}
}
