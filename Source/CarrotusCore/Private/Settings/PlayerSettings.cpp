#include "Settings/PlayerSettings.h"

#include "Foundation/KeyValueText.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <optional>
#include <system_error>
#include <utility>

namespace Carrotus
{
	namespace
	{
		/** The keys of each action, or nothing for an action a text does not name. */
		using FBoundKeys = std::array<std::optional<std::vector<std::string>>, ActionCount>;

		constexpr std::array<std::string_view, ArmCount> ArmNames{"bouncer", "ice", "seeker", "missile", "toaster", "tnt", "pepper", "electro"};

		constexpr std::string_view Header = "# Carrotus's settings: one \"key = value\" a line. A key left out takes its default.\n";

		/** Writes each setting as a line. */
		class FWriter : public FKeyValueWriter
		{
		public:
			FWriter() : FKeyValueWriter(Header) {}

			void Name(std::string_view Key, const std::string& Value) { Line(Key, Value); }
			void Number(std::string_view Key, uint32 Value) { Line(Key, std::to_string(Value)); }

			void Keys(std::string_view Key, const std::optional<std::vector<std::string>>& Values) { Words(Key, *Values); }

			void Arms(std::string_view Key, const FArmSet& Set)
			{
				std::vector<std::string> Names;
				for (std::size_t Arm = 0; Arm < ArmNames.size(); ++Arm)
				{
					if (Set.Has(static_cast<EArm>(Arm)))
					{
						Names.emplace_back(ArmNames[Arm]);
					}
				}
				Words(Key, Names);
			}

			/** Each name a line of its own, the key numbered from 1 ("key.1"). */
			void Names(std::string_view Key, const std::vector<std::string>& Values)
			{
				for (std::size_t Index = 0; Index < Values.size(); ++Index)
				{
					Line(std::string(Key) + "." + std::to_string(Index + 1), Values[Index]);
				}
			}

			/** A size as its width and height ("1920x1080"); an unset size as nothing. */
			void Size(std::string_view Key, const FDisplaySize& Value)
			{
				Line(Key, Value.IsSet() ? std::to_string(Value.Width) + "x" + std::to_string(Value.Height) : std::string());
			}
		};

		/** A text that is one whole number and nothing else. */
		template <typename TNumber>
		bool ReadNumber(std::string_view Text, TNumber& Number)
		{
			const std::from_chars_result Read = std::from_chars(Text.data(), Text.data() + Text.size(), Number);
			return Read.ec == std::errc() && Read.ptr == Text.data() + Text.size();
		}

		/** Takes each setting from the text's lines, leaving those it lacks or cannot read. */
		class FReader : public FKeyValueReader
		{
		public:
			using FKeyValueReader::FKeyValueReader;

			void Name(std::string_view Key, std::string& Value) const
			{
				if (const std::string* Read = Find(Key))
				{
					Value = *Read;
				}
			}

			void Number(std::string_view Key, uint32& Value) const
			{
				const std::string* const Read = Find(Key);
				if (uint32 Number = 0; Read != nullptr && ReadNumber(*Read, Number))
				{
					Value = Number;
				}
			}

			void Keys(std::string_view Key, std::optional<std::vector<std::string>>& Read) const { Read = Words(Key); }

			/** A name that no weapon has is passed over. */
			void Arms(std::string_view Key, FArmSet& Set) const
			{
				Set = {};
				const std::vector<std::string> Names = Words(Key).value_or(std::vector<std::string>{});
				for (std::size_t Arm = 0; Arm < ArmNames.size(); ++Arm)
				{
					if (std::ranges::find(Names, ArmNames[Arm]) != Names.end())
					{
						Set.Turn(static_cast<EArm>(Arm));
					}
				}
			}

