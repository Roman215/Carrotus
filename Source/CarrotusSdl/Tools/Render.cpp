// Plays the game without a window and saves what it draws and what is heard with it, for checking the frontend's drawing:
//
//   CarrotusSdlRender -Out=folder [-Seconds=s] [-From=s] [-Fps=f] [-Size=WxH] [-Game=key] [-Level=world,level or file] [-Keys=ms:Key,ms:+Key,ms:-Key,ms:'TEXT]
//       [-Settings=key=value;key=value] [-Saves=folder] [-Mods=folder] [-Games=folder] [-Controllers=n] [-Timed]
//       [-Version=n.n.n [-Newer=n.n.n]] [-Touch=cross or stick]
//
// All as the editor's CaptureGame commandlet has it, so that the two versions' pictures of a time can be compared: frame-00000.png and so on,
// and sound.wav. With -Timed it tells how long the card takes for the pictures. The titles show a version where one is given, and that a newer
// one is out; with -Touch the pad for fingers is drawn over the game.

#include "Foundation/PathText.h"
#include "Foundation/WholeFiles.h"
#include "Kit/Gpu/Gpu.h"
#include "Kit/Gpu/GpuTextures.h"
#include "Input/TouchPad.h"
#include "Kit/Gpu/PictureFile.h"
#include "Rendering/FrameRenderer.h"
#include "Rendering/TouchPadRenderer.h"
#include "Shell/GameProgram.h"
#include "Shell/GameRun.h"
#include "Shell/KeyScript.h"
#include "Shell/PlayersGames.h"
#include "Shell/UpdateCheck.h"
#include "Shell/WebPages.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Sdl;

namespace
{
	/** The web with one release in it. */
	class FToldWeb final : public IWebPages
	{
	public:
		explicit FToldWeb(std::string InVersion) : Version(std::move(InVersion)) {}

		uint32 Ask(const std::string&) override { return 1; }
		std::optional<FWebAnswer> TakeAnswer(uint32) override { return FWebAnswer{200, "{\"tag_name\": \"v" + Version + "\"}"}; }
		void Open(const std::string&) override {}

	private:
		const std::string Version;
	};

	/** A program with no window and nobody at it. */
	class FToolProgram final : public IGameProgram
	{
	public:
		FToolProgram(FPlayerSettings InSettings, FDisplaySize InSize, int32 InControllers) : Chosen(std::move(InSettings)), Size(InSize), Controllers(InControllers) {}

		void Tell(ETold What, const std::string& Line) override { std::fprintf(What == ETold::Note ? stdout : stderr, "%s\n", Line.c_str()); }
		const FPlayerSettings& Settings() const override { return Chosen; }
		void ChangeSettings(const FPlayerSettings& Settings) override { Chosen = Settings; }
		std::vector<FDisplaySize> WindowSizes() const override { return {}; }
		FDisplaySize WindowSize() const override { return Size; }
		bool CanShowFiles() const override { return false; }
		void ShowFile(const std::filesystem::path&) override {}
		bool HasController(int32 Number) const override { return Number < Controllers; }
		EControllerKind KindOfController(int32) const override { return EControllerKind::Xbox; }
		bool IsCapsLockOn() const override { return false; }
		FDay Today() const override
		{
			SDL_Time Now = 0;
			SDL_DateTime Date{};
			return SDL_GetCurrentTime(&Now) && SDL_TimeToDateTime(Now, &Date, true) ? FDay{Date.month, Date.day} : FDay{};
		}
		void Hear(IGameShell*) override {}
		bool IsTouched() const override { return bTouched; }
		FUpdateCheck* Updates() override { return Version ? &*Version : nullptr; }

		std::optional<FUpdateCheck> Version;
		bool bTouched = false;

	private:
		FPlayerSettings Chosen;
		FDisplaySize Size;
		int32 Controllers = 0;
	};

	/** What the program was started with: -Name=Value, or -Name alone. */
	class FArguments
	{
	public:
		FArguments(int Count, char** Texts)
		{
			for (int Each = 1; Each < Count; ++Each)
			{
				std::string_view Text = Texts[Each];
				Text.remove_prefix(std::min(Text.find_first_not_of('-'), Text.size()));
				const std::size_t End = std::min(Text.find('='), Text.size());
				Given[std::string(Text.substr(0, End))] = std::string(Text.substr(std::min(End + 1, Text.size())));
			}
		}

		bool Has(const std::string& Name) const { return Given.contains(Name); }
		std::string Text(const std::string& Name, const char* Usual = "") const
		{
			const auto Found = Given.find(Name);
			return Found != Given.end() ? Found->second : Usual;
		}
		double Number(const std::string& Name, double Usual) const { return Has(Name) ? std::strtod(Text(Name).c_str(), nullptr) : Usual; }
		std::filesystem::path Path(const std::string& Name) const
		{
			const std::string Written = Text(Name);
			return std::filesystem::path(std::u8string(Written.begin(), Written.end()));
		}

	private:
		std::map<std::string, std::string> Given;
	};

