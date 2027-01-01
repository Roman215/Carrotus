#include "Editor/LevelSettings.h"

#include <algorithm>
#include <format>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 RowHeight = 24;
		constexpr int32 FieldHeight = 18;
		constexpr int32 LabelWidth = 92;

		/** A row of the dialog: its label, and the room beside it. */
		FBox Row(FUi& Ui, const FBox& Box, int32 Index, std::string_view Label)
		{
			const int32 Y = Box.Y + Index * RowHeight;
			Ui.Text(Label, Box.X, Y + 5);
			return {Box.X + LabelWidth, Y, Box.Width - LabelWidth, FieldHeight};
		}

		std::string NameOf(const FSurroundings& Around, std::string_view Key)
		{
			const auto Found = std::ranges::find(Around.Levels, Key, &FSurroundings::FLevelName::Key);
			return Found == Around.Levels.end() ? std::string(Key) : Found->Name.empty() ? Found->Key : Found->Name;
		}
	}

	void FLevelSettingsDialog::Open(const FOpenLevel& Level)
	{
		bIsOpen = true;
		Now = Level.Work.Drawing().Settings;
		Layer = Level.View.Layer;
		Width = Level.Work.Drawing().Layers[Layer].Width;
		Height = Level.Work.Drawing().Layers[Layer].Height;
		Text = 0;
	}

	void FLevelSettingsDialog::OpenLevels(EList Which, const FSurroundings& Around)
	{
		const std::string& Is = Which == Next ? Now.Head.Next : Now.Head.Secret;
		std::vector<FListDialog::FLine> Lines{{.Text = Which == Next ? "The one after it in the list" : "None"}};
		int32 Chosen = Is.empty() ? 0 : FListDialog::None;
		for (const FSurroundings::FLevelName& Level : Around.Levels)
		{
			Chosen = Level.Key == Is ? static_cast<int32>(Lines.size()) : Chosen;
			Lines.push_back({.Text = Level.Name.empty() ? Level.Key : Level.Name, .Beside = Level.Key});
		}
		if (Which == Next)
		{
			Chosen = Is == Episodes::EndOfEpisode ? static_cast<int32>(Lines.size()) : Chosen;
			Lines.push_back({.Text = "None: the episode ends here"});
		}
		List.Open(Which, Which == Next ? "Where Its End Leads" : "Where Its Secret Way Leads", std::move(Lines), Chosen);
	}

	void FLevelSettingsDialog::StepLists(FUi& Ui, const FSurroundings& Around)
	{
		const std::optional<int32> Answer = List.Step(Ui);
		if (!Answer)
		{
			return;
		}
		const auto Index = static_cast<std::size_t>(*Answer);
		if (List.Purpose() == Song)
		{
			Now.Music = Around.Songs[Index];
			return;
		}
		std::string& Way = List.Purpose() == Next ? Now.Head.Next : Now.Head.Secret;
		Way = Index == 0 ? std::string() : Index <= Around.Levels.size() ? Around.Levels[Index - 1].Key : std::string(Episodes::EndOfEpisode);
	}

	void FLevelSettingsDialog::StepFirst(FUi& Ui, const FBox& Box)
	{
		const FBox Water = Row(Ui, Box, 0, "Water");
		constexpr int32 HalfTile = FKitTile::Size / 2;
		constexpr int32 InMiddle = 32 * FKitTile::Size;
		if (Ui.Button({Water.X, Water.Y, 44, FieldHeight}, {.Text = Now.Water ? "On" : "Off", .Hint = "Only levels after ones with water show any", .bOn = Now.Water.has_value()}))
		{
			Now.Water = Now.Water ? std::nullopt : std::optional(InMiddle);
		}
		if (Now.Water)
		{
			const int32 Halves = *Now.Water / HalfTile;
			const std::string Shown = std::format("From row {}{}", Halves / 2, Halves % 2 != 0 ? " and a half" : "");
			const int32 Is = Ui.Stepper({Water.X + 48, Water.Y, Water.Width - 48, FieldHeight}, Halves, 0, 127, Shown);
			Now.Water = Is != Halves ? Is * HalfTile : *Now.Water;
		}
	}

	void FLevelSettingsDialog::StepSecond(FUi& Ui, const FBox& Box, const FDrawing& Drawing)
	{
		constexpr int32 LargestWidth = 1024;
		constexpr int32 LargestHeight = 512;
		constexpr int32 FullLight = 64;
		const FBox Size = Row(Ui, Box, 0, Layer == Drawing.Play ? std::string("Size") : std::format("Size, layer {}", Layer + 1));
		const int32 Half = Size.Width / 2 - 2;
		Width = Ui.Stepper({Size.X, Size.Y, Half, FieldHeight}, Width, 1, LargestWidth, std::format("{} wide", Width));
		Height = Ui.Stepper({Size.X + Half + 4, Size.Y, Half, FieldHeight}, Height, 1, LargestHeight, std::format("{} high", Height));
		const FBox Light = Row(Ui, Box, 1, "Light");
		Now.Light = Ui.Stepper({Light.X, Light.Y, Half, FieldHeight}, Now.Light, 0, FullLight, std::format("{} at first", Now.Light * 100 / FullLight) + "%");
		Now.LeastLight = Ui.Stepper({Light.X + Half + 4, Light.Y, Half, FieldHeight}, Now.LeastLight, 0, FullLight, std::format("{} least", Now.LeastLight * 100 / FullLight) + "%");
		if (Now.Texts.empty())
		{
			return;
		}
		const FBox Which = Row(Ui, Box, 2, "Text");
		const auto Last = static_cast<int32>(Now.Texts.size()) - 1;
		if (const int32 Is = Ui.Stepper({Which.X, Which.Y, 90, FieldHeight}, static_cast<int32>(Text), 0, Last); !Ui.IsWriting())
		{
			Text = static_cast<std::size_t>(Is);
		}
		Ui.Text("what the signs with it say; @ begins a line", Which.X + 96, Which.Y + 5, Shade::Middle);
		constexpr std::size_t Longest = 500;
		Ui.TextField("sign", {Box.X, Which.Y + RowHeight, Box.Width, FieldHeight}, Now.Texts[Text], Longest);
	}

	void FLevelSettingsDialog::Step(FUi& Ui, FOpenLevel& Level, const FSurroundings& Around)
	{
		constexpr int32 DialogWidth = 420;
		constexpr int32 DialogHeight = 286;
		constexpr std::size_t LongestName = 48;
		const FDrawing& Drawing = Level.Work.Drawing();
		const bool bIsBlocked = Ui.IsBlocked();
		Ui.SetBlocked(bIsBlocked || List.IsOpen());
		const FBox Box = BeginDialog(Ui, "This Level", DialogWidth, DialogHeight);
		Ui.TextField("level name", Row(Ui, Box, 0, "Name"), Now.Head.Name, LongestName);
		if (Ui.Button(Row(Ui, Box, 1, "Music"), {.Icon = EIcon::Music, .Text = Now.Music.empty() ? "As in the level it takes after" : Now.Music}))
		{
			std::vector<FListDialog::FLine> Lines;
			std::ranges::transform(Around.Songs, std::back_inserter(Lines), [](const std::string& Name) { return FListDialog::FLine{.Text = Name}; });
			const auto Is = std::ranges::find(Around.Songs, Now.Music);
			List.Open(Song, "Music", std::move(Lines), Is != Around.Songs.end() ? static_cast<int32>(Is - Around.Songs.begin()) : FListDialog::None);
		}
		const std::string& Next = Now.Head.Next;
		if (Ui.Button(Row(Ui, Box, 2, "End leads to"), {.Icon = EIcon::Next, .Text = Next.empty() ? "The one after it in the list" : Next == Episodes::EndOfEpisode ? "None: the episode ends here" : NameOf(Around, Next)}))
		{
			OpenLevels(EList::Next, Around);
		}
		if (Ui.Button(Row(Ui, Box, 3, "Secret way to"), {.Icon = EIcon::Secret, .Text = Now.Head.Secret.empty() ? "None" : NameOf(Around, Now.Head.Secret)}))
		{
			OpenLevels(EList::Secret, Around);
		}
		const FBox Kind = Row(Ui, Box, 4, "Kind");
		if (Ui.Button({Kind.X, Kind.Y, Kind.Width / 2 - 2, FieldHeight}, {.Text = "On the way", .Hint = "Comes after the one before it in the list", .bOn = !Now.Head.bIsSecret}))
		{
			Now.Head.bIsSecret = false;
		}
		if (Ui.Button({Kind.X + Kind.Width / 2 + 2, Kind.Y, Kind.Width / 2 - 2, FieldHeight}, {.Text = "Secret level", .Hint = "Only other levels' ways lead to it", .bOn = Now.Head.bIsSecret}))
		{
			Now.Head.bIsSecret = true;
		}
		const FBox Rest{Box.X, Box.Y + 5 * RowHeight + 6, Box.Width, Box.Height - 5 * RowHeight - 6};
		Ui.Painter().Fill({Rest.X, Rest.Y - 5, Rest.Width, 1}, Shade::PanelDark);
		Level.Kit->Game == EGame::Jazz1 ? StepFirst(Ui, Rest) : StepSecond(Ui, Rest, Drawing);

		constexpr int32 ButtonWidth = 90;
		const int32 Y = Box.Y + Box.Height - FUi::ButtonHeight;
		const bool bIsDone = Ui.Button({Box.X, Y, ButtonWidth, FUi::ButtonHeight}, {.Text = "Done", .Tone = ETone::Go});
		const bool bIsLeft = Ui.Button({Box.X + Box.Width - ButtonWidth, Y, ButtonWidth, FUi::ButtonHeight}, {.Text = "Cancel"})
			|| (!Ui.IsBlocked() && !Ui.IsWriting() && Ui.Hand().IsKeyPressed("Escape"));
		if (bIsDone)
		{
			Level.Work.Open();
			Level.Work.Resize(Layer, Width, Height);
			Level.Work.SetSettings(Now);
			Level.Work.Close();
		}
		if (bIsDone || bIsLeft)
		{
			bIsOpen = false;
			Ui.StopWriting();
			Ui.Hand().ForgetKeys();
		}
		Ui.SetBlocked(bIsBlocked);
		if (List.IsOpen())
		{
			StepLists(Ui, Around);
		}
	}
}
