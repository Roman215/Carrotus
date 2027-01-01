#include "Jazz1/Mods/GameArt.h"

#include "Jazz1/Menus/MenuDrawing.h"
#include "Library/GameFolder.h"
#include "Mods/ModFiles.h"

#include <array>
#include <format>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		using Mods::FNamedWord;

		template <std::size_t Count>
		void AddAll(std::vector<FNamedWord>& Named, std::string_view Name, std::array<std::string, Count>& Words)
		{
			for (std::size_t Index = 0; Index < Count; ++Index)
			{
				Named.push_back({std::format("{}.{}", Name, Index + 1), &Words[Index]});
			}
		}

		/** Letters of the fonts that no key writes stand from here on. */
		constexpr uint8 Unwritten = 0x80;

		/** The numbers of a scene's letters as text, and back. Its fonts have an order of their own. */
		std::string TextOf(std::span<const uint8> Letters)
		{
			std::string Text;
			for (const uint8 Letter : Letters)
			{
				char Found = static_cast<char>(Unwritten + Letter % Unwritten);
				for (char Written = '~'; Written >= ' '; --Written)
				{
					Found = LetterOf(Written, ELetters::Mixed) == Letter ? Written : Found;
				}
				// The two that stand for numbers of pages.
				Text += Letter == SceneOrder::FWrite::PageCount ? '\x02' : Letter == SceneOrder::FWrite::PageNumber ? '\x01' : Found;
			}
			return Text;
		}

		std::vector<uint8> LettersOf(std::string_view Text)
		{
			std::vector<uint8> Letters;
			for (const char Written : Text)
			{
				const auto Code = static_cast<uint8>(Written);
				Letters.push_back(Written == '\x02' ? SceneOrder::FWrite::PageCount : Written == '\x01' ? SceneOrder::FWrite::PageNumber
					: Code >= Unwritten ? static_cast<uint8>(Code - Unwritten) : LetterOf(Written, ELetters::Mixed));
			}
			return Letters;
		}
	}

	std::vector<FNamedWord> WordsOf(FMenuWords& Words)
	{
		std::vector<FNamedWord> Named{{"error.title", &Words.ErrorTitle}, {"error.write-protected", &Words.WriteProtected}, {"error.scores-not-written", &Words.ScoresNotWritten},
			{"scores.title", &Words.ScoresTitle}, {"scores.name", &Words.ScoresName}, {"scores.episode", &Words.ScoresEpisode}, {"scores.score", &Words.ScoresScore},
			{"scores.cheated", &Words.Cheated}, {"scores.point", &Words.Point}, {"scores.millions", &Words.Millions}, {"load.title", &Words.LoadTitle},
			{"load.back", &Words.BackToMenu}, {"difficulty.title", &Words.DifficultyTitle}, {"episodes.title", &Words.EpisodesTitle},
			{"not-available.title", &Words.NotAvailableTitle}, {"loading.loading", &Words.Loading}, {"loading.boss-planet", &Words.BossPlanet},
			{"loading.boss-level", &Words.BossLevel}, {"loading.level", &Words.Level}, {"loading.level-one", &Words.LevelOne}, {"loading.level-two", &Words.LevelTwo},
			{"loading.level-three", &Words.LevelThree}, {"loading.secret-level", &Words.SecretLevel}, {"loading.bonus-level", &Words.BonusLevel},
			{"loading.skipping", &Words.SkippingLevel}, {"loading.collect-gems", &Words.CollectAllGems}, {"planet.approaching", &Words.Approaching},
			{"play.save", &Words.PlaySaveTitle}, {"play.load", &Words.PlayLoadTitle}, {"play.back", &Words.BackToGame}, {"pause.title", &Words.PauseTitle},
			{"pause.continue", &Words.ContinueGame}, {"pause.save", &Words.SaveGame}, {"pause.load", &Words.LoadGame}, {"pause.music", &Words.Music},
			{"pause.sounds", &Words.SoundEffects}, {"pause.slow-motion-on", &Words.SlowMotionOn}, {"pause.slow-motion-off", &Words.SlowMotionOff},
			{"pause.quit", &Words.QuitGame}, {"sums.title", &Words.SumsTitle}, {"sums.stages", &Words.StagesFinished}, {"sums.gems", &Words.TotalGems},
			{"sums.time", &Words.AverageTime}, {"sums.press-any-key", &Words.PressAnyKey}};
		AddAll(Named, "scores.first-names", Words.FirstNames);
		AddAll(Named, "difficulty", Words.Difficulties);
		AddAll(Named, "episodes", Words.Episodes);
		AddAll(Named, "not-available", Words.NotAvailable);
		AddAll(Named, "loading.numbers", Words.Numbers);
		AddAll(Named, "pause.detail", Words.Details);
		AddAll(Named, "greetings", Words.Greetings);
		std::erase_if(Named, [](const FNamedWord& Word) { return Word.Text->empty(); });
		return Named;
	}

	std::vector<FNamedWord> WordsOf(FProgramTables& Tables)
	{
		FPlayWords& Play = Tables.Words;
		FBonusWords& Bonus = Tables.BonusWords;
		return {{"get-ready", &Play.GetReady}, {"time-up", &Play.TimeUp}, {"big-gun", &Play.BigGun}, {"haha", &Play.Haha}, {"awesome", &Play.Awesome},
			{"abracadabra", &Play.Abracadabra}, {"demo", &Play.Demo}, {"pause", &Play.Pause}, {"time", &Play.Time}, {"enemies", &Play.Enemies}, {"items", &Play.Items},
			{"perfect", &Play.Perfect}, {"score", &Play.Score}, {"bonus.get", &Bonus.Get}, {"bonus.gems", &Bonus.Gems}, {"bonus.time-up", &Bonus.TimeUp},
			{"bonus.pause", &Bonus.Pause}, {"bonus.leave", &Bonus.Leave}, {"bonus.demo", &Bonus.Demo}};
	}

	void PutWordsOver(const FGameFolder& Folder, FMenuWords& Words)
	{
		if (Folder.Mods() != nullptr)
		{
			Mods::PutOver(*Folder.Mods(), "menus", WordsOf(Words));
		}
	}

	void PutWordsOver(const FGameFolder& Folder, FProgramTables& Tables)
	{
		if (Folder.Mods() != nullptr)
		{
			Mods::PutOver(*Folder.Mods(), "play", WordsOf(Tables));
		}
	}

	FSceneWords::FSceneWords(const FScene& Scene)
	{
		for (std::size_t Page = 0; Page < Scene.Pages.size(); ++Page)
		{
			const std::vector<FSceneOrder>& Orders = Scene.Pages[Page].Orders;
			for (std::size_t Order = 0; Order < Orders.size(); ++Order)
			{
				if (const auto* const Write = std::get_if<SceneOrder::FWrite>(&Orders[Order]))
				{
					Lines.push_back({Page, Order, TextOf(Write->Letters)});
				}
			}
		}
	}

	std::vector<FNamedWord> FSceneWords::Named()
	{
		std::vector<FNamedWord> Named;
		std::size_t Number = 0;
		for (std::size_t Index = 0; Index < Lines.size(); ++Index)
		{
			FLine& Line = Lines[Index];
			Number = Index > 0 && Lines[Index - 1].Page == Line.Page ? Number + 1 : 1;
			Named.push_back({std::format("page.{:02}.{:02}", Line.Page + 1, Number), &Line.Text});
		}
		return Named;
	}

	void FSceneWords::PutInto(FScene& Scene) const
	{
		for (const FLine& Line : Lines)
		{
			std::get<SceneOrder::FWrite>(Scene.Pages[Line.Page].Orders[Line.Order]).Letters = LettersOf(Line.Text);
		}
	}
}
