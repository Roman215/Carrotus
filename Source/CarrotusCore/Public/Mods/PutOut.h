#pragma once

#include "Foundation/Result.h"
#include "Mods/PartsWork.h"

#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <string>

namespace Carrotus
{
	struct FInstalledEdition;
}

namespace Carrotus::Mods
{
	/** All that files can stand in for in either game. */
	CARROTUSCORE_API std::vector<FContentPart> ContentOf(const FInstalledEdition& Installed);

	/** Writes files from several threads, and remembers what went wrong first. */
	class FFilesOut
	{
	public:
		explicit FFilesOut(std::filesystem::path InFolder) : Folder(std::move(InFolder)) {}

		/** A file at a path within the folder, with `/` between its parts. */
		void Write(std::string_view Path, std::span<const uint8> Bytes);
		/** The same, unless one is there: somebody may have worked on it. */
		void WriteNew(std::string_view Path, const std::function<std::vector<uint8>()>& Make);

		std::size_t Written() const { return Count; }
		std::optional<FError> Failure() const;

	private:
		std::filesystem::path PathOf(std::string_view Path) const;

		const std::filesystem::path Folder;
		std::atomic<std::size_t> Count{0};
		mutable std::mutex Lock;
		std::optional<FError> Failed;
	};

	/** Puts content out into a folder, with a list of what the sheets hold. What is there already stays. */
	class FPutOut
	{
	public:
		/** All of a game's, with a few words on what to do with it. */
		CARROTUSCORE_API FPutOut(const FInstalledEdition& Installed, const std::filesystem::path& Folder);
		/** Any, and a file that is written last. */
		CARROTUSCORE_API FPutOut(std::function<std::vector<FContentPart>()> Content, const std::filesystem::path& Folder, FContentFile InLast);

		const FPartsWork& Work() const { return Parts; }
		void Finish() { Parts.Finish(); }
		std::optional<FError> Failure() const { return Files.Failure(); }
		std::size_t Written() const { return Files.Written(); }

	private:
		void Take(const FContent& Content);
		void WriteLists();

		FFilesOut Files;
		const FContentFile Last;
		/** By their names. */
		std::map<std::string, std::string> Sheets;
		std::mutex SheetsLock;
		FPartsWork Parts;
	};
}
