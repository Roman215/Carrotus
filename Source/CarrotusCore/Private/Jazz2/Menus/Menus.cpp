#include "Menus.h"

#include "Guests/OtherEpisodes.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		FRandomNumbers Dealt(const FProgramTables& Tables, uint32 Seed)
		{
			FRandomNumbers Luck;
			Luck.Deal(Tables.Luck, Seed);
			return Luck;
		}
	}

	FMenus::FMenus(FMenuArt Art, FGameFiles& InFiles, FKeptFiles& InKept, FGameSound& InSound, FOwnCharacters& InOwn, IShellHost& InHost)
		: Stage(std::move(Art), Dealt(InFiles.Tables, InHost.Seed())), Files(InFiles), Kept(InKept), Sound(InSound), Own(InOwn), Host(InHost)
	{
	}

	EMenuKey FMenus::TakeKey(bool bSideways)
	{
		const EMenuKey Key = Keys.Take();
		const bool bIsSideways = Key == EMenuKey::Left || Key == EMenuKey::Right;
		const bool bDoesSomething = Key == EMenuKey::Up || Key == EMenuKey::Down || Key == EMenuKey::Enter || Key == EMenuKey::Escape;
		if (bDoesSomething || (bIsSideways && bSideways))
		{
			StartKeySound();
		}
		return Key;
	}

	const std::vector<FOtherEpisode>& FMenus::OtherEpisodes()
	{
		if (!Others)
		{
			Others = ReadOtherEpisodes(Host);
		}
		return *Others;
	}

	void FMenus::StartKeySound()
	{
		const std::array<int32, 8>& Sounds = Files.Tables.MenuSounds;
		StartSound(Sounds[Stage.Luck.Next() % Sounds.size()]);
	}
}
