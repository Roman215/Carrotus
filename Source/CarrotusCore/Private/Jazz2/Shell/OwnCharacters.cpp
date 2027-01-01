#include "OwnCharacters.h"

#include "Guests/OpenFirstJazz.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		Mods::FCast CastOf(const IShellHost& Host)
		{
			Mods::FCast Cast = Mods::FCast::Find(Host.PlayersFolder(), Host.Settings().ModOptions);
			if (!Host.Installed(EEdition::Jazz1))
			{
				Cast.LeaveOut(Mods::EPlaysLike::FirstJazz);
			}
			return Cast;
		}
	}

	FOwnCharacters::FOwnCharacters(const FGameFiles& InFiles, FGameSound& InSound, const IShellHost& Host)
		: Files(InFiles)
		, Sound(InSound)
		, Cast(CastOf(Host))
		, FirstGame(Host.Installed(EEdition::Jazz1))
		, Cards(static_cast<std::size_t>(Cast.Count()))
		, Looks(Cards.size())
		, Jazzes(Cards.size())
	{
	}

	const FSetsColours& FOwnCharacters::Colours()
	{
		if (!ColoursRead)
		{
			const TResult<FSetsColours> Read = FSetsColours::Read(Files.Folder);
			ColoursRead = Read ? Read.Value() : FSetsColours();
		}
		return *ColoursRead;
	}

	std::shared_ptr<const FFirstJazz> FOwnCharacters::FirstJazzOf(int32 Number)
	{
		std::shared_ptr<const FFirstJazz>& Jazz = Jazzes[static_cast<std::size_t>(Number) - 1];
		if (Jazz == nullptr && Who(Number).Files == nullptr)
		{
			Jazz = Files.FirstJazz;
		}
		if (Jazz == nullptr)
		{
			TResult<FFirstJazz> Read = OpenFirstJazz(*FirstGame, Files.Animations, FFirstJazz::FirstColour, &Who(Number));
			Jazz = Read ? std::make_shared<const FFirstJazz>(std::move(Read.Value())) : nullptr;
		}
		return Jazz;
	}

	const FCard& FOwnCharacters::CardOf(int32 Number)
	{
		std::optional<FCard>& Card = Cards[static_cast<std::size_t>(Number) - 1];
		if (!Card && Who(Number).Base == Mods::EPlaysLike::FirstJazz)
		{
			const std::shared_ptr<const FFirstJazz> Jazz = FirstJazzOf(Number);
			Card = Jazz != nullptr ? Jazz2::CardOf(Colours(), Jazz, Who(Number)) : FCard{.Character = Character::FirstJazz, .Name = Who(Number).Name};
		}
		if (!Card)
		{
			TResult<FCard> Read = ReadCard(Colours(), Files.Animations, *Cast.Get(Number));
			Card = Read ? std::move(Read.Value()) : FCard();
		}
		return *Card;
	}

	std::shared_ptr<const FLook> FOwnCharacters::LookOf(int32 Number)
	{
		if (Number == 0)
		{
			return nullptr;
		}
		std::shared_ptr<const FLook>& Look = Looks[static_cast<std::size_t>(Number) - 1];
		if (Look == nullptr)
		{
			const bool bLikeFirstJazz = Who(Number).Base == Mods::EPlaysLike::FirstJazz && Who(Number).Files != nullptr;
			const std::shared_ptr<const FFirstJazz> Jazz = bLikeFirstJazz ? FirstJazzOf(Number) : nullptr;
			TResult<FLook> Read = Jazz != nullptr ? Jazz2::LookOf(Jazz) : ReadLook(Colours(), Files.Animations, Who(Number));
			if (Read)
			{
				Read->FirstSample = Sound.AddSamples(Read->Samples());
				Look = std::make_shared<const FLook>(std::move(Read.Value()));
			}
		}
		return Look != nullptr && !Look->Sets.empty() ? Look : nullptr;
	}
}
