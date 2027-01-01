#include "Shell/PlayerFolders.h"

#include "Foundation/WholeFiles.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformProperties.h"
#include "Misc/CommandLine.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Settings/PlayerProfile.h"
#include "CarrotusLog.h"

#if PLATFORM_ANDROID
#include <sys/stat.h>
#elif PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#elif PLATFORM_LINUX
#include <fstream>
#include <iterator>
#include <string>
#endif

namespace
{
	void LogProfile(bool bIsFault, const std::string& Line)
	{
		if (bIsFault)
		{
			UE_LOG(LogCarrotus, Warning, TEXT("%s"), UTF8_TO_TCHAR(Line.c_str()));
		}
		else
		{
			UE_LOG(LogCarrotus, Display, TEXT("%s"), UTF8_TO_TCHAR(Line.c_str()));
		}
	}

	Carrotus::FPlayerProfile FindProfile()
	{
#if PLATFORM_ANDROID
		const std::filesystem::path Folder = ToPath(FPlatformMisc::GamePersistentDownloadDir());
		return {Folder / "Settings", Folder / "Saves"};
#else
		// The engine's own switch for another user folder.
		FString Given;
		if (FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Given))
		{
			const std::filesystem::path Folder = ToPath(FPaths::ConvertRelativePathToFull(Given));
			return {Folder, Folder / "Saves"};
		}
#if PLATFORM_WINDOWS
		const std::filesystem::path Base = ToPath(FPlatformProcess::UserSettingsDir());
#else
		const std::filesystem::path Base = ToPath(FPlatformProcess::UserHomeDir());
#endif
		// The editor only looks, and uses the player's files where they lie.
		if (!FPlatformProperties::RequiresCookedData())
		{
			return Carrotus::UserProfile(Base);
		}
#if PLATFORM_WINDOWS || PLATFORM_LINUX
		// A package has the program in Carrotus/Binaries/<platform>. The engine cannot say yet where its own folders are.
		const FString Package = FPaths::ConvertRelativePathToFull(FString(FPlatformProcess::BaseDir()) / TEXT("../../.."));
		return Carrotus::ProfileOfProgram(ToPath(Package), Base, LogProfile);
#else
		return Carrotus::MovedUserProfile(Base, LogProfile);
#endif
#endif
	}

	const Carrotus::FPlayerProfile& Profile()
	{
		static const Carrotus::FPlayerProfile Found = FindProfile();
		return Found;
	}

#if (PLATFORM_WINDOWS || PLATFORM_LINUX) && !WITH_EDITOR
	/** What the program was started with, which the engine has not read yet. */
	FString Arguments()
	{
#if PLATFORM_WINDOWS
		return FCommandLine::RemoveExeName(::GetCommandLineW());
#else
		std::ifstream File("/proc/self/cmdline", std::ios::binary);
		const std::string All{std::istreambuf_iterator<char>(File), std::istreambuf_iterator<char>()};
		FString Line;
		// Each ends with a zero, and the first is the program.
		for (std::size_t From = All.find('\0') + 1; From != 0 && From < All.size(); From = All.find('\0', From) + 1)
		{
			const FString Argument = UTF8_TO_TCHAR(All.c_str() + From);
			FString Name, Value;
			const bool bHasSpace = Argument.Contains(TEXT(" "));
			Line += bHasSpace && Argument.Split(TEXT("="), &Name, &Value) ? FString::Printf(TEXT(" %s=\"%s\""), *Name, *Value) : TEXT(" ") + Argument;
		}
		return Line;
#endif
	}

	/** The engine keeps its logs and crash reports with the profile, wherever that is. */
	void TellTheEngine()
	{
		// It takes its arguments later, and then these again.
		const FString Line = Arguments();
		FCommandLine::Set(*Line);
		if (!Profile().bIsPortable)
		{
			return;
		}
		// It looks for a folder there the first time it needs one, and goes by that from then on.
		FCommandLine::Set(*FString::Printf(TEXT("%s -UserDir=\"%s\""), *Line, *PlayerSettingsFolder()));
		(void)FPaths::ProjectUserDir();
		FCommandLine::Set(*Line);
	}

	// Before the engine has asked for any folder of its own or opened a file.
	FDelayedAutoRegisterHelper BeforeAnyFile(EDelayedRegisterRunPhase::StartOfEnginePreInit, [] { TellTheEngine(); });
#endif
}

FString PlayerSettingsFolder()
{
	return ToText(Profile().Settings);
}

FString PlayerModsFolder()
{
	return ToText(Profile().Saves.parent_path());
}

FString PlayerSavesFolder()
{
	return ToText(Profile().Saves);
}

void MakePlayerFolder(const FString& Folder)
{
	IFileManager::Get().MakeDirectory(*Folder, true);
#if PLATFORM_ANDROID
	// adb's shell, in the shared storage's group, is refused a file in a folder of the app's own otherwise.
	chmod(TCHAR_TO_UTF8(*Folder), S_IRWXU | S_IRWXG | S_ISGID);
#endif
}

std::filesystem::path ToPath(const FString& Path)
{
	const auto Utf8 = StringCast<UTF8CHAR>(*Path);
	return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(Utf8.Get()), Utf8.Length()));
}

FString ToText(const std::filesystem::path& Path)
{
	const std::u8string Utf8 = Path.generic_u8string();
	return FString(Utf8.size(), reinterpret_cast<const UTF8CHAR*>(Utf8.data()));
}

bool WriteFileWhole(const FString& Path, std::span<const uint8> Bytes)
{
	if (const std::optional<Carrotus::FError> Failed = Carrotus::ReplaceWholeFile(ToPath(Path), Bytes))
	{
		UE_LOG(LogCarrotus, Error, TEXT("%s cannot be written: %s"), *Path, UTF8_TO_TCHAR(Failed->Message.c_str()));
		return false;
	}
	return true;
}
