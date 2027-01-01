#include "Episodes/SecondLevel.h"

#include "CellWords.h"
#include "EventWords.h"

#include <algorithm>
#include <format>
#include <map>

namespace Carrotus::Episodes
{
	namespace
	{
		using namespace Jazz2;

		constexpr std::string_view EventsSection = "events";
		constexpr std::string_view MusicLine = "music";
		constexpr std::string_view LightLine = "light";
		constexpr std::string_view LeastLightLine = "least light";
		constexpr uint32 KnownBits = TileWord::NumberMask | TileWord::Flipped;

		using FTiles = std::array<std::vector<uint32>, LayerCount>;

		std::string NameOfLayer(int32 Layer) { return "layer " + std::to_string(Layer + 1); }
		std::string SizeLine(int32 Layer) { return NameOfLayer(Layer) + " size"; }
		std::string TextLine(std::size_t Number) { return "text " + std::to_string(Number); }

		/** `12`, `12f` for one with left and right swapped, `a3` for the level's third animated tile, counted from 0. */
		FCellWords TileWords(int32 FirstAnimated)
		{
			constexpr char Swapped = 'f';
			constexpr char Animated = 'a';
			const auto First = static_cast<uint32>(FirstAnimated);
			return {[First](uint32 Cell) {
						if ((Cell & ~KnownBits) != 0)
						{
							return std::format("{}{:x}", RawSign, Cell);
						}
						const uint32 Number = Cell & TileWord::NumberMask;
						const std::string Name = Number < First ? std::to_string(Number) : Animated + std::to_string(Number - First);
						return (Cell & TileWord::Flipped) != 0 ? Name + Swapped : Name;
					},
				[First](std::string_view Text) -> std::optional<uint32> {
					if (const std::optional<uint32> Word = RawIn(Text))
					{
						return *Word <= 0xffff ? Word : std::nullopt;
					}
					const uint32 Bits = Text.ends_with(Swapped) ? TileWord::Flipped : 0u;
					Text.remove_suffix(Bits != 0 ? 1 : 0);
					const uint32 From = Text.starts_with(Animated) ? First : 0;
					Text.remove_prefix(Text.starts_with(Animated) ? 1 : 0);
					const std::optional<uint32> Number = NumberUpTo(Text, TileWord::NumberMask - From);
					return Number ? std::optional((*Number + From) | Bits) : std::nullopt;
				}};
		}

		int32 CellsAcross(const FLayer& Layer) { return Layer.GroupsAcross() * static_cast<int32>(std::tuple_size_v<FTileGroup>); }

		/** Whether it stands still against the play layer, or lies before it: these are what a level is built of, and the others its sky. */
		bool IsBuilt(const FLevelFile& Level, int32 Index)
		{
			constexpr int32 WithView = 0x10000;
			const FLayer& Layer = Level.Layers[static_cast<std::size_t>(Index)];
			return Index <= PlayLayer || (Layer.SpeedX == WithView && Layer.SpeedY == WithView && (Layer.Flags & FLayer::RepeatsX) == 0);
		}
	}

	std::vector<uint32> TilesOf(const FLevelFile& Level, const FLayer& Layer)
	{
		std::vector<uint32> Tiles;
		Tiles.reserve(Layer.Groups.size() * std::tuple_size_v<FTileGroup>);
		for (const uint16 Group : Layer.Groups)
		{
			Tiles.insert(Tiles.end(), Level.Groups[Group].begin(), Level.Groups[Group].end());
		}
		return Tiles;
	}

