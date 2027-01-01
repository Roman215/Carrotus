#include "Guests/OpenGuest.h"

#include "GuestSets.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Mods/Look.h"
#include "Portrait.h"
#include "RabbitGuest.h"
#include "SecondGameFiles.h"

#include <algorithm>
#include <span>

namespace Carrotus
{
	namespace
	{
		namespace Set = Jazz2::AnimationSet;

		/** What both of them need: shots and splashes, bubbles, sparks of the board, and the sounds of moving about. */
		constexpr int32 SharedSets[] = {Set::Ammo, Set::Bubbles, Set::Pickups, 0x42};
		/** Themselves, the last two in two parts, their voice, and what they say at the end of a level. */
		constexpr int32 JazzSets[] = {Set::Jazz, 0x39, 0x22};
		constexpr int32 SpazSets[] = {Set::Spaz, Set::SpazTwo, 0x5c, 0x24};
		constexpr int32 LoriSets[] = {Set::Lori, Set::LoriTwo, 0x3f, 0x23};

		std::span<const int32> SetsOf(Jazz1::EHero Hero)
		{
			switch (Hero)
			{
			case Jazz1::EHero::Spaz:
				return SpazSets;
			case Jazz1::EHero::Lori:
				return LoriSets;
			case Jazz1::EHero::SecondJazz:
				return JazzSets;
			default:
				return {};
			}
		}
	}

	TResult<std::unique_ptr<Jazz1::IGuest>> OpenGuest(Guests::FGuestGames& Games, Jazz1::EHero Hero, const Mods::FCharacter* Own)
	{
		const Guests::TRead<Guests::FSecondGameFiles> Second = Games.SecondGame();
		if (!Second)
		{
			return Second.Error();
		}
		std::shared_ptr<const Jazz2::FLook> Look;
		const int32 Character = Guests::CharacterOf(Hero);
		if (Own != nullptr && Character != Jazz2::Character::FirstJazz)
		{
			const Guests::TRead<Jazz2::FLook> Theirs = Games.LookOf(*Own);
			if (!Theirs)
			{
				return Theirs.Error();
			}
			Look = Theirs.Value();
		}
		Guests::FGuestFiles Files;
		auto Samples = std::make_shared<std::vector<Jazz2::FSample>>();
		for (const std::span<const int32> Sets : {std::span<const int32>(SharedSets), SetsOf(Hero)})
		{
			for (const int32 Number : Sets)
			{
				const Guests::TRead<Jazz2::FAnimationSet> Set = Second.Value()->SetWith(Look.get(), Number);
				if (!Set)
				{
					return Set.Error();
				}
				Guests::TakeSet(Number, Set.Value(), Files.Bank, *Samples);
			}
		}
		if (Character == Jazz2::Character::FirstJazz)
		{
			const Guests::TRead<Jazz2::FFirstJazz> Jazz = Games.FirstJazz(Own);
			if (!Jazz)
			{
				return Jazz.Error();
			}
			Guests::TakeSet(Character, Jazz2::PicturesOf(Jazz.Value()), Files.Bank, *Samples);
			Files.FirstJazz = Jazz.Value();
		}
		else
		{
			const Guests::TRead<Jazz2::FAnimationSet> Faces = Second.Value()->SetWith(Look.get(), Set::Explosions);
			if (!Faces)
			{
				return Faces.Error();
			}
			Files.Portrait = Guests::PortraitOf(*Faces.Value(), Character, Guests::FGuestPictures::White);
			Files.bHasOwnFace = Look != nullptr && Look->Find(Set::Explosions) != nullptr;
		}
		Files.Tables = Second.Value()->Tables;
		Files.Samples = std::move(Samples);
		Files.Colours = Second.Value()->ColoursWith(Look.get());
		return std::unique_ptr<Jazz1::IGuest>(std::make_unique<Guests::FRabbitGuest>(std::move(Files), Character));
	}
}
