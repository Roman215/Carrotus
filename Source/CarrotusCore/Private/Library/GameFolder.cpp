#include "Library/GameFolder.h"

#include "Foundation/WholeFiles.h"
#include "Mods/ModFiles.h"

#include <algorithm>
#include <optional>
#include <system_error>
#include <utility>

namespace Carrotus
{
	namespace
	{
		std::string Lower(std::string_view Text)
		{
			std::string Lowered(Text);
			std::transform(Lowered.begin(), Lowered.end(), Lowered.begin(),
				[](char Letter) { return Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter - 'A' + 'a') : Letter; });
			return Lowered;
		}
	}

	FGameFolder::FGameFolder(const std::filesystem::path& InPath, std::shared_ptr<const Mods::FModFiles> InMods) : Folder(InPath), InPlace(std::move(InMods))
	{
		std::error_code Error;
		for (std::filesystem::directory_iterator It(Folder, std::filesystem::directory_options::skip_permission_denied, Error), End;
			 !Error && It != End; It.increment(Error))
		{
			std::error_code Unreadable;
			if (It->is_regular_file(Unreadable))
			{
				// UTF-8, since a name outside the system's own code page has no other narrow form.
				const std::u8string Name = It->path().filename().u8string();
				Files.emplace(Lower(std::string_view(reinterpret_cast<const char*>(Name.data()), Name.size())), It->path());
			}
		}
		if (InPlace == nullptr)
		{
			return;
		}
		for (const std::string& Name : InPlace->NamesUnder(Mods::Folder::Files))
		{
			const std::string_view File = std::string_view(Name).substr(Mods::Folder::Files.size() + 1);
			// One in a folder of its own is no file of the game's.
			if (File.find('/') == std::string_view::npos)
			{
				Files.insert_or_assign(std::string(File), InPlace->For(Name).back().Path);
			}
		}
	}

	bool FGameFolder::Has(std::string_view Name) const { return Files.contains(Lower(Name)); }

	std::filesystem::path FGameFolder::Find(std::string_view Name) const
	{
		const auto Found = Files.find(Lower(Name));
		return Found == Files.end() ? std::filesystem::path() : Found->second;
	}

	TResult<std::vector<uint8>> FGameFolder::Read(std::string_view Name) const
	{
		const std::filesystem::path Path = Find(Name);
		TResult<std::optional<std::vector<uint8>>> Bytes = Path.empty() ? std::optional<std::vector<uint8>>() : ReadWholeFile(Path);
		if (!Bytes)
		{
			return Bytes.Error();
		}
		if (!*Bytes)
		{
			return MakeError("missing game file: " + std::string(Name));
		}
		return std::move(**Bytes);
	}

	std::vector<std::string> FGameFolder::Names(std::string_view Ending) const
	{
		const std::string Wanted = Lower(Ending);
		std::vector<std::string> Found;
		for (const auto& [Name, Path] : Files)
		{
			if (Name.ends_with(Wanted))
			{
				Found.push_back(Name);
			}
		}
		return Found;
	}
}
