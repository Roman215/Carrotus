#include "OptionsPages.h"

#include "OptionWindow.h"
#include "Shell/ModDesk.h"

#include "Jazz1/Menus/MenuDrawing.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		/** As much of a mod's name as there is room for, in the letters the font has. */
		std::string NameShown(const FFont& Font, const std::string& Name)
		{
			constexpr int32 Room = 190;
			constexpr std::string_view Cut = "...";
			std::string Shown;
			for (const char Letter : Name)
			{
				const std::string Longer = Shown + (Letter >= ' ' && Letter <= '~' ? Letter : ' ');
				if (TextWidth(Font, Longer + std::string(Cut)) > Room)
				{
					return Shown + std::string(Cut);
				}
				Shown = Longer;
			}
			return Shown;
		}
	}

	TScript<> RunModsPage(FShellParts& Shell)
	{
		FModDesk Desk(Shell.Host, Shell.Edition, Shell.Cast);
		co_await RunOptionPage(
			Shell, "mods",
			[&Shell, &Desk]() {
				std::vector<FOption> Options;
				for (const FModDesk::FLine& Line : Desk.Lines())
				{
					FOption& Option = Options.emplace_back();
					Option.Name = NameShown(Shell.Menus.Art.Font, Line.Name);
					if (Line.bIsOn)
					{
						Option.Value = *Line.bIsOn ? "On" : "Off";
						Option.Turn = [Take = Line.Take](int32) { Take(); };
					}
					else
					{
						Option.Live = Line.Value;
						Option.Press = Line.Take;
						Option.Turn = Line.Turn;
					}
				}
				Options.push_back({"Back", {}, {}, {}});
				return Options;
			},
			[&Desk]() { Desk.Step(); });
		Desk.Leave();
	}
}
