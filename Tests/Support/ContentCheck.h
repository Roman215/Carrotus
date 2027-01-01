#pragma once

#include "Mods/Content.h"
#include "Mods/ModFiles.h"

#include <catch_amalgamated.hpp>

#include <set>
#include <string>
#include <vector>

namespace Carrotus::Tests
{
	/** How much a game's content is. */
	struct FContentCount
	{
		std::size_t Pictures = 0;
		std::size_t Palettes = 0;
		std::size_t Others = 0;
	};

	/** That every picture and palette comes back from its file as it was, number for number, and that no two files are found by one name. */
	inline FContentCount CheckContent(const std::vector<Mods::FContentPart>& Parts)
	{
		FContentCount Count;
		std::set<std::string> Names;
		const auto IsNew = [&Names](std::string_view Folder, const std::string& Name) { return Names.insert(Mods::FModFiles::Key(std::string(Folder) + "/" + Name)).second; };
		for (const Mods::FContentPart& Read : Parts)
		{
			const Mods::FContent Content = Read();
			for (const Mods::FGamePicture& Picture : Content.Pictures)
			{
				INFO(Picture.Name);
				Mods::FGamePicture Back = Picture;
				REQUIRE(!Mods::LayOver(Back, Mods::WriteFile(Picture), false));
				REQUIRE(Back.Pixels == Picture.Pixels);
				REQUIRE(IsNew(Mods::Folder::Pictures, Picture.Name));
			}
			for (const Mods::FGamePalette& Palette : Content.Palettes)
			{
				INFO(Palette.Name);
				const FColourSet Own = *Palette.Colours;
				const std::vector<uint8> File = Mods::WriteFile(Palette);
				Palette.Colours->fill({});
				REQUIRE(!Mods::LayOver(Palette, File));
				REQUIRE(*Palette.Colours == Own);
				REQUIRE(IsNew(Mods::Folder::Palettes, Palette.Name));
			}
			for (const Mods::FContentFile& File : Content.Others)
			{
				INFO(File.Path);
				REQUIRE(!File.Bytes.empty());
				REQUIRE(Names.insert(Mods::FModFiles::Key(File.Path.substr(0, File.Path.rfind('.')))).second);
			}
			Count.Pictures += Content.Pictures.size();
			Count.Palettes += Content.Palettes.size();
			Count.Others += Content.Others.size();
		}
		return Count;
	}
}