	std::optional<FDisplaySize> SizeOf(const std::string& Written)
	{
		const std::size_t At = Written.find('x');
		FDisplaySize Size;
		if (At != std::string::npos)
		{
			std::from_chars(Written.data(), Written.data() + At, Size.Width);
			std::from_chars(Written.data() + At + 1, Written.data() + Written.size(), Size.Height);
		}
		return Size.Width > 0 && Size.Height > 0 ? std::optional(Size) : std::nullopt;
	}

	void Follow(FHeldKeys& Keys, const FKeyScript::FPress& Press)
	{
		for (const char Letter : Press.Typed)
		{
			Keys.Type(Letter);
		}
		if (!Press.Key.empty())
		{
			Press.bDown ? Keys.Press(Press.Key, Press.Controller) : Keys.Release(Press.Key, Press.Controller);
		}
		else if (Press.Typed.empty())
		{
			Keys.PointAt(Press.Place);
		}
	}

	/** A sound in the way Windows keeps it. */
	bool SaveSound(const std::filesystem::path& File, const std::vector<int16>& Samples)
	{
		std::vector<uint8> Bytes;
		const auto Put = [&Bytes](uint32 Value, int32 Count)
		{
			for (int32 Byte = 0; Byte < Count; ++Byte)
			{
				Bytes.push_back(static_cast<uint8>(Value >> 8 * Byte));
			}
		};
		const auto Name = [&Bytes](std::string_view Text) { Bytes.insert(Bytes.end(), Text.begin(), Text.end()); };
		constexpr uint32 Rate = IGameShell::SoundRate, FrameBytes = 4;
		const uint32 DataBytes = static_cast<uint32>(Samples.size()) * 2;
		Name("RIFF");
		Put(36 + DataBytes, 4);
		Name("WAVEfmt ");
		Put(16, 4);
		Put(1, 2);
		Put(2, 2);
		Put(Rate, 4);
		Put(Rate * FrameBytes, 4);
		Put(FrameBytes, 2);
		Put(16, 2);
		Name("data");
		Put(DataBytes, 4);
		for (const int16 Sample : Samples)
		{
			Put(static_cast<uint16>(Sample), 2);
		}
		return !ReplaceWholeFile(File, Bytes);
	}

	/** Milliseconds the card and the program take for a picture together, the least of some tries: others may use the card meanwhile. */
	double TimeOf(SDL_GPUDevice* Device, SDL_GPUTexture* Target, const SdlKit::FDrawPicture& Draw)
	{
		constexpr int32 Tries = 12, Draws = 10;
		double Least = 1.0e9;
		for (int32 Try = 0; Try < Tries; ++Try)
		{
			const Uint64 From = SDL_GetTicksNS();
			SDL_GPUFence* Last = nullptr;
			for (int32 Each = 0; Each < Draws; ++Each)
			{
				SDL_GPUCommandBuffer* const Commands = SDL_AcquireGPUCommandBuffer(Device);
				Draw(Commands, Target);
				if (Each + 1 < Draws)
				{
					SDL_SubmitGPUCommandBuffer(Commands);
				}
				else
				{
					Last = SDL_SubmitGPUCommandBufferAndAcquireFence(Commands);
				}
			}
			SDL_WaitForGPUFences(Device, true, &Last, 1);
			SDL_ReleaseGPUFence(Device, Last);
			Least = std::min(Least, static_cast<double>(SDL_GetTicksNS() - From) / 1.0e6 / Draws);
		}
		return Least;
	}

	int Fail(const std::string& Why)
	{
		std::fprintf(stderr, "%s\n", Why.c_str());
		return 1;
	}
}

