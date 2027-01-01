#include "Jazz1/Formats/Level.h"

#include "Foundation/LittleEndian.h"
#include "Jazz1/Formats/PackedFile.h"

#include <algorithm>
#include <string_view>
#include <vector>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::size_t SignatureOffset = 0x13;
		constexpr std::string_view Signature = "gamepackage v 3.00";
		constexpr std::size_t SignatureEnd = 0x27;
		constexpr uint16 NumberKey = 0x04d2;
		constexpr std::size_t EventSize = 32;
		constexpr std::size_t AnimationSize = 64;
		constexpr std::size_t ShotKindSize = 20;
		constexpr std::size_t FileNameField = 13;
		constexpr std::size_t SoundNameField = 9;

		std::vector<uint8> Unpack(FPackedFile& File, std::size_t Size)
		{
			std::vector<uint8> Bytes(Size);
			File.Packed(Bytes);
			return Bytes;
		}

		FEvent ReadEvent(std::span<const uint8> From)
		{
			FEvent Event;
			std::size_t At = 0;
			const auto Next = [&] { return From[At++]; };
			Event.Difficulty = Next();
			Event.Volley = Next();
			Event.Mode = Next();
			Event.RisingAnimation = Next();
			Event.Behaviour = Next();
			Event.AnimationLeft = Next();
			Event.AnimationRight = Next();
			Event.Frame = Next();
			Event.Direction = static_cast<int8>(Next());
			Event.Health = static_cast<int8>(Next());
			Event.Kind = Next();
			Event.Points = Next();
			Event.ShotKind = Next();
			Event.ShotWait = Next();
			Event.ShotTimer = Next();
			Event.MoveWait = Next();
			Event.MoveTimer = Next();
			Event.FrameWait = Next();
			Event.FrameTimer = Next();
			Event.Spare = Next();
			Event.Number = Next();
			Event.Sound = Next();
			Event.A = Next();
			Event.B = Next();
			Event.C = Next();
			Event.D = Next();
			Event.E = Next();
			Event.F = Next();
			Event.DeathLeft = Next();
			Event.DeathRight = Next();
			Event.ShootingLeft = Next();
			Event.ShootingRight = Next();
			return Event;
		}

		FAnimation ReadAnimation(std::span<const uint8> From)
		{
			FAnimation Animation;
			Animation.MuzzleColumn = static_cast<int8>(From[0]);
			Animation.MuzzleRow = static_cast<int8>(From[1]);
			Animation.Next = From[2];
			Animation.NextColumn = static_cast<int8>(From[3]);
			Animation.NextRow = static_cast<int8>(From[4]);
			Animation.Height = static_cast<int8>(From[5]);
			Animation.FrameCount = From[6];
			for (std::size_t Frame = 0; Frame < FAnimation::MaxFrames; ++Frame)
			{
				Animation.Sprites[Frame] = From[7 + Frame];
				Animation.Columns[Frame] = static_cast<int8>(From[7 + FAnimation::MaxFrames + Frame]);
				Animation.Rows[Frame] = static_cast<int8>(From[7 + 2 * FAnimation::MaxFrames + Frame]);
			}
			return Animation;
		}

		FShotKind ReadShotKind(std::span<const uint8> From)
		{
			FShotKind Kind;
			for (std::size_t Barrel = 0; Barrel < FShotKind::Barrels; ++Barrel)
			{
				Kind.Sprites[Barrel] = From[Barrel];
				Kind.SpeedsX[Barrel] = static_cast<int8>(From[4 + Barrel]);
				Kind.SpeedsY[Barrel] = static_cast<int8>(From[8 + Barrel]);
				const uint8 Flags = From[12 + Barrel];
				// The upper bits are the shot's nature; the lower stay free for its kind and whose it is.
				Kind.Flags[Barrel] = Flags == FShotKind::LetsObjectGo ? Flags : static_cast<uint8>(Flags << 6);
			}
			Kind.HitAnimation = From[16];
			Kind.HitSound = From[17];
			Kind.Spread = From[18];
			Kind.Sound = From[19];
			return Kind;
		}

		void ReadBehaviour(FPackedFile& File, FLevel& Level)
		{
			const std::vector<uint8> Grid = Unpack(File, Level.Grid.size() * 2);
			for (std::size_t Index = 0; Index < Level.Grid.size(); ++Index)
			{
				Level.Grid[Index] = LittleEndian::ReadU16(Grid, Index * 2);
			}
			File.Packed(Level.BlockFlags);
			for (std::size_t Block = 0; const uint8 Row : Unpack(File, BlockCount * 8))
			{
				Level.Masks[Block / 8][Block % 8] = Row;
				++Block;
			}
			// The last two blocks are the same everywhere: nothing, and a wall.
			Level.Masks[BlockCount - 2].fill(0);
			Level.Masks[BlockCount - 1].fill(0xff);
			const std::vector<uint8> Paths = Unpack(File, PathCount * sizeof(FPath));
			for (std::size_t Index = 0; Index < Paths.size() / 2; ++Index)
			{
				Level.Paths[Index / 256][Index % 256] = LittleEndian::ReadU16(Paths, Index * 2);
			}
			const std::vector<uint8> Events = Unpack(File, (EventCount - 1) * EventSize);
			for (std::size_t Index = 0; Index < EventCount - 1; ++Index)
			{
				Level.Events[Index] = ReadEvent(std::span(Events).subspan(Index * EventSize, EventSize));
			}
			File.SkipPacked();
			const std::vector<uint8> Animations = Unpack(File, AnimationCount * AnimationSize);
			for (std::size_t Index = 0; Index < AnimationCount; ++Index)
			{
				Level.Animations[Index] = ReadAnimation(std::span(Animations).subspan(Index * AnimationSize, AnimationSize));
			}
			File.SkipPacked();
			File.Skip(0x99);
		}
	}

	TResult<FLevel> ReadLevel(std::span<const uint8> Bytes, int32 Number, int32 World)
	{
		const auto Fail = [&](std::string_view Why) {
			return MakeError("level " + std::to_string(Number) + " of world " + std::to_string(World) + ": " + std::string(Why));
		};
		FPackedFile File(Bytes, SignatureOffset);
		std::array<uint8, Signature.size()> Found{};
		File.Raw(Found);
		if (!std::equal(Found.begin(), Found.end(), Signature.begin(), [](uint8 Byte, char Letter) { return Byte == static_cast<uint8>(Letter); }))
		{
			return Fail("not a level of the version this game reads");
		}
		File.Skip(SignatureEnd - File.Tell());

		FLevel Level;
		ReadBehaviour(File, Level);
		for (uint16& Rate : Level.SoundRates)
		{
			Rate = File.U16();
		}
		for (std::string& Name : Level.SoundNames)
		{
			Name = File.Text(SoundNameField);
		}
		Level.Music = File.Text(FileNameField);
		Level.SceneBefore = File.Text(FileNameField);
		Level.SceneAfter = File.Text(FileNameField);
		File.Skip(0x27);

		Level.StartColumn = static_cast<int16>(File.U16() << 3);
		Level.StartY = static_cast<int16>(File.U16() << 5);
		Level.NextLevel = File.U8();
		Level.NextWorld = File.U8();
		Level.JumpSpeed = File.S16();
		// A time limit nothing heeds: the difficulty's own takes its place.
		File.Skip(2);
		Level.WaterY = File.S16();
		Level.IdleLimit = File.U16();
		Level.BirdShotKind = File.U8();
		for (std::size_t Index = 0; const uint8 Byte : Unpack(File, 4 * 88))
		{
			// Two bytes a move, the upper always 0.
			if (Index % 2 == 0)
			{
				Level.PlayerAnimations[Index / 88][Index % 88 / 2] = Byte;
			}
			++Index;
		}
		Level.SparkAnimation = File.U8();
		Level.BossBarAnimation = File.U8();
		File.Skip(2);
		const std::vector<uint8> ShotKinds = Unpack(File, ShotKindCount * ShotKindSize);
		for (std::size_t Index = 0; Index < ShotKindCount; ++Index)
		{
			Level.ShotKinds[Index] = ReadShotKind(std::span(ShotKinds).subspan(Index * ShotKindSize, ShotKindSize));
		}
		File.SkipPacked();

		std::array<uint8, 0x19> Look{};
		File.Raw(Look);
		Level.Background = Look[0];
		Level.View = Look[1];
		Level.MoonSprite = Look[2];
		Level.DeathFade = Look[3];
		Level.JumpSound = Look[4];
		Level.HurtSound = Look[5];
		Level.IdleSound = Look[6];
		Level.PushSound = Look[8];
		Level.CountSound = Look[9];
		Level.EndSound = Look[10];
		Level.BirdHurtSound = Look[12];
		Level.BonusSound = Look[13];
		Level.FourthWeaponShotKind = Look[16];
		Level.FullShieldAnimation = Look[17];
		Level.BoardLeft = Look[18];
		Level.BoardRight = Look[19];
		Level.BirdLeft = Look[20];
		Level.BirdRight = Look[21];
		Level.Physics = Look[23];
		Level.SmallShieldAnimation = Look[24];
		File.SkipPacked();

		File.Skip(3);
		const int32 OwnNumber = File.U16() ^ NumberKey;
		for (int16& Count : Level.Enemies)
		{
			Count = File.S16();
			if (Count < 0)
			{
				Count = 100;
			}
		}
		Level.Items = File.S16();
		// "3" and the three letters, of which the program compares the field whole.
		Level.BlocksEnding = File.Text(6);
		if (File.HasFailed())
		{
			return Fail("the file is damaged");
		}
		if (OwnNumber != Number + World * 256)
		{
			return Fail("the file belongs to another level");
		}
		return Level;
	}
}