	void SetTiles(FLevelFile& Level, const FTiles& Tiles)
	{
		constexpr std::size_t InGroup = std::tuple_size_v<FTileGroup>;
		std::map<FTileGroup, uint16> Known{{FTileGroup{}, uint16{0}}};
		Level.Groups.assign(1, {});
		for (std::size_t Index = 0; Index < Level.Layers.size(); ++Index)
		{
			FLayer& Layer = Level.Layers[Index];
			Layer.Groups.assign(Tiles[Index].size() / InGroup, 0);
			for (std::size_t Place = 0; Place < Layer.Groups.size(); ++Place)
			{
				FTileGroup Group{};
				std::ranges::transform(std::span(Tiles[Index]).subspan(Place * InGroup, InGroup), Group.begin(), [](uint32 Tile) { return static_cast<uint16>(Tile); });
				const auto [Found, bIsNew] = Known.try_emplace(Group, static_cast<uint16>(Level.Groups.size()));
				if (bIsNew)
				{
					Level.Groups.push_back(Group);
				}
				Layer.Groups[Place] = Found->second;
			}
		}
	}

	namespace
	{
		int32 RepeatedWidth(int32 Width, bool bRepeats) { return !bRepeats || Width % 4 == 0 ? Width : Width % 2 == 0 ? Width * 2 : Width * 4; }
	}

	int32 CellsKept(int32 Width, bool bRepeats)
	{
		constexpr int32 InGroup = static_cast<int32>(std::tuple_size_v<FTileGroup>);
		return (RepeatedWidth(Width, bRepeats) + InGroup - 1) / InGroup * InGroup;
	}

	void Resize(FLevelFile& Level, int32 Index, int32 Width, int32 Height)
	{
		FLayer& Layer = Level.Layers[static_cast<std::size_t>(Index)];
		const auto Fitted = [](const std::vector<uint32>& From, int32 WasAcross, int32 Across, int32 Down) {
			std::vector<uint32> To(static_cast<std::size_t>(Across) * static_cast<std::size_t>(Down));
			const int32 Rows = WasAcross > 0 ? std::min(Down, static_cast<int32>(From.size()) / WasAcross) : 0;
			for (int32 Row = 0; Row < Rows; ++Row)
			{
				std::copy_n(From.begin() + static_cast<std::ptrdiff_t>(Row) * WasAcross, std::min(Across, WasAcross), To.begin() + static_cast<std::ptrdiff_t>(Row) * Across);
			}
			return To;
		};
		FTiles Tiles;
		std::ranges::transform(Level.Layers, Tiles.begin(), [&Level](const FLayer& Each) { return TilesOf(Level, Each); });
		const int32 WasAcross = CellsAcross(Layer);
		const int32 WasWide = Layer.Width;
		Layer.Width = Width;
		Layer.RepeatedWidth = RepeatedWidth(Width, (Layer.Flags & FLayer::RepeatsX) != 0);
		Layer.Height = Height;
		std::vector<uint32>& Its = Tiles[static_cast<std::size_t>(Index)];
		Its = Fitted(Its, WasAcross, CellsAcross(Layer), Height);
		if (Index == PlayLayer)
		{
			Level.Events = Fitted(Level.Events, WasWide, Width, Height);
		}
		SetTiles(Level, Tiles);
	}

	FLevelFile WithoutCells(const FLevelFile& Model)
	{
		FLevelFile Level = Model;
		FTiles Tiles;
		for (int32 Index = 0; Index < LayerCount; ++Index)
		{
			const auto Place = static_cast<std::size_t>(Index);
			Tiles[Place] = TilesOf(Level, Level.Layers[Place]);
			if (IsBuilt(Level, Index))
			{
				std::ranges::fill(Tiles[Place], 0u);
			}
		}
		SetTiles(Level, Tiles);
		std::ranges::fill(Level.Events, 0u);
		std::ranges::fill(Level.Help, std::string());
		return Level;
	}

