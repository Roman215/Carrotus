#pragma once

#include "Editor/Desk.h"

namespace Carrotus::Editor
{
	struct FLevelSketch
	{
		/** So many colours at the most. */
		static constexpr std::size_t MostColours = 64;

		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Pixels;
		std::vector<FColour> Colours;
	};

	/** Paints levels as they are seen from far away: tiles alone, of each its colours' middle. */
	class FLevelSketcher
	{
	public:
		static constexpr int32 Width = 144;
		static constexpr int32 Height = 48;

		/** No larger than that, and in its level's shape; nothing for a level that cannot be read. */
		std::optional<FLevelSketch> Paint(FDesk& Desk, const IShellHost& Host, const std::string& Level);

	private:
		/** What a quarter of a tile is from far away: its colour, and how many of 256 parts of it are there. */
		struct FFar
		{
			FColour Colour{};
			int32 Parts = 0;
		};
		struct FSet
		{
			/** The upper left quarter, the upper right one and those below, tile after tile. */
			std::vector<FFar> Quarters;
			/** The first game's, down the level. */
			FColourSet Sky{};
		};
		const FSet* SetFor(const FGameFolder& Folder, const Episodes::FGameLevel& Model, const std::variant<FModelLevel::FFirst, FModelLevel::FSecond>& Level);

		/** By their tiles' files. */
		std::map<std::string, FSet> Sets;
	};
}
