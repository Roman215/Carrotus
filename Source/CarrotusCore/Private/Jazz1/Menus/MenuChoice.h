#pragma once

#include "Jazz1/Menus/Menus.h"

namespace Carrotus::Jazz1
{
	/**
	 * Lets the player go up and down among lines 0 to Last. Highlight(Menus) draws the choice, once a picture. Left alone for
	 * MostPictures it gives up; 0 for never.
	 */
	template <typename FHighlight>
	TScript<EMenuAnswer> RunChoice(FMenus& Menus, int32& Choice, int32 Last, int32 MostPictures, FHighlight Highlight)
	{
		FMenuKeys& Keys = Menus.Keys;
		std::optional<EMenuAnswer> Answer;
		int32 Pictures = 0;
		do
		{
			co_await Menus.Screen.MoveBackground(Menus.Screen.Shown);
			co_await Highlight(Menus);
			++Pictures;
			if (Keys.IsWaiting(MenuKey::Down | MenuKey::Up))
			{
				const bool bDown = Keys.Take(MenuKey::Down);
				Choice += bDown ? 1 : -1;
				Choice = Choice > Last ? 0 : Choice < 0 ? Last : Choice;
				if (!bDown)
				{
					Keys.Take(MenuKey::Up);
				}
				Menus.Host.StartSound(EMenuSound::Move);
				Pictures = 0;
			}
			else if (Keys.Take(MenuKey::Left))
			{
				Answer = EMenuAnswer::Left;
			}
			else if (Keys.Take(MenuKey::Right))
			{
				Answer = EMenuAnswer::Right;
			}
			else if (Keys.Take(MenuKey::Home))
			{
				Choice = 0;
				Pictures = 0;
			}
			else if (Keys.Take(MenuKey::End))
			{
				Choice = Last;
				Pictures = 0;
			}
			else if (Keys.Take(MenuKey::Escape))
			{
				Answer = EMenuAnswer::Cancelled;
			}
			else if (Keys.Take(MenuKey::Space | MenuKey::Enter))
			{
				Answer = EMenuAnswer::Chosen;
			}
			if (MostPictures > 0 && Pictures > MostPictures)
			{
				Choice = 0;
				Answer = EMenuAnswer::LeftAlone;
			}
		} while (!Answer);
		const bool bDecided = *Answer == EMenuAnswer::Chosen || *Answer == EMenuAnswer::Cancelled;
		Menus.Host.StartSound(bDecided ? EMenuSound::Choose : EMenuSound::Move);
		co_return *Answer;
	}
}
