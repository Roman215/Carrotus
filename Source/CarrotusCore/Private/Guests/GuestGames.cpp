#include "Guests/GuestGames.h"

#include "Guests/OpenFirstJazz.h"
#include "Jazz2/Mods/Card.h"
#include "Jazz2/Mods/Look.h"
#include "Mods/Characters.h"
#include "SecondGameFiles.h"

namespace Carrotus::Guests
{
	namespace
	{
		/** What has been read, from now on kept in Place. */
		template <typename T>
		TRead<T> Keep(TResult<T> Read, std::shared_ptr<const T>& Place)
		{
			if (!Read)
			{
				return Read.Error();
			}
			Place = std::make_shared<const T>(std::move(Read.Value()));
			return Place;
		}
	}

	Jazz1::EHero HeroOf(const Mods::FCharacter& Who)
	{
		switch (Who.Base)
		{
		case Mods::EPlaysLike::Spaz:
			return Jazz1::EHero::Spaz;
		case Mods::EPlaysLike::Lori:
			return Jazz1::EHero::Lori;
		case Mods::EPlaysLike::FirstJazz:
			return Jazz1::EHero::Jazz;
		default:
			return Jazz1::EHero::SecondJazz;
		}
	}

	FGuestGames::FGuestGames(FInstalledEdition InSecondGame, std::optional<FInstalledEdition> InFirstGame) : SecondEdition(std::move(InSecondGame)), FirstEdition(std::move(InFirstGame))
	{
	}

	TRead<FSecondGameFiles> FGuestGames::SecondGame()
	{
		return Files != nullptr ? TRead<FSecondGameFiles>(Files) : Keep(ReadSecondGame(SecondEdition), Files);
	}

	TRead<Jazz2::FFirstJazz> FGuestGames::FirstJazz(const Mods::FCharacter* Who)
	{
		const bool bOwn = Who != nullptr && Who->Files != nullptr;
		std::shared_ptr<const Jazz2::FFirstJazz>& Jazz = Jazzes[bOwn ? Who->Key : std::string()];
		if (Jazz != nullptr)
		{
			return Jazz;
		}
		if (!FirstEdition)
		{
			return FError{"The first game's own hero cannot come from the second without a copy of the first."};
		}
		const TRead<FSecondGameFiles> Second = SecondGame();
		return Second ? Keep(OpenFirstJazz(*FirstEdition, Second.Value()->Library, 0, Who), Jazz) : Second.Error();
	}

	TRead<Jazz2::FSetsColours> FGuestGames::ColoursOfSets()
	{
		return SetsColours != nullptr ? TRead<Jazz2::FSetsColours>(SetsColours) : Keep(Jazz2::FSetsColours::Read(SecondEdition.Files()), SetsColours);
	}

	TRead<Jazz2::FLook> FGuestGames::LookOf(const Mods::FCharacter& Who)
	{
		std::shared_ptr<const Jazz2::FLook>& Look = Looks[Who.Key];
		if (Look != nullptr)
		{
			return Look;
		}
		const TRead<FSecondGameFiles> Second = SecondGame();
		const TRead<Jazz2::FSetsColours> Colours = ColoursOfSets();
		if (!Second || !Colours)
		{
			return !Second ? Second.Error() : Colours.Error();
		}
		return Keep(ReadLook(*Colours.Value(), Second.Value()->Library, Who), Look);
	}

	TRead<Jazz2::FCard> FGuestGames::CardOf(const Mods::FCharacter& Who)
	{
		const TRead<FSecondGameFiles> Second = SecondGame();
		const TRead<Jazz2::FSetsColours> Colours = ColoursOfSets();
		if (!Second || !Colours)
		{
			return !Second ? Second.Error() : Colours.Error();
		}
		std::shared_ptr<const Jazz2::FCard> Card;
		return Keep(ReadCard(*Colours.Value(), Second.Value()->Library, Who), Card);
	}
}
