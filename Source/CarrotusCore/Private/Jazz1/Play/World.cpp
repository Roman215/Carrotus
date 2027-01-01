#include "Jazz1/Formats/BroughtArt.h"
#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Play/Objects.h"

#include <algorithm>
#include <format>
#include <span>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint16 HiddenBlockSprite = 0xfe;

		/** Animations say where their sprites stand uncut; what was cut off them has to be added. */
		void FitToSprites(FAnimation& Animation, const FSpriteSet& Sprites)
		{
			constexpr int8 UsualHeight = 0x1f;
			if (Animation.Height == 0)
			{
				Animation.Height = UsualHeight;
			}
			Animation.FrameCount = std::min<uint8>(Animation.FrameCount, FAnimation::MaxFrames);
			for (std::size_t Frame = 0; Frame < FAnimation::MaxFrames; ++Frame)
			{
				uint16& Sprite = Animation.Sprites[Frame];
				if (Sprite > Sprites.WorldCount && Sprite < SpriteCount)
				{
					Sprite = NoSprite;
					continue;
				}
				Animation.Columns[Frame] = static_cast<int8>(Animation.Columns[Frame] + Sprites.EdgeColumns[Sprite]);
				Animation.Rows[Frame] = static_cast<int8>(Animation.Rows[Frame] + Sprites.EdgeRows[Sprite]);
			}
		}

		/** Some springs are not seen all the time, but are always there to jump on. */
		void FillGaps(FAnimation& Animation)
		{
			std::replace(Animation.Sprites.begin(), Animation.Sprites.end(), NoSprite, uint16{HiddenBlockSprite});
		}
	}

	FPlayWorld MakePlayWorld(FLevel Level, FSpriteSet Sprites, const FProgramTables& Tables, int32 WorldNumber, int32 Number)
	{
		FPlayWorld World;
		World.Level = std::move(Level);
		World.Sprites = std::move(Sprites);
		World.Tables = Tables;
		World.World = WorldNumber;
		World.Number = Number;
		if (World.Level.Brought != nullptr)
		{
			World.Level.Brought->PutInto(World.Sprites);
		}
		FSprite& Hidden = World.Sprites.Sprites[HiddenBlockSprite];
		Hidden.Columns = 8;
		Hidden.Rows = 32;
		Hidden.Pixels.clear();
		for (std::size_t Index = 0; Index < AnimationCount; ++Index)
		{
			FAnimation& Animation = World.Level.Animations[Index];
			Animation.Next = Animation.Next >= AnimationCount ? uint8{0} : Animation.Next;
			FitToSprites(Animation, World.Sprites);
		}
		for (FAnimation& Animation : std::span(World.Level.Animations).subspan(WholeBlockAnimation + 1))
		{
			if (Animation.FrameCount != 0)
			{
				FitToSprites(Animation, World.Sprites);
			}
		}
		FAnimation& Block = World.Level.Animations[WholeBlockAnimation];
		Block = {};
		Block.FrameCount = 1;
		Block.Sprites[0] = HiddenBlockSprite;
		for (std::size_t Index = 1; Index < EventCount - 1; ++Index)
		{
			const FEvent& Event = World.Level.Events[Index];
			if (Event.Behaviour == ObjectBehaviour::HangingSpring && Event.Kind == ObjectKind::Spring)
			{
				for (const uint8 Animation : {Event.AnimationLeft, Event.AnimationRight})
				{
					FillGaps(World.Level.Animations[Animation]);
				}
			}
		}
		return World;
	}

	std::string LevelFile(int32 World, int32 Number)
	{
		return std::format("LEVEL{}.{:03}", Number, World);
	}

	TResult<FPlayWorld> LoadPlayWorld(const FGameFolder& Folder, const FProgramTables& Tables, int32 WorldNumber, int32 Number)
	{
		const TResult<std::vector<uint8>> File = Folder.Read(LevelFile(WorldNumber, Number));
		if (!File)
		{
			return File.Error();
		}
		TResult<FLevel> Level = ReadLevel(File.Value(), Number, WorldNumber);
		if (!Level)
		{
			return Level.Error();
		}
		return LoadPlayWorld(Folder, Tables, std::move(Level.Value()), WorldNumber, Number);
	}

	TResult<FPlayWorld> LoadPlayWorld(const FGameFolder& Folder, const FProgramTables& Tables, FLevel Level, int32 WorldNumber, int32 Number)
	{
		TResult<FSpriteSet> Sprites = LoadSprites(Folder, WorldNumber);
		if (!Sprites)
		{
			return Sprites.Error();
		}
		return MakePlayWorld(std::move(Level), std::move(Sprites.Value()), Tables, WorldNumber, Number);
	}
}
