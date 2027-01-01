#include "LinesPage.h"
#include "SettingPages.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		enum ELine : int32
		{
			Effects,
			Music,
			Kind,
			InBackground,
			Done,
			LineCount,
		};

		constexpr int32 VolumeStep = 8;

		/** As many strokes as the volume has parts, those it reaches lit. */
		void DrawBar(FMenus& Menus, int32 Volume, int32 Y, bool bIsChosen)
		{
			constexpr int32 StrokeCount = 21;
			constexpr int32 PartsOfStroke = 6;
			constexpr int32 StrokesApart = 4;
			constexpr int32 Aside = 60;
			constexpr int32 AsideOfMost = Aside + 0x60;
			constexpr int32 ColourCount = 7;
			constexpr char Stroke = '1';
			constexpr int32 GreyStroke = 15;
			FMenuStage& Stage = Menus.Stage;
			const int32 X = Stage.Width() / 2;
			const int32 Lit = Volume / PartsOfStroke;
			if (Lit == 0)
			{
				Stage.Write(FTextPlace::Left(X, Y), Menus.Text(MenuText::Off));
				return;
			}
			Stage.Write(FTextPlace::Left(X, Y), Menus.Text(MenuText::Softest));
			const uint32 Key = Stage.NextKey();
			for (int32 Index = 0; Index < StrokeCount; ++Index)
			{
				const bool bIsLit = Index < Lit;
				Stage.PutLetter(Stroke, X + Aside + Index * StrokesApart, Y, bIsLit && bIsChosen ? Index % ColourCount << 4 : 0, bIsLit ? 0 : GreyStroke, Key + static_cast<uint32>(Index));
			}
			Stage.Write(FTextPlace::Left(X + AsideOfMost, Y), Menus.Text(MenuText::Loudest));
		}

		void Draw(FMenus& Menus, int32 Chosen)
		{
			constexpr int32 LampSize = 2;
			FMenuStage& Stage = Menus.Stage;
			const FPlayerSettings& Settings = Menus.Host.Settings();
			const auto RowOf = [&Stage](int32 Line) { return Stage.Height() / 4 + Line * (Stage.Height() / 8); };
			const std::array<std::string, LineCount> Names{Menus.Text(MenuText::EffectVolume), Menus.Text(MenuText::MusicVolume), "#Quality", "#Sound in Background", Menus.Text(MenuText::SoundDone)};
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeader(Menus.Text(Chosen == Done ? MenuText::SoundOptions : MenuText::TurnVolume));
			Stage.WriteHeadline(Menus.Text(MenuText::SoundOptions));
			for (int32 Line = 0; Line < LineCount; ++Line)
			{
				Stage.WriteLine(FTextPlace::Left(Stage.NamesX(), RowOf(Line)), Names[static_cast<std::size_t>(Line)], Line == Chosen, FMenuStage::Gentle);
			}
			DrawBar(Menus, Settings.SecondGame.EffectVolume, RowOf(Effects) + Stage.Height() / 16, Chosen == Effects);
			DrawBar(Menus, Settings.SecondGame.MusicVolume, RowOf(Music) + Stage.Height() / 16, Chosen == Music);
			const int32 ValueX = Stage.Width() * 6 / 8;
			Stage.Write(FTextPlace::Left(ValueX, RowOf(Kind)), Settings.SecondGame.bOriginalSound ? "#Original" : "#Clean");
			Stage.Write(FTextPlace::Left(ValueX, RowOf(InBackground)), OnOrOff(Menus, Settings.Display.bSoundInBackground));
			Stage.EndLetters();
			Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() / 4, RowOf(Chosen), FMenuLamp::EKind::Bar, LampSize)});
		}

		/** Louder and softer to the ends, or with Enter louder and from the loudest to silence. */
		int32 VolumeAfter(EMenuKey Key, int32 Volume)
		{
			constexpr int32 Most = FSecondGameOptions::MostVolume;
			if (Key == EMenuKey::Enter)
			{
				return Volume < Most ? std::min(Volume + 2 * VolumeStep, Most) : 0;
			}
			return std::clamp(Volume + (Key == EMenuKey::Left ? -VolumeStep : VolumeStep), 0, Most);
		}

		void Turn(FPlayerSettings& Settings, int32 Line, EMenuKey Key)
		{
			FSecondGameOptions& Options = Settings.SecondGame;
			switch (Line)
			{
			case Effects:
				Options.EffectVolume = VolumeAfter(Key, Options.EffectVolume);
				break;
			case Music:
				Options.MusicVolume = VolumeAfter(Key, Options.MusicVolume);
				break;
			case Kind:
				Options.bOriginalSound = !Options.bOriginalSound;
				break;
			default:
				Settings.Display.bSoundInBackground = !Settings.Display.bSoundInBackground;
				break;
			}
		}
	}

	TScript<> RunSound(FMenus& Menus)
	{
		int32 Chosen = 0;
		Menus.Stage.BeginPage();
		while (true)
		{
			Draw(Menus, Chosen);
			co_await FNextStep{};
			const EMenuKey Key = Menus.TakeKey(true);
			if (Key == EMenuKey::Escape || (Key == EMenuKey::Enter && Chosen == Done))
			{
				co_return;
			}
			if (Chosen != Done && (Key == EMenuKey::Enter || Key == EMenuKey::Left || Key == EMenuKey::Right))
			{
				ChangeSettings(Menus, [Chosen, Key](FPlayerSettings& Settings) { Turn(Settings, Chosen, Key); });
			}
			Chosen = LineAfter(Key, Chosen, LineCount);
		}
	}
}
