#include "SettingPages.h"

#include "LinesPage.h"
#include "MenuPages.h"
#include "Shell/SettingTurns.h"
#include "Shell/UpdateCheck.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 BetweenTexts = 8;

		int32 WidthOf(const FMenuStage& Stage, const std::string& Text) { return FLetters(Stage.OnPage(), EFont::MenuLarge).WidthOf(Text); }

		/** A text with as many of its letters as there is room for. */
		std::string CutTo(const FMenuStage& Stage, const std::string& Text, int32 Room)
		{
			std::string Cut = Text;
			for (std::size_t Letters = Text.size(); Letters > 0 && WidthOf(Stage, Cut) > Room; --Letters)
			{
				const std::size_t Last = Text.find_last_not_of(' ', Letters - 2);
				Cut = Letters > 1 && Last != std::string::npos ? Text.substr(0, Last + 1) + "..." : std::string();
			}
			return Cut;
		}

		void Draw(FMenus& Menus, const std::string& Headline, const std::vector<FSettingLine>& Lines, int32 Chosen)
		{
			constexpr int32 LampSize = 4;
			/** With more than these the page goes along with the choice: closer together they could not be read. A small screen's page is less high. */
			constexpr int32 MostSeen = 14;
			constexpr int32 LeastApart = 18;
			FMenuStage& Stage = Menus.Stage;
			const int32 Count = static_cast<int32>(Lines.size());
			// As far apart as on the original's page of this kind, unless there are more than it has.
			const int32 ForLines = Stage.Height() * 5 / 8;
			const int32 Seen = std::min({Count, MostSeen, ForLines / LeastApart - 2});
			const int32 First = std::clamp(Chosen - Seen / 2, 0, Count - Seen);
			const int32 Apart = std::min(Stage.Height() / 11, ForLines / (Seen + 2));
			const int32 NamesX = Stage.NamesX();
			// The way back stands by itself.
			const auto RowOf = [&](int32 Line) { return Stage.Height() / 4 + (Line == Count ? Seen + 2 : Line - First + 1) * Apart; };
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeadline(Headline);
			// The values are where the original has them, unless the names need more room.
			int32 ValuesX = Stage.Width() * 6 / 8;
			for (const FSettingLine& Line : Lines)
			{
				ValuesX = Line.Value.empty() ? ValuesX : std::max(ValuesX, std::min(NamesX + WidthOf(Stage, Line.Name) + BetweenTexts, Stage.Width() * 7 / 8));
			}
			const bool bTurns = Chosen < Count && !Lines[static_cast<std::size_t>(Chosen)].bIsAction;
			Stage.WriteHeader(bTurns ? std::string_view(Menus.Text(MenuText::TurnVolume)) : std::string_view());
			for (int32 Line = 0; Line <= Count; ++Line)
			{
				if (Line < Count && (Line < First || Line >= First + Seen))
				{
					continue;
				}
				std::string Name = Line < Count ? Lines[static_cast<std::size_t>(Line)].Name : Menus.Text(MenuText::Done);
				if (Line < Count)
				{
					const std::string& Value = Lines[static_cast<std::size_t>(Line)].Value;
					const int32 ValueX = std::min(ValuesX, Stage.Width() - BetweenTexts - WidthOf(Stage, Value));
					Stage.Write(FTextPlace::Left(ValueX, RowOf(Line)), Value);
					Name = CutTo(Stage, Name, (Value.empty() ? Stage.Width() : ValueX) - BetweenTexts - NamesX);
				}
				const FTextPlace Place = FTextPlace::Left(NamesX, RowOf(Line));
				// There are more behind a grey one.
				if ((Line == First && First > 0) || (Line == First + Seen - 1 && Line + 1 < Count))
				{
					Stage.WriteGrey(Place, Name);
				}
				else
				{
					Stage.WriteLine(Place, Name, Line == Chosen, FMenuStage::Gentle);
				}
			}
			Stage.EndLetters();
			Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() / 4, RowOf(Chosen), FMenuLamp::EKind::Bar, LampSize)});
		}

		TScript<> RunWeapons(FMenus& Menus)
		{
			return RunSettings(Menus, "#Weapons",
				[&Menus]
				{
					const FPlayStyles& Styles = Menus.Host.Settings().Styles;
					std::vector<FSettingLine> Lines{{"#Weapons From", std::string(NameOfStyle(Menus.Host.Settings(), &FPlayStyles::ArmsInSecondGame)),
						[&Menus](int32) { ChangeSettings(Menus, [](FPlayerSettings& S) { TurnStyle(S, &FPlayStyles::ArmsInSecondGame); }); }}};
					for (const FNamedArm& Each : ArmsIn(EGame::Jazz2, Styles.ArmsInSecondGame))
					{
						Lines.push_back({"#" + std::string(Each.Name), std::string(NameOfSupply(Styles.EndlessInSecondGame, Each.Arm)),
							[&Menus, Arm = Each.Arm](int32) { ChangeSettings(Menus, [Arm](FPlayerSettings& S) { S.Styles.EndlessInSecondGame.Turn(Arm); }); }});
					}
					return Lines;
				});
		}

		/** There is nothing on it but the one choice, so that it is no page of its own. */
		template <EPlayStyle FPlayStyles::* Which>
		TScript<> TurnOne(FMenus& Menus)
		{
			ChangeSettings(Menus, [](FPlayerSettings& S) { TurnStyle(S, Which); });
			co_return;
		}

		/** The program has pages of its own for that. */
		TScript<> AddGames(FMenus& Menus)
		{
			Menus.Host.AddGames();
			co_return;
		}

		struct FItem
		{
			std::string Name;
			TScript<> (*Run)(FMenus&);
		};

		std::vector<FItem> ItemsOf(const FMenus& Menus, bool bInPlay)
		{
			const auto Style = [&Menus](std::string Name, EPlayStyle FPlayStyles::* Which) { return "#" + std::move(Name) + ": " + std::string(NameOfStyle(Menus.Host.Settings(), Which)); };
			std::vector<FItem> Items{{Menus.Text(MenuText::Controls), RunControls}, {Menus.Text(MenuText::Video), RunVideo}, {Menus.Text(MenuText::Sound), RunSound},
				{Menus.Text(MenuText::SelectLanguage), RunLanguages},
				{Style("Play Style", &FPlayStyles::InSecondGame), TurnOne<&FPlayStyles::InSecondGame>}};
			if (Menus.Host.Installed(EEdition::Jazz1))
			{
				Items.push_back(Menus.Host.Settings().Finished.AreAll() ? FItem{"#Weapons", RunWeapons}
																		: FItem{Style("Weapons", &FPlayStyles::ArmsInSecondGame), TurnOne<&FPlayStyles::ArmsInSecondGame>});
			}
			Items.push_back({"#Port Enhancements", RunEnhancements});
			// A level goes on with what it was read with.
			if (!bInPlay && !Menus.Host.PlayersFolder().empty())
			{
				Items.push_back({"#Mods", RunMods});
			}
			if (!Menus.Host.OtherGames().empty())
			{
				Items.push_back({"#Switch Game", RunOtherGames});
			}
			if (!bInPlay && Menus.Host.CanAddGames())
			{
				Items.push_back({"#Add Games", AddGames});
			}
			if (const FUpdateCheck* const Updates = Menus.Host.Updates(); !bInPlay && Updates != nullptr && Updates->MayAsk())
			{
				Items.push_back({"#Updates", RunUpdates});
			}
			Items.push_back({Menus.Text(MenuText::Done), nullptr});
			return Items;
		}
	}

	const std::string& OnOrOff(const FMenus& Menus, bool bOn)
	{
		return Menus.Text(bOn ? MenuText::On : MenuText::Off);
	}

	TScript<> RunSettings(FMenus& Menus, std::string Headline, std::function<std::vector<FSettingLine>()> Make)
	{
		int32 Chosen = 0;
		Menus.Stage.BeginPage();
		while (true)
		{
			const std::vector<FSettingLine> Lines = Make();
			const int32 Count = static_cast<int32>(Lines.size());
			Chosen = std::min(Chosen, Count);
			Draw(Menus, Headline, Lines, Chosen);
			co_await FNextStep{};
			const EMenuKey Key = Menus.TakeKey(true);
			if (Key == EMenuKey::Escape || (Key == EMenuKey::Enter && Chosen == Count))
			{
				co_return;
			}
			const bool bSideways = Chosen < Count && !Lines[static_cast<std::size_t>(Chosen)].bIsAction && (Key == EMenuKey::Left || Key == EMenuKey::Right);
			if (Chosen < Count && Key == EMenuKey::Enter && Lines[static_cast<std::size_t>(Chosen)].Press)
			{
				Lines[static_cast<std::size_t>(Chosen)].Press();
			}
			else if (Chosen < Count && (Key == EMenuKey::Enter || bSideways))
			{
				Lines[static_cast<std::size_t>(Chosen)].Turn(Key == EMenuKey::Left ? -1 : 1);
			}
			Chosen = LineAfter(Key, Chosen, Count + 1);
		}
	}

	TScript<> RunVideo(FMenus& Menus)
	{
		return RunSettings(Menus, Menus.Text(MenuText::VideoOptions),
			[&Menus]
			{
				constexpr std::array<std::string_view, 3> Widths{"Window", "16:9", "4:3"};
				const FPlayerSettings& Settings = Menus.Host.Settings();
				const FDisplayOptions& Display = Settings.Display;
				const auto Flag = [&Menus](std::string Name, bool bOn, bool& (*Which)(FPlayerSettings&))
				{ return FSettingLine{std::move(Name), OnOrOff(Menus, bOn), [&Menus, Which](int32) { ChangeSettings(Menus, [Which](FPlayerSettings& S) { Which(S) = !Which(S); }); }}; };
				std::vector<FSettingLine> Lines;
				if (Menus.Host.IsTouched())
				{
					Lines.push_back({"#Touch Movement", std::string(NameOfTouchWays(Settings.Touch.Ways)),
						[&Menus](int32 By) { ChangeSettings(Menus, [By](FPlayerSettings& S) { TakeNext(S.Touch.Ways, By, 2); }); }});
					Lines.push_back({"#Touch Controls", std::to_string(Settings.Touch.Strength) + "%",
						[&Menus](int32 By) { ChangeSettings(Menus, [By](FPlayerSettings& S) { TurnTouchStrength(S.Touch, By); }); }});
				}
				else
				{
					Lines.push_back(Flag("#Full Screen", Display.bFullScreen, [](FPlayerSettings& S) -> bool& { return S.Display.bFullScreen; }));
				}
				if (!Menus.Host.IsTouched() && !Display.bFullScreen && !Menus.Host.WindowSizes().empty())
				{
					const FDisplaySize Now = WindowSizeOf(Menus.Host);
					Lines.push_back({"#Window Size", std::to_string(Now.Width) + "x" + std::to_string(Now.Height),
						[&Menus](int32 By) { ChangeSettings(Menus, [&Menus, By](FPlayerSettings& S) { S.Display.WindowSize = NextWindowSize(Menus.Host, By); }); }});
				}
				Lines.push_back({"#View Width", std::string(Widths[static_cast<std::size_t>(Display.ViewWidth)]),
					[&Menus](int32 By) { ChangeSettings(Menus, [By](FPlayerSettings& S) { TakeNext(S.Display.ViewWidth, By, 3); }); }});
				Lines.push_back({"#Camera", Display.SecondCamera == ELike::FirstGame ? "Jazz 1" : "Jazz 2",
					[&Menus](int32 By) { ChangeSettings(Menus, [By](FPlayerSettings& S) { TakeNext(S.Display.SecondCamera, By, 2); }); }});
				if (Menus.Host.Installed(EEdition::Jazz1))
				{
					Lines.push_back({"#HUD", std::string(NameOfHud(Display.SecondHud)),
						[&Menus](int32 By) { ChangeSettings(Menus, [By](FPlayerSettings& S) { TurnHud(S.Display.SecondHud, By); }); }});
				}
				Lines.push_back({"#Art", Display.Art == EPictureArt::Smooth ? "Smooth" : "Pixels",
					[&Menus](int32 By) { ChangeSettings(Menus, [By](FPlayerSettings& S) { TakeNext(S.Display.Art, By, 2); }); }});
				Lines.push_back(Flag("#Glow", Display.bGlow, [](FPlayerSettings& S) -> bool& { return S.Display.bGlow; }));
				Lines.push_back(Flag("#Lights", Display.bLights, [](FPlayerSettings& S) -> bool& { return S.Display.bLights; }));
				Lines.push_back({"#Screen", Display.Screen == EScreenKind::Tube ? "CRT" : "Flat",
					[&Menus](int32 By) { ChangeSettings(Menus, [By](FPlayerSettings& S) { TakeNext(S.Display.Screen, By, 2); }); }});
				Lines.push_back(Flag(Menus.Text(MenuText::AmbientLighting), Settings.SecondGame.bAmbientLight, [](FPlayerSettings& S) -> bool& { return S.SecondGame.bAmbientLight; }));
				Lines.push_back(Flag("#Pause in Background", Display.bPauseInBackground, [](FPlayerSettings& S) -> bool& { return S.Display.bPauseInBackground; }));
				return Lines;
			});
	}

	TScript<> RunEnhancements(FMenus& Menus)
	{
		return RunSettings(Menus, "#Port Enhancements",
			[&Menus]
			{
				const auto Rule = [&Menus](std::string Name, bool FRules::* Which)
				{
					return FSettingLine{std::move(Name), OnOrOff(Menus, Menus.Host.Settings().Rules.*Which),
						[&Menus, Which](int32) { ChangeSettings(Menus, [Which](FPlayerSettings& S) { S.Rules.*Which = !(S.Rules.*Which); }); }};
				};
				std::vector<FSettingLine> Lines{Rule("#All in Sight Moves", &FRules::bAllInSightAwake), Rule("#Life for 100 Gems", &FRules::bLifeForGems),
					Rule("#Pepper Turns Nobody", &FRules::bPepperAlone), Rule("#Snow after a Death", &FRules::bSnowGoesOn), Rule("#Dying Drops the Flag", &FRules::bFlagDrops),
					Rule("#See-Through Passages", &FRules::bSeeThroughPassages), Rule("#Enemy Helper", &FRules::bShowsEnemies),
					Rule("#Item Helper", &FRules::bShowsItems), Rule("#Level Helper", &FRules::bShowsWaysOut),
					Rule("#Instant Loads", &FRules::bInstantLoads)};
				if (Menus.Files.Tables.bIsForChristmas)
				{
					Lines.push_back(Rule("#All Party Modes", &FRules::bAllParties));
				}
				if (Menus.Host.Settings().Styles.ArmsInSecondGame == EPlayStyle::FirstGame)
				{
					// This game's own weapons go on firing as they are.
					Lines.push_back({"#Auto Fire", std::string(NameOfRate(Menus.Host.Settings().Rules.AutoFire)),
						[&Menus](int32 By) { ChangeSettings(Menus, [By](FPlayerSettings& S) { TurnRate(S, By); }); }});
				}
				if (Menus.Host.IsTouched())
				{
					const FPlayerSettings& Settings = Menus.Host.Settings();
					Lines.push_back({"#Touch Fire", std::string(NameOfTouchFire(Settings, Settings.Styles.ArmsInSecondGame)),
						[&Menus](int32) { ChangeSettings(Menus, [](FPlayerSettings& S) { TurnTouchFire(S, S.Styles.ArmsInSecondGame); }); }});
				}
				return Lines;
			});
	}

	TScript<> RunUpdates(FMenus& Menus)
	{
		return RunSettings(Menus, "#Updates",
			[&Menus]
			{
				FUpdateCheck& Updates = *Menus.Host.Updates();
				FSettingLine Newest{"#Newest Version", NewsOf(Updates), [&Updates](int32) { FollowNews(Updates); }};
				Newest.bIsAction = true;
				return std::vector<FSettingLine>{Newest, {"#Check at Start", OnOrOff(Menus, Menus.Host.Settings().bAsksForUpdates),
					[&Menus](int32) { ChangeSettings(Menus, [](FPlayerSettings& S) { S.bAsksForUpdates = !S.bAsksForUpdates; }); }}};
			});
	}

	TScript<std::optional<EEdition>> ChooseGameOf(FMenus& Menus, std::string Header, std::vector<EEdition> Games)
	{
		const std::optional<int32> Game = co_await ChooseLine(Menus,
			[&Menus, &Header, &Games]
			{
				FLinesPage Page;
				Page.Header = Header;
				Page.Headline = Page.Header;
				for (const EEdition Edition : Games)
				{
					Page.Lines.push_back("#" + std::string(EditionOf(Edition).Title));
				}
				Page.Lines.push_back(Menus.Text(MenuText::Cancel));
				Page.First = FTextPlace::Middle(0, Menus.Stage.Height() / 3);
				Page.Apart = Menus.Stage.Height() / 8;
				Page.Lamp = FMenuLamp{Menus.Stage.Width() / 2, 0};
				return Page;
			});
		co_return Game && *Game < static_cast<int32>(Games.size()) ? std::optional(Games[static_cast<std::size_t>(*Game)]) : std::nullopt;
	}

	TScript<> RunOtherGames(FMenus& Menus)
	{
		if (const std::optional<EEdition> Game = co_await ChooseGameOf(Menus, "#Switch Game", Menus.Host.OtherGames()))
		{
			Menus.Host.GoTo({*Game});
			co_await FNextStep{};
		}
	}

	TScript<> RunOptions(FMenus& Menus, bool bInPlay)
	{
		int32 Chosen = 0;
		while (true)
		{
			const std::optional<int32> Item = co_await ChooseLine(Menus,
				[&Menus, bInPlay]
				{
					const int32 Height = Menus.Stage.Height();
					FLinesPage Page;
					Page.Header = Menus.Text(MenuText::SetOptions);
					Page.Headline = Menus.Text(MenuText::OptionsHeadline);
					for (const FItem& Each : ItemsOf(Menus, bInPlay))
					{
						Page.Lines.push_back(Each.Name);
					}
					Page.First = FTextPlace::Middle(0, Height / 4);
					Page.Apart = std::min(Height / 8, Height * 5 / 8 / (static_cast<int32>(Page.Lines.size()) - 1));
					Page.Lamp = FMenuLamp{Menus.Stage.Width() / 2, 0};
					return Page;
				},
				Chosen);
			const FItem Next = Item ? ItemsOf(Menus, bInPlay)[static_cast<std::size_t>(*Item)] : FItem{{}, nullptr};
			if (Next.Run == nullptr)
			{
				co_return;
			}
			Chosen = *Item;
			co_await Next.Run(Menus);
		}
	}
}
