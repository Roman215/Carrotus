#include "Guests/DifficultyPictures.h"

#include "Jazz2/Mods/Card.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/PlayWorld.h"
#include "SecondGameFiles.h"

#include <algorithm>
#include <limits>
#include <numeric>

namespace Carrotus
{
	namespace
	{
		constexpr int32 PageWidth = Jazz1::FMenuPictures::PageWidth;
		constexpr int32 QuarterWidth = PageWidth / 2;
		constexpr int32 QuarterHeight = Jazz1::FMenuPictures::PageHeight / 2;

		/** The numbers the second game paints its rabbits in, and where they lie on the page: there the first one has nothing but its Jazz. */
		constexpr uint8 FirstNumber = 16;
		constexpr std::size_t NumberCount = 128;
		constexpr std::size_t FirstOnPage = 80;

		/** Somebody at each difficulty, in the second game's pixels and shades. */
		struct FPoses
		{
			std::vector<Jazz2::FPlainPicture> Pictures;
			FColourSet Colours{};
			/** Of its colours those that the page gets, in their order there. */
			std::vector<uint8> Numbers;
		};

		/** What is there of the pixels that become one. */
		struct FBlend
		{
			std::array<int32, 3> Sum{};
			int32 Count = 0;
		};

		TResult<FPoses> PosesOfRabbit(const Guests::FGuestGames& Games, const Jazz2::FAnimationLibrary& Library, int32 Character)
		{
			const Guests::TRead<Jazz2::FAnimationSet> Set = Library.ReadSet(Jazz2::AnimationSet::MenuPictures);
			if (!Set)
			{
				return Set.Error();
			}
			const TResult<FColourSet> Colours = Guests::ReadMenuColours(Games.SecondInstalled().Files());
			if (!Colours)
			{
				return Colours.Error();
			}
			FPoses Poses{{}, Colours.Value(), std::vector<uint8>(NumberCount)};
			std::iota(Poses.Numbers.begin(), Poses.Numbers.end(), FirstNumber);
			const Jazz2::FMenuPictures Its = Jazz2::MenuPicturesOf(Character).value_or(Jazz2::FMenuPictures{});
			for (std::size_t Number = 0; Number < Jazz2::FCard::DifficultyCount; ++Number)
			{
				Poses.Pictures.push_back(PlainPictureOf(*Set.Value(), Its.Difficulties, Number));
			}
			return Poses;
		}

		TResult<FPoses> PosesOf(Guests::FGuestGames& Games, const Mods::FCharacter& Who)
		{
			const Guests::TRead<Jazz2::FCard> Card = Games.CardOf(Who);
			if (!Card)
			{
				return Card.Error();
			}
			FPoses Poses{Card.Value()->Difficulties.Pictures, Card.Value()->ColoursOf(Card.Value()->Difficulties), std::vector<uint8>(FColourSet{}.size() - 1)};
			std::array<int32, std::tuple_size_v<FColourSet>> Seen{};
			for (const Jazz2::FPlainPicture& Picture : Poses.Pictures)
			{
				std::ranges::for_each(Picture.Pixels, [&Seen](uint8 Number) { ++Seen[Number]; });
			}
			std::iota(Poses.Numbers.begin(), Poses.Numbers.end(), uint8{1});
			std::ranges::stable_sort(Poses.Numbers, std::ranges::greater{}, [&Seen](uint8 Number) { return Seen[Number]; });
			Poses.Numbers.resize(NumberCount);
			return Poses;
		}

		/** The number on the page that is most like the mean of them, as the eye weighs colours. */
		uint8 NumberFor(const FBlend& Blend, const FPoses& Poses)
		{
			constexpr std::array<int32, 3> Weights{3, 6, 1};
			std::size_t Best = 0;
			int32 Least = std::numeric_limits<int32>::max();
			for (std::size_t Place = 0; Place < Poses.Numbers.size(); ++Place)
			{
				int32 Unlike = 0;
				for (std::size_t Part = 0; Part < Weights.size(); ++Part)
				{
					const int32 Off = Poses.Colours[Poses.Numbers[Place]][Part] - Blend.Sum[Part] / Blend.Count;
					Unlike += Weights[Part] * Off * Off;
				}
				if (Unlike < Least)
				{
					Least = Unlike;
					Best = Place;
				}
			}
			return static_cast<uint8>(FirstOnPage + Best);
		}

