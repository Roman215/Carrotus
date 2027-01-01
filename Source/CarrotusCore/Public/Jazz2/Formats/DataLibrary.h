#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The file of odds and ends: palettes, tables, pictures and recordings, each under a name. */
	class FDataLibrary
	{
	public:
		CARROTUSCORE_API static TResult<FDataLibrary> Open(std::vector<uint8> Bytes);

		/** All names, in the file's order. */
		CARROTUSCORE_API std::vector<std::string> Names() const;
		/** What stands under a name, in letters of any case. */
		CARROTUSCORE_API TResult<std::vector<uint8>> Read(std::string_view Name) const;
		/** From now on a name stands for these bytes. */
		void Replace(std::string_view Name, std::vector<uint8> InBytes);

	private:
		struct FEntry
		{
			std::string Name;
			std::size_t Offset = 0;
			uint32 Checksum = 0;
			uint32 PackedSize = 0;
			uint32 Size = 0;
		};

		std::vector<uint8> Bytes;
		std::vector<FEntry> Entries;
		/** By their names in small letters. */
		std::map<std::string, std::vector<uint8>> Replaced;
	};

	/** A picture that fills the screen, in colours of its own. */
	struct FScreenPicture
	{
		int32 Width = 0;
		int32 Height = 0;
		FColourSet Colours{};
		std::vector<uint8> Pixels;
	};

	CARROTUSCORE_API TResult<FColourSet> ReadColours(const FDataLibrary& Library, std::string_view Name);
	CARROTUSCORE_API TResult<FScreenPicture> ReadPicture(const FDataLibrary& Library, std::string_view Name);
}
