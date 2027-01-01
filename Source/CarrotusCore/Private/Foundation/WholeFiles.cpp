#include "Foundation/WholeFiles.h"

#include "Foundation/PathText.h"

#include <cerrno>
#include <cstdio>
#include <fstream>
#include <string>
#include <system_error>

namespace Carrotus
{
	TResult<std::optional<std::vector<uint8>>> ReadWholeFile(const std::filesystem::path& Path)
	{
		std::error_code Error;
		if (!std::filesystem::exists(Path, Error))
		{
			return std::optional<std::vector<uint8>>();
		}
		// In one piece: letter by letter the largest of the games' files takes ten times as long.
		std::ifstream File(Path, std::ios::binary | std::ios::ate);
		const std::streamoff Size = File ? static_cast<std::streamoff>(File.tellg()) : -1;
		if (Size < 0)
		{
			return MakeError("the file " + PathText(Path) + " cannot be opened");
		}
		std::vector<uint8> Bytes(static_cast<std::size_t>(Size));
		File.seekg(0);
		if (!File.read(reinterpret_cast<char*>(Bytes.data()), Size))
		{
			return MakeError("the file " + PathText(Path) + " cannot be read");
		}
		return std::optional<std::vector<uint8>>(std::move(Bytes));
	}

	std::optional<FError> ReplaceWholeFile(const std::filesystem::path& Path, std::span<const uint8> Bytes)
	{
		std::error_code Error;
		std::filesystem::create_directories(Path.parent_path(), Error);
		if (Error)
		{
			return MakeError("the folder " + PathText(Path.parent_path()) + " cannot be made: " + Error.message());
		}
		std::filesystem::path Written = Path;
		Written += ".new";
		{
			std::ofstream File(Written, std::ios::binary | std::ios::trunc);
			File.write(reinterpret_cast<const char*>(Bytes.data()), static_cast<std::streamsize>(Bytes.size()));
			File.close();
			if (!File)
			{
				return MakeError("the file " + PathText(Written) + " cannot be written");
			}
		}
		// Renaming over the old file replaces it in one step on every platform.
		std::filesystem::rename(Written, Path, Error);
		if (Error)
		{
			return MakeError("the file " + PathText(Path) + " cannot be put in place: " + Error.message());
		}
		return std::nullopt;
	}

	TResult<bool> PutNewFile(const std::filesystem::path& Prepared, const std::filesystem::path& Path)
	{
		std::error_code Error;
#if defined(_WIN32)
		// Unlike std::filesystem::rename, it replaces nothing.
		if (_wrename(Prepared.c_str(), Path.c_str()) == 0)
		{
			return true;
		}
		const std::error_code Failed(errno, std::generic_category());
#else
		std::filesystem::create_hard_link(Prepared, Path, Error);
		if (!Error)
		{
			std::filesystem::remove(Prepared, Error);
			return true;
		}
		const std::error_code Failed = Error;
#endif
		if (std::filesystem::exists(std::filesystem::symlink_status(Path, Error)))
		{
			return false;
		}
#if !defined(_WIN32)
		// A drive without hard links, as many sticks are.
		std::filesystem::rename(Prepared, Path, Error);
		if (!Error)
		{
			return true;
		}
#endif
		return MakeError("the file " + PathText(Path) + " cannot be put in place: " + Failed.message());
	}
}
