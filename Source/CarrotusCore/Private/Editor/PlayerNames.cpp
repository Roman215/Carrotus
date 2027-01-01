#include "Editor/PlayerNames.h"

#include "Mods/Characters.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		bool Has(const IShellHost& Host, EVisitor Rabbit)
		{
			return Rabbit == EVisitor::FirstJazz ? Host.Installed(EEdition::Jazz1) || Host.Installed(EEdition::HolidayHare95)
												 : Host.Installed(EEdition::Jazz2) || Host.Installed(EEdition::ChristmasChronicles);
		}

		EVisitor RabbitOf(Mods::EPlaysLike Base)
		{
			switch (Base)
			{
			case Mods::EPlaysLike::Spaz:
				return EVisitor::Spaz;
			case Mods::EPlaysLike::Lori:
				return EVisitor::Lori;
			case Mods::EPlaysLike::FirstJazz:
				return EVisitor::FirstJazz;
			default:
				return EVisitor::SecondJazz;
			}
		}
	}

	std::vector<FVisitor> AllPlayers(const IShellHost& Host)
	{
		std::vector<FVisitor> All;
		std::ranges::copy_if(std::array{EVisitor::FirstJazz, EVisitor::SecondJazz, EVisitor::Spaz, EVisitor::Lori}, std::back_inserter(All), [&Host](EVisitor Rabbit) { return Has(Host, Rabbit); });
		const Mods::FCast Own = Mods::FCast::Find(Host.PlayersFolder(), Host.Settings().ModOptions);
		for (int32 Number = 1; Number <= Own.Count(); ++Number)
		{
			if (const EVisitor Rabbit = RabbitOf(Own.Get(Number)->Base); Has(Host, Rabbit))
			{
				All.emplace_back(Rabbit, Own.Get(Number)->Key);
			}
		}
		return All;
	}

	std::string NameOfPlayer(const IShellHost& Host, const FVisitor& Who)
	{
		constexpr std::array<std::string_view, 4> Names{"Jazz", "Jazz of Jazz 2", "Spaz", "Lori"};
		if (Who.Own.empty())
		{
			return std::string(Names[static_cast<std::size_t>(Who.Rabbit)]);
		}
		const Mods::FCast Own = Mods::FCast::Find(Host.PlayersFolder(), Host.Settings().ModOptions);
		const Mods::FCharacter* const Is = Own.Get(Own.NumberOf(Who.Own));
		return Is != nullptr ? Is->Name : Who.Own;
	}
}