			/** The names of the numbered keys, in their numbers' order; a key not numbered, or a name left empty, is passed over. */
			void Names(std::string_view Key, std::vector<std::string>& Read) const
			{
				std::vector<std::pair<int32, std::string>> Numbered;
				for (const auto& [Rest, Value] : Prefixed(std::string(Key) + "."))
				{
					int32 Number = 0;
					if (ReadNumber(Rest, Number) && !Value.empty())
					{
						Numbered.emplace_back(Number, std::string(Value));
					}
				}
				std::sort(Numbered.begin(), Numbered.end());
				Read.clear();
				for (auto& [Number, Value] : Numbered)
				{
					Read.push_back(std::move(Value));
				}
			}

			/** A size of two positive numbers; an empty value leaves the size unset. */
			void Size(std::string_view Key, FDisplaySize& Value) const
			{
				const std::string* Read = Find(Key);
				if (Read == nullptr)
				{
					return;
				}
				const std::string_view Text = *Read;
				const std::size_t By = Text.find('x');
				FDisplaySize Size;
				if (Text.empty())
				{
					Value = {};
				}
				else if (By != std::string_view::npos && ReadNumber(Text.substr(0, By), Size.Width) && ReadNumber(Text.substr(By + 1), Size.Height) && Size.IsSet())
				{
					Value = Size;
				}
			}
		};

		constexpr std::array<std::string_view, 8> SecondKeys{"left", "right", "up", "down", "jump", "fire", "next_weapon", "run"};

		template <typename TPlayers, typename TVisitor>
		void VisitPlayers(TPlayers& Players, TVisitor& Visitor)
		{
			for (std::size_t Index = 0; Index < Players.size(); ++Index)
			{
				const std::string Key = "second_game.player_" + std::to_string(Index + 1);
				Visitor.Name(Key + ".name", Players[Index].Name);
				Visitor.Level(Key + ".rabbit", Players[Index].Rabbit, 0, FLocalPlayer::RabbitCount - 1);
				Visitor.Name(Key + ".character", Players[Index].Own);
				Visitor.Number(Key + ".colours", Players[Index].Colours);
				Visitor.Choice(Key + ".controls", Players[Index].Controls, {"keyboard", "keyboard_2", "controller_1", "controller_2", "controller_3", "controller_4"});
			}
		}

