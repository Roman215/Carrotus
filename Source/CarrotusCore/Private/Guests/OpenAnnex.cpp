#include "Guests/OpenAnnex.h"

#include "Annex.h"
#include "GuestSets.h"
#include "Jazz2/Play/Objects.h"
#include "SecondGameFiles.h"

#include <algorithm>
#include <array>
#include <vector>

namespace Carrotus
{
	namespace
	{
		namespace Set = Jazz2::AnimationSet;

		/** The players in all their parts: the things have to know what they look like, but show them nowhere. */
		constexpr std::array SetsOfPlayers{Set::Jazz, Set::Spaz, Set::SpazTwo, Set::Lori, Set::LoriTwo, 0x5c, 0x39, 0x3f};
		/** Flies beside whoever has opened a cage. */
		constexpr int32 BirdCompanion = 0x0c;

		std::vector<int32> SetsFor(std::span<const uint32> Words)
		{
			const std::span<const int32> Usual = Jazz2::UsualSets();
			std::vector<int32> Sets(Usual.begin(), Usual.end());
			const auto Add = [&Sets](int32 Number)
			{
				if (Number > 0 && std::ranges::find(Sets, Number) == Sets.end())
				{
					Sets.push_back(Number);
				}
			};
			Add(BirdCompanion);
			for (const uint32 Word : Words)
			{
				Add(Word != 0 ? Jazz2::SetOfWord(Word) : Jazz2::NoSet);
			}
			return Sets;
		}

		std::shared_ptr<const Jazz2::FAnimationSet> WithoutPictures(const Jazz2::FAnimationSet& From)
		{
			return std::make_shared<const Jazz2::FAnimationSet>(Jazz2::FAnimationSet{From.Animations, std::vector<Jazz2::FSprite>(From.Sprites.size()), {}, {}, From.FirstSample, {}});
		}
	}

	TResult<std::unique_ptr<Jazz1::IAnnex>> OpenAnnex(Guests::FGuestGames& Games, const Jazz1::FLevel& Level)
	{
		const Guests::TRead<Guests::FSecondGameFiles> Second = Games.SecondGame();
		if (!Second)
		{
			return Second.Error();
		}
		Guests::FGuestFiles Files;
		Jazz2::FAnimationBank Drawn;
		auto Samples = std::make_shared<std::vector<Jazz2::FSample>>();
		for (const int32 Number : SetsFor(Level.Lent != nullptr ? std::span<const uint32>(*Level.Lent) : std::span<const uint32>()))
		{
			const Guests::TRead<Jazz2::FAnimationSet> Read = Second.Value()->SetWith(nullptr, Number);
			if (!Read)
			{
				return Read.Error();
			}
			Drawn.Add(Number, std::ranges::find(SetsOfPlayers, Number) != SetsOfPlayers.end() ? WithoutPictures(*Read.Value()) : Read.Value());
			Guests::TakeSet(Number, Read.Value(), Files.Bank, *Samples);
		}
		if (Games.HasFirstGame())
		{
			const Guests::TRead<Jazz2::FFirstJazz> Jazz = Games.FirstJazz();
			if (!Jazz)
			{
				return Jazz.Error();
			}
			Guests::TakeSet(Jazz2::Character::FirstJazz, Jazz2::PicturesOf(Jazz.Value()), Files.Bank, *Samples);
			Files.FirstJazz = Jazz.Value();
		}
		Files.Tables = Second.Value()->Tables;
		Files.Samples = std::move(Samples);
		Files.Colours = Second.Value()->Colours;
		return std::unique_ptr<Jazz1::IAnnex>(std::make_unique<Guests::FAnnex>(std::move(Files), std::move(Drawn)));
	}
}
