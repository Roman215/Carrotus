#include "Jazz2/Mods/Look.h"

#include "Jazz2/Mods/GameSounds.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Jazz2/Play/PlayerState.h"
#include "Mods/Characters.h"
#include "Mods/ModFiles.h"
#include "Repainting.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <span>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::array JazzSets{AnimationSet::Jazz, 0x39, 0x22};
		constexpr std::array SpazSets{AnimationSet::Spaz, AnimationSet::SpazTwo, 0x5c, 0x24};
		constexpr std::array LoriSets{AnimationSet::Lori, AnimationSet::LoriTwo, 0x3f, 0x23};
	}

	std::span<const int32> SetsOf(int32 Character)
	{
		switch (Character)
		{
		case Character::Spaz:
			return SpazSets;
		case Character::Lori:
			return LoriSets;
		default:
			return JazzSets;
		}
	}

	std::shared_ptr<const FAnimationSet> FLook::Find(int32 Number) const
	{
		const auto Found = std::ranges::find(Sets, Number, &FSet::Number);
		return Found != Sets.end() ? Found->Shown : nullptr;
	}

	std::optional<int32> FLook::SampleFor(int32 Sample) const
	{
		auto Own = static_cast<std::size_t>(FirstSample);
		for (const FSet& Set : Sets)
		{
			const std::size_t InSet = static_cast<std::size_t>(Sample) - Set.Shown->FirstSample;
			if (InSet < Set.Shown->Samples.size())
			{
				return static_cast<int32>(Own + InSet);
			}
			Own += Set.Shown->Samples.size();
		}
		return std::nullopt;
	}

	std::vector<FSample> FLook::Samples() const
	{
		std::vector<FSample> All;
		for (const FSet& Set : Sets)
		{
			std::ranges::copy(Set.Shown->Samples, std::back_inserter(All));
		}
		return All;
	}

	std::optional<FMenuPictures> MenuPicturesOf(int32 Character)
	{
		switch (Character)
		{
		case Character::Jazz:
			return FMenuPictures{0xb, 8, 2, false, false};
		case Character::Spaz:
			return FMenuPictures{0xd, 0xa, 4, true, true};
		case Character::Lori:
			return FMenuPictures{0xc, 9, 3, true, false};
		default:
			return std::nullopt;
		}
	}

	int32 FaceOf(int32 Character)
	{
		switch (Character)
		{
		case Character::Jazz:
			return 3;
		case Character::Lori:
			return 4;
		case Character::Spaz:
			return 5;
		case Character::Frog:
			return 2;
		case AnimationSet::Chuck:
			return 1;
		default:
			return 0;
		}
	}

	int32 RabbitOf(const Mods::FCharacter& Who)
	{
		switch (Who.Base)
		{
		case Mods::EPlaysLike::Spaz:
			return Character::Spaz;
		case Mods::EPlaysLike::Lori:
			return Character::Lori;
		case Mods::EPlaysLike::FirstJazz:
			return Character::FirstJazz;
		default:
			return Character::Jazz;
		}
	}

	TResult<FLook> ReadLook(const FSetsColours& Colours, const FAnimationLibrary& Library, const Mods::FCharacter& Who)
	{
		constexpr std::size_t FirstFree = 0x61;
		FLook Look;
		Look.Character = RabbitOf(Who);
		if (Who.Files == nullptr)
		{
			return Look;
		}
		const Mods::FModFiles& Files = *Who.Files;
		FRepainting Figure(Files);
		std::vector<int32> Numbers(SetsOf(Look.Character).begin(), SetsOf(Look.Character).end());
		Numbers.push_back(AnimationSet::Explosions);
		for (const int32 Number : Numbers)
		{
			const bool bFace = Number == AnimationSet::Explosions;
			const bool bSpeaks = !bFace && Files.HasUnder(std::string(Mods::Folder::Sounds) + "/" + NameOfSet(Number));
			if (!bSpeaks && !Files.HasUnder("pictures/sprites/" + NameOfSet(Number)))
			{
				continue;
			}
			const TResult<std::shared_ptr<FAnimationSet>> Set = CopySet(Library, Number);
			if (!Set)
			{
				return Set.Error();
			}
			if (bSpeaks)
			{
				PutSoundsOver(Files, Number, *Set.Value());
			}
			const std::array Face{FaceOf(Look.Character)};
			Figure.Add(*Set.Value(), Number, Colours.Of(Number), bFace ? std::span<const int32>(Face) : std::span<const int32>());
			Look.Sets.push_back({Number, Set.Value()});
		}
		Look.Colours = Figure.Paint(FirstFree);
		return Look;
	}

	FLook LookOf(std::shared_ptr<const FFirstJazz> Jazz)
	{
		return {.Character = Character::FirstJazz, .Sets = {{Character::FirstJazz, PicturesOf(Jazz)}}, .Colours = Jazz->Own, .FirstJazz = Jazz};
	}
}
