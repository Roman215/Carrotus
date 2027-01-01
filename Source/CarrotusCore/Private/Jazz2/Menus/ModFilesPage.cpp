#include "SettingPages.h"

#include "Shell/ModDesk.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** A mod's name with nothing in it that means something else in these letters. */
		std::string NameShown(std::string Name)
		{
			constexpr std::string_view Signs = "#@|";
			std::ranges::replace_if(Name, [Signs](char Letter) { return Letter < ' ' || Letter > '~' || Signs.find(Letter) != std::string_view::npos; }, ' ');
			return Name;
		}
	}

	TScript<> RunMods(FMenus& Menus)
	{
		FModDesk Desk(Menus.Host, Menus.Files.Edition, Menus.Own.All());
		co_await RunSettings(Menus, "#Mods",
			[&Menus, &Desk]
			{
				Desk.Step();
				std::vector<FSettingLine> Lines;
				for (const FModDesk::FLine& Line : Desk.Lines())
				{
					FSettingLine& Shown = Lines.emplace_back();
					Shown.Name = "#" + NameShown(Line.Name);
					Shown.Value = Line.bIsOn ? OnOrOff(Menus, *Line.bIsOn) : NameShown(Line.Value());
					Shown.Turn = Line.Turn ? Line.Turn : [Take = Line.Take](int32) { Take(); };
					Shown.Press = Line.Turn ? Line.Take : std::function<void()>();
					Shown.bIsAction = !Line.bIsOn && !Line.Turn;
				}
				return Lines;
			});
		Desk.Leave();
	}
}
