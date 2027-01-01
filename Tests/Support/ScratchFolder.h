#pragma once

#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace Carrotus::Tests
{
	/** A fresh, empty folder under the system's temporary folder, removed when the test ends. */
	struct FScratchFolder
	{
		std::filesystem::path Path;

		explicit FScratchFolder(const std::string& Name) : Path(std::filesystem::temp_directory_path() / ("CarrotusTests-" + Name))
		{
			std::filesystem::remove_all(Path);
			std::filesystem::create_directories(Path);
		}

		~FScratchFolder()
		{
			std::error_code Ignored;
			std::filesystem::remove_all(Path, Ignored);
		}

		FScratchFolder(const FScratchFolder&) = delete;
		FScratchFolder& operator=(const FScratchFolder&) = delete;

		/** A file of these bytes, its folders made first. */
		void Write(const std::filesystem::path& File, std::string_view Bytes) const
		{
			std::filesystem::create_directories((Path / File).parent_path());
			std::ofstream(Path / File, std::ios::binary) << Bytes;
		}

		/** What a file holds; nothing where there is none. */
		std::optional<std::string> Read(const std::filesystem::path& File) const
		{
			std::ifstream Stream(Path / File, std::ios::binary);
			return Stream ? std::optional(std::string(std::istreambuf_iterator<char>(Stream), {})) : std::nullopt;
		}
	};
}
