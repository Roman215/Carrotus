#pragma once

#include "Menus.h"
#include "Shell/Script.h"

#include <functional>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** Something the player can choose: its name at the left, and at the right what is chosen. */
	struct FSettingLine
	{
		std::string Name;
		std::string Value;
		/** The next value, or with a number below zero the one before. */
		std::function<void(int32)> Turn;
		/** There is nothing to choose: only Enter does something. */
		bool bIsAction = false;
		/** Answers Enter in Turn's place where that is not the way to the next value. */
		std::function<void()> Press;
	};

	/** A page of such lines, and the way back below them. It is made for every picture. */
	TScript<> RunSettings(FMenus& Menus, std::string Headline, std::function<std::vector<FSettingLine>()> Make);

	/** Changes the player's settings by Change(Settings), and lets all follow them at once. */
	template <typename TChange>
	void ChangeSettings(FMenus& Menus, TChange Change)
	{
		FPlayerSettings Settings = Menus.Host.Settings();
		Change(Settings);
		Menus.Sound.SetOptions(Settings.SecondGame);
		Menus.Host.ChangeSettings(Settings);
	}

	const std::string& OnOrOff(const FMenus& Menus, bool bOn);

	TScript<> RunControls(FMenus& Menus);
	TScript<> RunVideo(FMenus& Menus);
	TScript<> RunSound(FMenus& Menus);
	TScript<> RunLanguages(FMenus& Menus);
	TScript<> RunEnhancements(FMenus& Menus);
	TScript<> RunMods(FMenus& Menus);
	TScript<> RunOtherGames(FMenus& Menus);
	/** Whether a newer version of the port is out. */
	TScript<> RunUpdates(FMenus& Menus);
}
