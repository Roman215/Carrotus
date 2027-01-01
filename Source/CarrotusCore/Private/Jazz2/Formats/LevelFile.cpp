#include "Jazz2/Formats/LevelFile.h"

#include "Foundation/LittleEndian.h"
#include "Jazz2/Formats/ByteReader.h"
#include "Jazz2/Formats/FileFrame.h"
#include "Jazz2/Formats/Tileset.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint16 NewestVersion = 0x203;
		/** In older files another bit says that a tile is flipped. */
		constexpr uint16 OldFlipped = 0x400;

		template <typename T, typename FRead>
		void ReadEach(std::array<FLayer, LayerCount>& Layers, T FLayer::*Field, FRead Read)
		{
			for (FLayer& Layer : Layers)
			{
				Layer.*Field = static_cast<T>(Read());
			}
		}

		void ReadLayers(FByteReader& Reader, std::array<FLayer, LayerCount>& Layers)
		{
			const auto Byte = [&Reader] { return Reader.U8(); };
			const auto Number = [&Reader] { return Reader.S32(); };
			ReadEach(Layers, &FLayer::Flags, Number);
			ReadEach(Layers, &FLayer::Kind, Byte);
			ReadEach(Layers, &FLayer::bHasTiles, [&Reader] { return Reader.U8() != 0; });
			ReadEach(Layers, &FLayer::Width, Number);
			ReadEach(Layers, &FLayer::RepeatedWidth, Number);
			ReadEach(Layers, &FLayer::Height, Number);
			ReadEach(Layers, &FLayer::Depth, Number);
			ReadEach(Layers, &FLayer::Detail, Byte);
			ReadEach(Layers, &FLayer::WaveX, Number);
			ReadEach(Layers, &FLayer::WaveY, Number);
			ReadEach(Layers, &FLayer::SpeedX, Number);
			ReadEach(Layers, &FLayer::SpeedY, Number);
			ReadEach(Layers, &FLayer::OwnSpeedX, Number);
			ReadEach(Layers, &FLayer::OwnSpeedY, Number);
			ReadEach(Layers, &FLayer::TextureMode, Byte);
			for (FLayer& Layer : Layers)
			{
				for (uint8& Part : Layer.TextureFade)
				{
					Part = Reader.U8();
				}
			}
		}

		FAnimatedTile ReadAnimatedTile(FByteReader& Reader)
		{
			FAnimatedTile Tile;
			Tile.Wait = Reader.U16();
			Tile.RandomWait = Reader.U16();
			Tile.PingPongWait = Reader.U16();
			Tile.bPingPong = Reader.U8() != 0;
			Tile.Rate = Reader.U8();
			Tile.FrameCount = Reader.U8();
			for (uint16& Frame : Tile.Frames)
			{
				Frame = Reader.U16();
			}
			return Tile;
		}

		/** Reads the first part: all but what fills the layers. */
		bool ReadInformation(std::span<const uint8> Bytes, bool bIsOld, FLevelFile& Level)
		{
			constexpr std::size_t NameSize = 32;
			constexpr std::size_t HelpSize = 512;

			FByteReader Reader(Bytes);
			// Where the editor's view stood.
			Reader.Skip(9);
			Level.LeastLight = Reader.U8();
			Level.StartLight = Reader.U8();
			const std::size_t AnimatedCount = Reader.U16();
			Level.bSplitsUpright = Reader.U8() != 0;
			Reader.Skip(5);
			for (std::string* Name : {&Level.Name, &Level.Tileset, &Level.BonusLevel, &Level.NextLevel, &Level.SecretLevel, &Level.Music})
			{
				*Name = Reader.Text(NameSize);
			}
			for (std::string& Text : Level.Help)
			{
				Text = Reader.Text(HelpSize);
			}
			ReadLayers(Reader, Level.Layers);
			Level.FirstAnimated = Reader.U16();

			const std::size_t Numbers = bIsOld ? OldTileNumbers : TileNumbers;
			Level.TileEvents.resize(TileNumbers);
			for (std::size_t Tile = 0; Tile < Numbers; ++Tile)
			{
				Level.TileEvents[Tile] = Reader.U32();
			}
			// Whether a tile stands flipped anywhere: the original makes only those pictures.
			Reader.Skip(Numbers);
			const std::span<const uint8> Kinds = Reader.Take(Numbers);
			Level.TileKinds.assign(Kinds.begin(), Kinds.end());
			Level.TileKinds.resize(TileNumbers);
			Reader.Skip(Numbers);
			if (AnimatedCount > MostAnimatedTiles || Level.FirstAnimated + static_cast<int32>(AnimatedCount) > TileNumbers)
			{
				return false;
			}
			for (std::size_t Index = 0; Index < AnimatedCount; ++Index)
			{
				const FAnimatedTile& Tile = Level.AnimatedTiles.emplace_back(ReadAnimatedTile(Reader));
				if (Tile.FrameCount > FAnimatedTile::MostFrames)
				{
					return false;
				}
			}
			return Reader.Ok();
		}

		std::vector<FTileGroup> ReadGroups(std::span<const uint8> Bytes, bool bIsOld)
		{
			std::vector<FTileGroup> Groups(Bytes.size() / sizeof(FTileGroup));
			FByteReader Reader(Bytes);
			for (FTileGroup& Group : Groups)
			{
				for (uint16& Tile : Group)
				{
					Tile = Reader.U16();
					if (bIsOld && (Tile & OldFlipped) != 0)
					{
						Tile = static_cast<uint16>((Tile & ~OldFlipped) | TileWord::Flipped);
					}
				}
			}
			return Groups;
		}

		bool FillLayers(std::span<const uint8> Bytes, FLevelFile& Level)
		{
			constexpr int32 LargestSide = 0x7fff;

			FByteReader Reader(Bytes);
			for (FLayer& Layer : Level.Layers)
			{
				for (const int32 Side : {Layer.Width, Layer.RepeatedWidth, Layer.Height})
				{
					if (Side < 0 || Side > LargestSide)
					{
						return false;
					}
				}
				if (!Layer.bHasTiles)
				{
					continue;
				}
				const std::size_t Count = static_cast<std::size_t>(Layer.GroupsAcross()) * static_cast<std::size_t>(Layer.Height);
				const std::span<const uint8> Numbers = Reader.Take(Count * sizeof(uint16));
				if (!Reader.Ok())
				{
					return false;
				}
				Layer.Groups.resize(Count);
				for (std::size_t Index = 0; Index < Count; ++Index)
				{
					Layer.Groups[Index] = LittleEndian::ReadU16(Numbers, Index * sizeof(uint16));
					if (Layer.Groups[Index] >= Level.Groups.size())
					{
						return false;
					}
				}
			}
			return true;
		}
	}

	TResult<FLevelFile> ReadLevelFile(std::span<const uint8> Bytes)
	{
		const TResult<FFileFrame> Frame = ReadFileFrame(Bytes, "LEVL");
		if (!Frame)
		{
			return MakeError("level: " + Frame.Error().Message);
		}
		if (Frame->Version > NewestVersion)
		{
			return MakeError("level: made for a later version of the game");
		}
		const bool bIsOld = Frame->Version < NewestVersion;
		FLevelFile Level;
		Level.Checksum = Frame->Checksum;
		Level.Groups = ReadGroups(Frame->Parts[2], bIsOld);
		if (!ReadInformation(Frame->Parts[0], bIsOld, Level) || !FillLayers(Frame->Parts[3], Level))
		{
			return MakeError("level: its parts do not fit together");
		}

		const FLayer& Play = Level.Layers[PlayLayer];
		const std::span<const uint8> Events = Frame->Parts[1];
		if (!Play.bHasTiles || Events.size() < static_cast<std::size_t>(Play.Width) * static_cast<std::size_t>(Play.Height) * sizeof(uint32))
		{
			return MakeError("level: too few events for its size");
		}
		Level.Events.resize(static_cast<std::size_t>(Play.Width) * static_cast<std::size_t>(Play.Height));
		for (std::size_t Index = 0; Index < Level.Events.size(); ++Index)
		{
			Level.Events[Index] = LittleEndian::ReadU32(Events, Index * sizeof(uint32));
		}
		return Level;
	}

	TResult<FLevelHeading> ReadLevelHeading(std::span<const uint8> Bytes)
	{
		constexpr std::size_t NoticeSize = 180;
		constexpr std::size_t NameSize = 32;
		FByteReader Reader(Bytes, NoticeSize);
		const bool bIsLevel = Reader.Text(4) == "LEVL";
		// What a password would be told by.
		Reader.Skip(3);
		FLevelHeading Heading;
		Heading.bIsHidden = Reader.U8() != 0;
		Heading.Name = Reader.Text(NameSize);
		const uint16 Version = Reader.U16();
		if (!Reader.Ok() || !bIsLevel || Version > NewestVersion)
		{
			return MakeError("level: its heading cannot be read");
		}
		return Heading;
	}
}