		/** Every setting by its key, in the text's order. The controls go through Bindings, and those of the second keyboard through Second. */
		template <typename TSettings, typename TVisitor>
		void VisitSettings(TSettings& Settings, TVisitor& Visitor, FBoundKeys& Bindings, FBoundKeys& Second)
		{
			constexpr std::array<std::string_view, ActionCount> Actions{"left", "right", "up", "down", "jump", "fire", "next_weapon", "run",
				"weapon_1", "weapon_2", "weapon_3", "weapon_4", "weapon_5", "weapon_6", "weapon_7", "weapon_8", "weapon_9", "menu", "pause", "confirm", "cancel"};
			for (std::size_t Action = 0; Action < Actions.size(); ++Action)
			{
				Visitor.Keys("controls." + std::string(Actions[Action]), Bindings[Action]);
			}
			Visitor.Choice("controls.button_names", Settings.ButtonNames, {"automatic", "xbox", "playstation", "nintendo", "steam_deck"});
			Visitor.Flag("controls.vibration", Settings.bVibration);
			Visitor.Choice("controls.touch_movement", Settings.Touch.Ways, {"d_pad", "stick"});
			Visitor.Flag("controls.touch_fire_stays", Settings.Touch.bFireStays);
			Visitor.Level("controls.touch_strength", Settings.Touch.Strength, FTouchOptions::LeastStrength, FTouchOptions::MostStrength);
			Visitor.Level("sound.music_volume", Settings.Sound.MusicVolume, 0, FSoundOptions::MostVolume);
			Visitor.Level("sound.effect_volume", Settings.Sound.EffectVolume, 0, FSoundOptions::MostVolume);
			Visitor.Choice("sound.quality", Settings.Sound.bAsOnSoundCard, {"clean", "sound_card"});
			Visitor.Flag("sound.in_background", Settings.Display.bSoundInBackground);
			Visitor.Flag("display.full_screen", Settings.Display.bFullScreen);
			Visitor.Size("display.window_size", Settings.Display.WindowSize);
			Visitor.Choice("display.view_width", Settings.Display.ViewWidth, {"window", "16:9", "4:3"});
			Visitor.Choice("display.pixels", Settings.Display.Pixels, {"square", "tall"});
			Visitor.Choice("display.art", Settings.Display.Art, {"pixels", "smooth"});
			Visitor.Flag("display.glow", Settings.Display.bGlow);
			Visitor.Flag("display.lights", Settings.Display.bLights);
			Visitor.Choice("display.screen", Settings.Display.Screen, {"flat", "tube"});
			Visitor.Choice("display.first_game_camera", Settings.Display.FirstCamera, {"jazz_1", "jazz_2"});
			Visitor.Choice("display.second_game_camera", Settings.Display.SecondCamera, {"jazz_1", "jazz_2"});
			Visitor.Choice("display.hud_in_first_game", Settings.Display.FirstHud, {"automatic", "jazz_1", "jazz_2"});
			Visitor.Choice("display.hud_in_second_game", Settings.Display.SecondHud, {"automatic", "jazz_1", "jazz_2"});
			Visitor.Flag("display.pause_in_background", Settings.Display.bPauseInBackground);
			Visitor.Choice("display.ground_detail", Settings.GroundDetail, {"low", "medium", "high"});
			Visitor.Flag("rules.all_in_sight_awake", Settings.Rules.bAllInSightAwake);
			Visitor.Flag("rules.music_goes_on", Settings.Rules.bMusicGoesOn);
			Visitor.Flag("rules.loads_in_last_level", Settings.Rules.bLoadsInLastLevel);
			Visitor.Flag("rules.whole_ground", Settings.Rules.bWholeGround);
			Visitor.Flag("rules.whole_effects", Settings.Rules.bWholeEffects);
			Visitor.Flag("rules.song_keeps_tempo", Settings.Rules.bSongKeepsTempo);
			Visitor.Flag("rules.retry_bonus_stages", Settings.Rules.bRetryBonusStages);
			Visitor.Flag("rules.whole_saves", Settings.Rules.bWholeSaves);
			Visitor.Flag("rules.instant_loads", Settings.Rules.bInstantLoads);
			Visitor.Flag("rules.slow_motion_stays", Settings.Rules.bSlowMotionStays);
			Visitor.Flag("rules.right_planet_numbers", Settings.Rules.bRightPlanetNumbers);
			Visitor.Flag("rules.see_through_passages", Settings.Rules.bSeeThroughPassages);
			Visitor.Flag("rules.shows_enemies", Settings.Rules.bShowsEnemies);
			Visitor.Flag("rules.shows_items", Settings.Rules.bShowsItems);
			Visitor.Flag("rules.shows_ways_out", Settings.Rules.bShowsWaysOut);
			Visitor.Flag("rules.infinite_level_time", Settings.Rules.bEndlessLevelTime);
			Visitor.Flag("rules.drop_through_platforms", Settings.Rules.bDropsThrough);
			Visitor.Flag("rules.keep_progress_after_death", Settings.Rules.bKeepsProgress);
			Visitor.Choice("rules.auto_fire", Settings.Rules.AutoFire, {"off", "jazz_2", "fast", "rapid"});
			Visitor.Flag("rules.life_for_gems", Settings.Rules.bLifeForGems);
			Visitor.Flag("rules.pepper_alone", Settings.Rules.bPepperAlone);
			Visitor.Flag("rules.snow_goes_on", Settings.Rules.bSnowGoesOn);
			Visitor.Flag("rules.flag_drops", Settings.Rules.bFlagDrops);
			Visitor.Flag("rules.all_parties", Settings.Rules.bAllParties);
			Visitor.Choice("play_style.first_game", Settings.Styles.InFirstGame, {"jazz_1", "jazz_2"});
			Visitor.Choice("play_style.second_game", Settings.Styles.InSecondGame, {"jazz_1", "jazz_2"});
			Visitor.Choice("play_style.first_game_weapons", Settings.Styles.ArmsInFirstGame, {"jazz_1", "jazz_2"});
			Visitor.Choice("play_style.second_game_weapons", Settings.Styles.ArmsInSecondGame, {"jazz_1", "jazz_2"});
			Visitor.Arms("play_style.first_game_infinite", Settings.Styles.EndlessInFirstGame);
			Visitor.Arms("play_style.second_game_infinite", Settings.Styles.EndlessInSecondGame);
			Visitor.Flag("finished.first_game", Settings.Finished.bFirstGame);
			Visitor.Flag("finished.second_game", Settings.Finished.bSecondGame);
			auto& Game = Settings.SecondGame;
			Visitor.Level("second_game.music_volume", Game.MusicVolume, 0, FSecondGameOptions::MostVolume);
			Visitor.Level("second_game.effect_volume", Game.EffectVolume, 0, FSecondGameOptions::MostVolume);
			Visitor.Choice("second_game.sound", Game.bOriginalSound, {"clean", "original"});
			Visitor.Flag("second_game.ambient_light", Game.bAmbientLight);
			Visitor.Name("second_game.language", Game.Language);
			for (std::size_t Action = 0; Action < SecondKeys.size(); ++Action)
			{
				Visitor.Keys("second_game.keyboard_2." + std::string(SecondKeys[Action]), Second[Action]);
			}
			Visitor.Level("second_game.players", Game.PlayerCount, 1, FSecondGameOptions::MostPlayers);
			Visitor.Flag("second_game.controls_chosen", Game.bControlsChosen);
			VisitPlayers(Game.Players, Visitor);
			Visitor.Flag("mods.own_files", Settings.ModOptions.bOwnFiles);
			Visitor.Names("mods.off", Settings.ModOptions.Off);
			Visitor.Flag("shell.asks_for_updates", Settings.bAsksForUpdates);
			Visitor.Name("shell.last_edition", Settings.LastEdition);
			Visitor.Names("shell.game_folder", Settings.GameFolders);
		}
	}