int main(int Count, char** Texts)
{
	const FArguments Given(Count, Texts);
	const std::optional<FDisplaySize> Size = SizeOf(Given.Text("Size", "1920x1080"));
	std::optional<FKeyScript> Script = FKeyScript::Parse(Given.Text("Keys"));
	const std::string Named = Given.Text("Game");
	const FEdition* const Edition = Named.empty() ? &EditionOf(EEdition::Jazz1) : FindEdition(Named);
	const int32 Fps = static_cast<int32>(Given.Number("Fps", 60.0));
	const std::filesystem::path Out = Given.Path("Out");
	if (Out.empty() || !Size || !Script || Edition == nullptr || Fps <= 0)
	{
		return Fail("The options are told at the top of Tools/Render.cpp; -Out=folder is needed.");
	}
	FGameStart Start;
	Start.Edition = Edition->Id;
	if (Given.Has("Level"))
	{
		const std::optional<FGameStart> InLevel = StartInLevel(Given.Text("Level"));
		if (!InLevel)
		{
			return Fail("There is no such level.");
		}
		Start = *InLevel;
		if (!Named.empty())
		{
			Start.PlayIn(Edition->Id);
		}
	}

	std::string Settings = Given.Text("Settings");
	std::ranges::replace(Settings, ';', '\n');
	FToolProgram Program(ReadPlayerSettings(Settings), *Size, static_cast<int32>(Given.Number("Controllers", 0.0)));
	FToldWeb Web(Given.Text("Newer"));
	if (Given.Has("Version"))
	{
		Program.Version.emplace(Given.Text("Version"), Given.Has("Newer") ? &Web : nullptr, [&Program](const std::string& Line) { Program.Tell(ETold::Note, Line); });
		Program.Version->Ask();
	}
	Program.bTouched = Given.Has("Touch");
	FPlayersGames Games(Program, Given.Has("Games") ? Given.Path("Games") : std::filesystem::path("Games"));
	const std::filesystem::path Saves = Out / "Saves";
	std::error_code Failed;
	std::filesystem::remove_all(Saves, Failed);
	std::filesystem::create_directories(Saves, Failed);
	if (Given.Has("Saves"))
	{
		std::filesystem::copy(Given.Path("Saves"), Saves, std::filesystem::copy_options::recursive, Failed);
	}
	if (Failed)
	{
		return Fail("Nothing can be written in " + PathText(Saves) + ".");
	}
	FGameRun Run(Program, Games, Saves, Given.Has("Mods") ? Given.Path("Mods") : Saves / "Nobody");
	if (!Games.Refresh() || !Run.Begin(Start))
	{
		return Fail("Nothing to play: " + Run.Problem());
	}

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		return Fail(SDL_GetError());
	}
	SDL_GPUDevice* const Device = SdlKit::CreateGpuDevice();
	std::unique_ptr<FFrameRenderer> Renderer = Device != nullptr ? FFrameRenderer::Create(Device, SdlKit::PictureFormat) : nullptr;
	std::unique_ptr<FTouchPadRenderer> TouchRenderer = Renderer ? FTouchPadRenderer::Create(Device, SdlKit::PictureFormat) : nullptr;
	if (!TouchRenderer)
	{
		return Fail(std::string("Nothing can be drawn: ") + SDL_GetError());
	}
	FTouchPad Touch;
	const auto Draw = [&](SDL_GPUCommandBuffer* Commands, SDL_GPUTexture* Target)
	{
		const FFrameShown Shown = Run.Show(*Size);
		const FDrawnInto Output{Target, Size->Width, Size->Height};
		Renderer->Draw(Commands, Shown, Run.Playing()->Scale(), Output);
		if (Program.bTouched)
		{
			const IGameShell& Now = *Run.Playing();
			Touch.Follow({static_cast<float>(Size->Width) / static_cast<float>(Size->Height), 1.0f, Now.IsPlaying(), Now.HasRun(), Given.Text("Touch") == "stick"});
			TouchRenderer->Draw(Commands, Touch, static_cast<float>(Program.Settings().Touch.Strength) / FTouchOptions::MostStrength, Output);
		}
	};
	SdlKit::FGpuTexture Timed;
	if (Given.Has("Timed"))
	{
		Timed = SdlKit::MakeTexture(Device, SdlKit::PictureFormat, Size->Width, Size->Height, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET);
	}

	// The picture takes the window's width when it is first drawn.
	Run.Show(*Size);
	const int32 First = static_cast<int32>(std::lround(Given.Number("From", 0.0) * Fps)), Last = First + static_cast<int32>(std::lround(Given.Number("Seconds", 0.0) * Fps));
	std::vector<int16> Heard;
	int64 HeardFrames = 0;
	int Result = 0;
	for (int32 Frame = 0; Frame <= Last && Run.IsRunning() && Result == 0; ++Frame)
	{
		if (Frame >= First)
		{
			char Name[32];
			std::snprintf(Name, sizeof(Name), "frame-%05d.png", Frame - First);
			if (!SdlKit::SavePicture(Device, Size->Width, Size->Height, Draw, PathText(Out / Name).c_str()))
			{
				Result = Fail(std::string("A picture was not saved: ") + SDL_GetError());
			}
			if (Timed)
			{
				std::printf("%s: %.3f ms\n", Name, TimeOf(Device, Timed.Get(), Draw));
			}
		}
		for (const FKeyScript::FPress& Press : Script->TakeDue(static_cast<double>(Frame) / Fps))
		{
			Follow(Run.PressedKeys(), Press);
		}
		Run.Advance(1.0 / Fps);
		if (Run.IsRunning())
		{
			// Asked for as fast as the pictures pass, and kept from the first one saved on.
			const int64 Wanted = std::llround(static_cast<double>(Frame + 1) / Fps * IGameShell::SoundRate);
			std::vector<int16> Samples(static_cast<std::size_t>(Wanted - HeardFrames) * 2);
			Run.Playing()->RenderSound(Samples);
			HeardFrames = Wanted;
			if (Frame >= First)
			{
				Heard.insert(Heard.end(), Samples.begin(), Samples.end());
			}
		}
	}
	if (Result == 0 && (!Run.IsRunning() || !SaveSound(Out / "sound.wav", Heard)))
	{
		Result = Fail("Not all of it was captured: " + Run.Problem());
	}
	if (Result == 0)
	{
		std::printf("%d frames in %s, of pictures on a sheet %d high\n", Last - First + 1, PathText(Out).c_str(), Run.Playing()->Sheet().Height());
	}
	TouchRenderer.reset();
	Renderer.reset();
	Timed = {};
	SDL_DestroyGPUDevice(Device);
	SDL_Quit();
	return Result;
}
