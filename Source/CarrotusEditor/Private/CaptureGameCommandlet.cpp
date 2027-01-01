#include "CaptureGameCommandlet.h"

#include "Audio.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericApplication.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "PlayedGame.h"
#include "Shell/GameRunSubsystem.h"
#include "Shell/KeyScript.h"

DEFINE_LOG_CATEGORY_STATIC(LogCaptureGame, Log, All);

namespace
{
	/** What is heard while the pictures pass, asked of the game as fast as they do. */
	class FHeardSound
	{
	public:
		/** Up to a time of the game, kept from the first picture taken on. */
		void ListenTo(Carrotus::IGameShell& Game, double Seconds, bool bKept)
		{
			constexpr int32 Sides = 2;
			const int64 Wanted = FMath::RoundToInt64(Seconds * Carrotus::IGameShell::SoundRate);
			TArray<int16> Heard;
			Heard.SetNumZeroed(static_cast<int32>(Wanted - Frames) * Sides);
			Game.RenderSound(std::span(Heard.GetData(), Heard.Num()));
			Frames = Wanted;
			if (bKept)
			{
				Kept.Append(Heard);
			}
		}

		bool Save(const FString& Path) const
		{
			TArray<uint8> File;
			SerializeWaveFile(File, reinterpret_cast<const uint8*>(Kept.GetData()), Kept.Num() * sizeof(int16), 2, Carrotus::IGameShell::SoundRate);
			return FFileHelper::SaveArrayToFile(File, *Path);
		}

	private:
		int64 Frames = 0;
		TArray<int16> Kept;
	};

	/** The keys a script presses; nothing for a text that is none, or that names keys the engine does not have. */
	std::optional<Carrotus::FKeyScript> ReadScript(const FString& Text)
	{
		std::optional<Carrotus::FKeyScript> Script = Carrotus::FKeyScript::Parse(TCHAR_TO_UTF8(*Text));
		if (Script)
		{
			for (const Carrotus::FKeyScript::FPress& Press : Script->All())
			{
				if (!Press.Key.empty() && !EKeys::GetKeyDetails(FKey(UTF8_TO_TCHAR(Press.Key.c_str()))).IsValid())
				{
					return std::nullopt;
				}
			}
		}
		return Script;
	}

	void Follow(FPlayedGame& Game, const Carrotus::FKeyScript::FPress& Press)
	{
		if (!Press.Typed.empty())
		{
			Game.Type(UTF8_TO_TCHAR(Press.Typed.c_str()));
			return;
		}
		if (Press.Key.empty())
		{
			Game.Run().PointAt(Press.Place);
			return;
		}
		const FKey Key(UTF8_TO_TCHAR(Press.Key.c_str()));
		Press.bDown ? Game.Press(Key, Press.Controller) : Game.Release(Key, Press.Controller);
	}

	/** How long the card takes for the pictures. Others may use it meanwhile, so each is timed several times, and the shortest counts. */
	class FCardTimes
	{
	public:
		void Add(FPlayedGame& Game, int32 Frame)
		{
			constexpr int32 Tries = 12;
			constexpr int32 Draws = 10;
			double Taken = Game.TimeOnCard(Draws);
			for (int32 Try = 1; Try < Tries; ++Try)
			{
				Taken = FMath::Min(Taken, Game.TimeOnCard(Draws));
			}
			Sum += Taken;
			++Count;
			if (Taken > Most)
			{
				Most = Taken;
				Longest = Frame;
			}
		}

		void Tell() const
		{
			if (Count > 0)
			{
				UE_LOG(LogCaptureGame, Display, TEXT("The card takes %.2f ms a picture, at most %.2f for frame %d"), Sum / Count, Most, Longest);
			}
		}

	private:
		double Sum = 0.0;
		double Most = 0.0;
		int32 Count = 0;
		int32 Longest = 0;
	};
}