		/** Puts it on a quarter of the page at half its size, since the second game's menus have twice the pixels: in the middle of the room beside the choices, its feet where the first game's Jazz has his. */
		void Put(const Jazz2::FPlainPicture& Picture, const FPoses& Poses, int32 Quarter, std::vector<uint8>& Page)
		{
			constexpr int32 Middle = 83;
			constexpr int32 BelowFeet = 97;
			constexpr int32 MostlyThere = 2;
			const int32 Width = (Picture.Width + 1) / 2;
			const int32 Height = (Picture.Height + 1) / 2;
			std::vector<FBlend> Blends(static_cast<std::size_t>(Width * Height));
			for (int32 Place = 0; Place < Picture.Width * Picture.Height; ++Place)
			{
				const uint8 Number = Picture.Pixels[static_cast<std::size_t>(Place)];
				if (Number == 0)
				{
					continue;
				}
				FBlend& Blend = Blends[static_cast<std::size_t>((Place / Picture.Width + Picture.Height % 2) / 2 * Width + Place % Picture.Width / 2)];
				for (std::size_t Part = 0; Part < Blend.Sum.size(); ++Part)
				{
					Blend.Sum[Part] += Poses.Colours[Number][Part];
				}
				++Blend.Count;
			}
			for (int32 Place = 0; Place < Width * Height; ++Place)
			{
				const int32 X = Middle - Width / 2 + Place % Width;
				const int32 Y = BelowFeet - Height + Place / Width;
				const FBlend& Blend = Blends[static_cast<std::size_t>(Place)];
				if (Blend.Count >= MostlyThere && X >= 0 && X < QuarterWidth && Y >= 0 && Y < QuarterHeight)
				{
					Page[static_cast<std::size_t>((Quarter / 2 * QuarterHeight + Y) * PageWidth + Quarter % 2 * QuarterWidth + X)] = NumberFor(Blend, Poses);
				}
			}
		}
	}

	TResult<Jazz1::FDifficultyPictures> ReadDifficultyPictures(Guests::FGuestGames& Games, Jazz1::EHero Hero, const Jazz1::FDifficultyPictures& Own, const Mods::FCharacter* Who)
	{
		constexpr int32 Quarters = 4;
		constexpr int32 WiderWindow = 6;
		const Guests::TRead<Guests::FSecondGameFiles> Second = Games.SecondGame();
		if (!Second)
		{
			return Second.Error();
		}
		const TResult<FPoses> Poses = Who != nullptr ? PosesOf(Games, *Who) : PosesOfRabbit(Games, Second.Value()->Library, Guests::CharacterOf(Hero));
		if (!Poses)
		{
			return Poses.Error();
		}
		if (Poses.Value().Pictures.empty() || Poses.Value().Pictures.front().Pixels.empty())
		{
			return MakeError("the second game's menus have no pictures of who plays");
		}
		Jazz1::FDifficultyPictures Pictures;
		Pictures.Colours = Own.Colours;
		const FColourSet Shades = Guests::InSixtyFourShades(Poses.Value().Colours);
		std::ranges::transform(Poses.Value().Numbers, Pictures.Colours.begin() + FirstOnPage, [&Shades](uint8 Number) { return Shades[Number]; });
		Pictures.Page.resize(Own.Page.size());
		Pictures.Wider = WiderWindow;
		for (int32 Quarter = 0; Quarter < Quarters; ++Quarter)
		{
			const std::size_t Number = std::min(static_cast<std::size_t>(Quarter), Poses.Value().Pictures.size() - 1);
			Put(Poses.Value().Pictures[Number], Poses.Value(), Quarter, Pictures.Page);
		}
		return Pictures;
	}
}
