#include "Support/ShellRun.h"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <iterator>

namespace Carrotus::Tests
{
	namespace
	{
		std::vector<std::string> NamesOf(const std::map<std::string, std::vector<uint8>, std::less<>>& Files)
		{
			std::vector<std::string> Names;
			std::ranges::transform(Files, std::back_inserter(Names), [](const auto& File) { return File.first; });
			return Names;
		}
	}

	std::vector<std::string> FMadeUpHost::NamesKept() const { return NamesOf(Files); }

	std::vector<std::string> FMadeUpHost::NamesKeptBy(EEdition Edition) const
	{
		const auto Other = FilesOfOthers.find(Edition);
		return Other != FilesOfOthers.end() ? NamesOf(Other->second) : std::vector<std::string>();
	}

	void FMadeUpHost::ChangeSettings(const FPlayerSettings& Settings)
	{
		Chosen = Settings;
		++Changes;
	}

	std::optional<std::vector<uint8>> FMadeUpHost::Kept(std::string_view File) const
	{
		const auto Found = Files.find(File);
		return Found != Files.end() ? std::optional(Found->second) : std::nullopt;
	}

	std::optional<std::vector<uint8>> FMadeUpHost::KeptBy(EEdition Edition, std::string_view File) const
	{
		const auto Other = FilesOfOthers.find(Edition);
		if (Other == FilesOfOthers.end())
		{
			return std::nullopt;
		}
		const auto Found = Other->second.find(File);
		return Found != Other->second.end() ? std::optional(Found->second) : std::nullopt;
	}

	bool FMadeUpHost::Keep(std::string_view File, std::span<const uint8> Bytes)
	{
		if (bKeeps)
		{
			Files[std::string(File)].assign(Bytes.begin(), Bytes.end());
		}
		return bKeeps;
	}

	std::optional<FInstalledEdition> FMadeUpHost::Installed(EEdition Edition) const
	{
		const auto Found = std::ranges::find(Lent, Edition, &FInstalledEdition::Edition);
		return Found != Lent.end() ? std::optional(*Found) : std::nullopt;
	}

	int32 LatestSlot(const FMadeUpHost& Host)
	{
		const auto File = Host.Files.find("LatestSave.txt");
		return File != Host.Files.end() ? std::atoi(std::string(File->second.begin(), File->second.end()).c_str()) - 1 : 0;
	}

	void FShellRun::GoToSlot(int32 Slot, int32 StepsAfter)
	{
		for (int32 At = LatestSlot(Host); At != Slot; At += At < Slot ? 1 : -1)
		{
			Tap(At < Slot ? "Down" : "Up", StepsAfter);
		}
	}

	void FShellRun::Step(int32 Count)
	{
		for (int32 Left = Count; Left > 0; --Left)
		{
			++Done;
			Game->Step(Keys.Take(Host.Settings().Controls, Game->IsPlaying()));
			for (FTap& Tap : Taps)
			{
				if (--Tap.StepsLeft == 0)
				{
					Keys.Release(Tap.Key);
				}
			}
			std::erase_if(Taps, [](const FTap& Tap) { return Tap.StepsLeft == 0; });
		}
	}

	void FShellRun::PressShortly(std::string_view Key)
	{
		constexpr int32 StepsHeld = 5;
		Keys.Press(Key);
		Taps.push_back({std::string(Key), StepsHeld});
	}

	void FShellRun::Tap(std::string_view Key, int32 StepsAfter)
	{
		PressShortly(Key);
		Step(StepsAfter);
	}

	void FShellRun::Click(FPointerPlace Place, int32 StepsAfter)
	{
		PointAt(Place);
		Step();
		Tap("LeftMouseButton", StepsAfter);
	}

	void FShellRun::TapOn(int32 Controller, std::string_view Button, int32 StepsAfter)
	{
		constexpr int32 HeldFor = 3;
		Press(Button, Controller);
		Step(HeldFor);
		Release(Button, Controller);
		Step(StepsAfter);
	}

	void FShellRun::Type(std::string_view Text)
	{
		for (const char Letter : Text)
		{
			Keys.Type(Letter);
		}
	}

	void FShellRun::Play(std::string_view Script, int32 Steps, int32 Every, const std::function<void(int32)>& Look)
	{
		const int32 First = Done;
		const auto GoTo = [&](int32 At)
		{
			while (Done - First < At)
			{
				Step();
				if (Every > 0 && (Done - First) % Every == 0)
				{
					Look(Done - First);
				}
			}
		};
		while (!Script.empty())
		{
			const std::size_t End = std::min(Script.find(' '), Script.size());
			std::string_view Part = Script.substr(0, End);
			Script.remove_prefix(std::min(End + 1, Script.size()));
			int32 At = 0;
			const std::size_t Colon = Part.find(':');
			std::from_chars(Part.data(), Part.data() + Colon, At);
			Part.remove_prefix(Colon + 1);
			GoTo(At);
			const std::string_view Rest = Part.substr(1);
			if (Part.starts_with('+'))
			{
				Press(Rest);
			}
			else if (Part.starts_with('-'))
			{
				Release(Rest);
			}
			else if (Part.starts_with('\''))
			{
				Type(Rest);
			}
			else
			{
				PressShortly(Part);
			}
		}
		GoTo(Steps);
	}

	std::vector<int32> FShellRun::CameraHeights() const
	{
		std::vector<int32> Heights;
		std::ranges::transform(Game->Latest().Layers, std::back_inserter(Heights), &FFrameLayer::Y);
		return Heights;
	}

	FRaster FShellRun::Picture()
	{
		Game->Prepare(1);
		const FFrame& Frame = Game->Latest();
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1, Game->Sheet(), {1, 1});
		FRaster Raster{Frame.Width, Frame.Height, std::vector<uint8>(static_cast<std::size_t>(Frame.Width * Frame.Height))};
		DrawQuads(Layout.AllQuads(), Game->Sheet(), Raster);
		return Raster;
	}

	FColourRaster FShellRun::OnDisplay()
	{
		Game->Prepare(1);
		FFrameLayout Layout;
		Layout.LayOut(Game->Latest(), nullptr, 1, Game->Sheet(), Game->Scale());
		FColourRaster Raster;
		DrawFrame(Layout, Game->Latest(), Game->Sheet(), Game->Scale(), Raster);
		return Raster;
	}

	int32 FShellRun::Loudness(int32 Seconds)
	{
		std::vector<int16> Heard(static_cast<std::size_t>(Seconds) * 2 * IGameShell::SoundRate);
		Game->RenderSound(Heard);
		const auto [Least, Most] = std::ranges::minmax(Heard);
		return std::max(-int32{Least}, int32{Most});
	}

	double FShellRun::Brightness()
	{
		const FRaster Raster = Picture();
		const FColourSet& Colours = Game->Latest().Colours.front();
		const auto Seen = std::ranges::count_if(Raster.Numbers, [&](uint8 Number) { return Colours[Number] != FColour{}; });
		return static_cast<double>(Seen) / static_cast<double>(Raster.Numbers.size());
	}
}