UCaptureGameCommandlet::UCaptureGameCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UCaptureGameCommandlet::Main(const FString& Params)
{
	FString Out, Keys, Written, Level, Saves, Mods;
	FString Size = TEXT("1920x1080");
	float From = 0.0f, Seconds = 0.0f;
	int32 Fps = 60, Controllers = 0;
	FParse::Value(*Params, TEXT("Keys="), Keys, false);
	FParse::Value(*Params, TEXT("Settings="), Written, false);
	FParse::Value(*Params, TEXT("Level="), Level, false);
	FParse::Value(*Params, TEXT("Saves="), Saves);
	FParse::Value(*Params, TEXT("Mods="), Mods);
	FParse::Value(*Params, TEXT("Size="), Size);
	FParse::Value(*Params, TEXT("From="), From);
	FParse::Value(*Params, TEXT("Seconds="), Seconds);
	FParse::Value(*Params, TEXT("Fps="), Fps);
	FParse::Value(*Params, TEXT("Controllers="), Controllers);
	const bool bTimed = FParse::Param(*Params, TEXT("Timed"));
	FString Width, Height, Named;
	FParse::Value(*Params, TEXT("Game="), Named);
	const Carrotus::FEdition* const Edition = Named.IsEmpty() ? &Carrotus::EditionOf(Carrotus::EEdition::Jazz1) : Carrotus::FindEdition(TCHAR_TO_UTF8(*Named));
	std::optional<Carrotus::FKeyScript> Script = ReadScript(Keys);
	if (!FParse::Value(*Params, TEXT("Out="), Out) || !Size.Split(TEXT("x"), &Width, &Height) || !Script || Edition == nullptr || Fps <= 0)
	{
		UE_LOG(LogCaptureGame, Error, TEXT("-Out=folder [-Seconds=s] [-From=s] [-Fps=f] [-Size=WxH] [-Game=key] [-Level=world,level or file] [-Keys=ms:Key,ms:+Key,ms:-Key,ms:'TEXT] [-Settings=key=value;key=value] [-Saves=folder] [-Mods=folder] [-Controllers=n] [-Timed]"));
		return 1;
	}
	Written.ReplaceInline(TEXT(";"), TEXT("\n"));
	if (!FSlateApplication::IsInitialized())
	{
		// A commandlet has no windows, but a viewport's client asks for the application that would hold them.
		FSlateApplication::Create(MakeShared<GenericApplication>(nullptr));
	}
	FPlayedGame Game(FIntPoint(FCString::Atoi(*Width), FCString::Atoi(*Height)), Carrotus::ReadPlayerSettings(TCHAR_TO_UTF8(*Written)));
	Game.TakeSaves(Saves);
	Game.TakeMods(Mods);
	Game.Connect(Controllers);
	if (Level.IsEmpty() ? !Game.Begin(Edition->Id) : !Game.BeginLevel(Level, Named.IsEmpty() ? TOptional<Carrotus::EEdition>() : Edition->Id))
	{
		UE_LOG(LogCaptureGame, Error, TEXT("Nothing to play: %s"), *Game.Run().Problem());
		return 1;
	}
	// The picture takes the window's width when it is first drawn.
	Game.Draw();
	const int32 First = FMath::RoundToInt32(From * Fps), Last = First + FMath::RoundToInt32(Seconds * Fps);
	FHeardSound Sound;
	FCardTimes Times;
	for (int32 Frame = 0; Frame <= Last && Game.Run().IsRunning(); ++Frame)
	{
		if (Frame >= First && !Game.SavePng(FPaths::Combine(Out, FString::Printf(TEXT("frame-%05d.png"), Frame - First))))
		{
			UE_LOG(LogCaptureGame, Error, TEXT("Nothing could be written in %s"), *Out);
			return 1;
		}
		if (Frame >= First && bTimed)
		{
			Times.Add(Game, Frame - First);
		}
		for (const Carrotus::FKeyScript::FPress& Press : Script->TakeDue(static_cast<double>(Frame) / Fps))
		{
			Follow(Game, Press);
		}
		Game.Run().Advance(1.0 / Fps);
		if (Game.Run().IsRunning())
		{
			Sound.ListenTo(*Game.Run().Playing(), static_cast<double>(Frame + 1) / Fps, Frame >= First);
		}
	}
	if (!Game.Run().IsRunning() || !Sound.Save(FPaths::Combine(Out, TEXT("sound.wav"))))
	{
		UE_LOG(LogCaptureGame, Error, TEXT("Not all of it was captured: %s"), *Game.Run().Problem());
		return 1;
	}
	Times.Tell();
	UE_LOG(LogCaptureGame, Display, TEXT("%d frames in %s"), Last - First + 1, *Out);
	return 0;
}