	namespace
	{
		FBoundKeys KeysOf(const FControlBindings& Controls)
		{
			FBoundKeys Keys;
			for (std::size_t Action = 0; Action < Keys.size(); ++Action)
			{
				Keys[Action] = Controls.Keys(static_cast<EAction>(Action));
			}
			return Keys;
		}

		/** One after the other, as if bound by hand: a key that two of them name goes to the last. */
		void BindAll(FControlBindings& Controls, const FBoundKeys& Keys)
		{
			for (std::size_t Action = 0; Action < Keys.size(); ++Action)
			{
				if (Keys[Action])
				{
					Controls.SetKeys(static_cast<EAction>(Action), *Keys[Action]);
				}
			}
		}
	}

	std::string WritePlayerSettings(const FPlayerSettings& Settings)
	{
		FBoundKeys Bindings = KeysOf(Settings.Controls);
		FBoundKeys Second = KeysOf(Settings.SecondGame.SecondKeyboard);
		FWriter Writer;
		VisitSettings(Settings, Writer, Bindings, Second);
		return std::move(Writer).Text();
	}

	FPlayerSettings ReadPlayerSettings(std::string_view Text)
	{
		FPlayerSettings Settings;
		FBoundKeys Bindings;
		FBoundKeys Second;
		FReader Reader(Text);
		VisitSettings(Settings, Reader, Bindings, Second);
		BindAll(Settings.Controls, Bindings);
		BindAll(Settings.SecondGame.SecondKeyboard, Second);
		return Settings;
	}
}