	FLevelFile LayOver(const FLevelText& Text, FLevelFile Beginning, int32& Unread)
	{
		constexpr int32 LargestSide = 1024;
		constexpr uint32 FullLight = 0xff;
		FLevelFile Level = std::move(Beginning);
		Unread = 0;
		for (int32 Index = 0; Index < LayerCount; ++Index)
		{
			if (const std::optional<FPair> Size = PairIn(Text.Word(SizeLine(Index)).value_or(std::string())); Size && Size->X > 0 && Size->Y > 0)
			{
				Level.Layers[static_cast<std::size_t>(Index)].bHasTiles = true;
				Resize(Level, Index, std::min(Size->X, LargestSide), std::min(Size->Y, LargestSide));
			}
		}
		FTiles Tiles;
		bool bAnyTiles = false;
		for (int32 Index = 0; Index < LayerCount; ++Index)
		{
			const FLayer& Layer = Level.Layers[static_cast<std::size_t>(Index)];
			std::vector<uint32>& Its = Tiles[static_cast<std::size_t>(Index)];
			Its = TilesOf(Level, Layer);
			const std::string_view Lines = Text.Section(NameOfLayer(Index));
			bAnyTiles = bAnyTiles || !Lines.empty();
			Unread += Lines.empty() ? 0 : ReadCells(Lines, CellsAcross(Layer), Its, TileWords(Level.FirstAnimated));
		}
		if (bAnyTiles)
		{
			SetTiles(Level, Tiles);
		}
		Unread += ReadCells(Text.Section(EventsSection), Level.Layers[PlayLayer].Width, Level.Events, SecondEventWords());
		Level.Music = Text.Word(MusicLine).value_or(Level.Music);
		Level.StartLight = static_cast<uint8>(NumberUpTo(Text.Word(LightLine).value_or(std::string()), FullLight).value_or(Level.StartLight));
		Level.LeastLight = static_cast<uint8>(NumberUpTo(Text.Word(LeastLightLine).value_or(std::string()), FullLight).value_or(Level.LeastLight));
		for (std::size_t Number = 0; Number < Level.Help.size(); ++Number)
		{
			Level.Help[Number] = Text.Word(TextLine(Number)).value_or(Level.Help[Number]);
		}
		return Level;
	}

	void PutInto(FLevelText& Text, const FLevelFile& Level, const FLevelFile& Beginning)
	{
		const auto SetChanged = [&Text](std::string_view Name, const std::string& Is, const std::string& Was) { Is == Was ? Text.DropWord(Name) : Text.SetWord(Name, Is); };
		SetChanged(MusicLine, Level.Music, Beginning.Music);
		SetChanged(LightLine, std::to_string(Level.StartLight), std::to_string(Beginning.StartLight));
		SetChanged(LeastLightLine, std::to_string(Level.LeastLight), std::to_string(Beginning.LeastLight));
		for (std::size_t Number = 0; Number < Level.Help.size(); ++Number)
		{
			SetChanged(TextLine(Number), Level.Help[Number], Beginning.Help[Number]);
		}
		// What it had before is laid out as large as it is now, as it will be when the text is read.
		FLevelFile Before = Beginning;
		for (int32 Index = 0; Index < LayerCount; ++Index)
		{
			const FLayer& Is = Level.Layers[static_cast<std::size_t>(Index)];
			const FLayer& Was = Beginning.Layers[static_cast<std::size_t>(Index)];
			const auto SizeOf = [](const FLayer& Of) { return Of.bHasTiles ? PairText(Of.Width, Of.Height) : std::string(); };
			SetChanged(SizeLine(Index), SizeOf(Is), SizeOf(Was));
			if (Is.bHasTiles && (!Was.bHasTiles || Is.Width != Was.Width || Is.Height != Was.Height))
			{
				Resize(Before, Index, Is.Width, Is.Height);
			}
			Text.SetSection(NameOfLayer(Index),
				WriteCells(CellsAcross(Is), TilesOf(Before, Before.Layers[static_cast<std::size_t>(Index)]), TilesOf(Level, Is), TileWords(Level.FirstAnimated)));
		}
		Text.SetSection(EventsSection, WriteCells(Level.Layers[PlayLayer].Width, Before.Events, Level.Events, SecondEventWords()));
	}
}
