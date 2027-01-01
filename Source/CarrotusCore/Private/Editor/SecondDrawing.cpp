#include "Editor/Drawing.h"
#include "Episodes/SecondLevel.h"

#include <algorithm>
#include <array>

namespace Carrotus::Editor
{
	using Jazz2::FLayer;
	using Jazz2::FLevelFile;

	FDrawing Draw(const FLevelFile& Level, const Episodes::FLevelHead& Head)
	{
		constexpr int32 InGroup = static_cast<int32>(std::tuple_size_v<Jazz2::FTileGroup>);
		FDrawing Drawing;
		Drawing.Play = Jazz2::PlayLayer;
		for (const FLayer& Has : Level.Layers)
		{
			const auto Is = [&Has](uint32 Flags) { return (Has.Flags & Flags) == Flags; };
			FTileLayer& Layer = Drawing.Layers.emplace_back();
			Layer.Width = Has.Width;
			Layer.Height = Has.Height;
			Layer.Across = Has.GroupsAcross() * InGroup;
			Layer.Tiles = Has.bHasTiles ? Episodes::TilesOf(Level, Has) : std::vector<uint32>();
			Layer.SpeedX = Has.SpeedX;
			Layer.SpeedY = Has.SpeedY;
			Layer.bMovesX = Has.OwnSpeedX != 0;
			Layer.bMovesY = Has.OwnSpeedY != 0;
			Layer.bRepeatsX = Is(FLayer::RepeatsX);
			Layer.bRepeatsY = Is(FLayer::RepeatsY);
			Layer.bEndsWithView = Is(FLayer::LimitsView) && !Layer.bRepeatsY;
		}
		Drawing.Things = Level.Events;
		FLevelSettings& Settings = Drawing.Settings;
		Settings.Head = Head;
		Settings.Music = Level.Music;
		Settings.Light = Level.StartLight;
		Settings.LeastLight = Level.LeastLight;
		Settings.Texts.assign(Level.Help.begin(), Level.Help.end());
		return Drawing;
	}

	void PutInto(FLevelFile& Level, const FDrawing& Drawing)
	{
		std::array<std::vector<uint32>, Jazz2::LayerCount> Tiles;
		for (std::size_t Index = 0; Index < Tiles.size(); ++Index)
		{
			FLayer& Layer = Level.Layers[Index];
			const FTileLayer& Drawn = Drawing.Layers[Index];
			if (Drawn.IsThere() && (!Layer.bHasTiles || Layer.Width != Drawn.Width || Layer.Height != Drawn.Height))
			{
				Layer.bHasTiles = true;
				Episodes::Resize(Level, static_cast<int32>(Index), Drawn.Width, Drawn.Height);
			}
			Tiles[Index] = Drawn.Tiles;
		}
		Episodes::SetTiles(Level, Tiles);
		Level.Events = Drawing.Things;
		const FLevelSettings& Settings = Drawing.Settings;
		Level.Music = Settings.Music;
		Level.StartLight = static_cast<uint8>(Settings.Light);
		Level.LeastLight = static_cast<uint8>(Settings.LeastLight);
		std::ranges::copy(Settings.Texts, Level.Help.begin());
	}
}
