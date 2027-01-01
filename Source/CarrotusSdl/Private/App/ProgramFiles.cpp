#include "App/ProgramFiles.h"

#include "Kit/ProgramFolders.h"

#include <SDL3/SDL_platform_defines.h>

#include <optional>
#include <string_view>

namespace Carrotus::Sdl
{
	namespace
	{
		std::optional<std::filesystem::path> Given(std::string_view Option, int Count, const char* const* Arguments)
		{
			for (int Index = 1; Index < Count; ++Index)
			{
				if (const std::string_view Argument = Arguments[Index]; Argument.starts_with(Option))
				{
					const std::string_view Path = Argument.substr(Option.size());
					return std::filesystem::path(std::u8string(Path.begin(), Path.end()));
				}
			}
			return std::nullopt;
		}

		FPlayerProfile ProfileIn(const std::filesystem::path& Folder) { return {Folder, Folder / "Saves"}; }
	}

	FProgramFiles FProgramFiles::Of(int ArgumentCount, const char* const* Arguments)
	{
		const std::filesystem::path Program = SdlKit::ProgramFolder();
		FProgramFiles Files;
		Files.Games = Given("-Games=", ArgumentCount, Arguments).value_or(Program / "Games");
		if (const std::optional<std::filesystem::path> Profile = Given("-Profile=", ArgumentCount, Arguments))
		{
			Files.Profile = ProfileIn(*Profile);
			return Files;
		}
#if defined(SDL_PLATFORM_ANDROID)
		// The app has one folder, for all of its own.
		Files.Profile = ProfileIn(Program);
#else
		Files.Profile = ProfileOfProgram(Program, SdlKit::UserFolder(), [&Files](bool bIsFault, const std::string& Line) { Files.Told.push_back({bIsFault, Line}); });
#endif
		return Files;
	}
}
