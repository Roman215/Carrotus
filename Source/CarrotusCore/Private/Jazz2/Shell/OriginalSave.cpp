#include "OriginalSave.h"

#include "Jazz2/Formats/ByteReader.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t NameSize = 32;

		int32 NumberAt(std::span<const uint8> Player, std::size_t Place)
		{
			return FByteReader(Player, Place).S32();
		}

		FSavedLevel::FKeptPlayer ReadPlayer(std::span<const uint8> Player)
		{
			constexpr std::size_t Lives = 0x1a0;
			constexpr std::size_t Score = 0x3c8;
			constexpr std::size_t Ammo = 0x400;
			constexpr std::size_t PowerUps = 0x428;
			constexpr std::size_t OwnCharacter = 0x480;
			constexpr std::size_t Colours = 0x56c;
			FSavedLevel::FKeptPlayer Kept;
			Kept.Character = NumberAt(Player, OwnCharacter);
			Kept.Colours = static_cast<uint32>(NumberAt(Player, Colours));
			Kept.Score = NumberAt(Player, Score);
			Kept.Lives = NumberAt(Player, Lives);
			for (std::size_t Weapon = 0; Weapon < Kept.Ammo.size(); ++Weapon)
			{
				Kept.Ammo[Weapon] = NumberAt(Player, Ammo + Weapon * sizeof(int32));
				Kept.PowerUp[Weapon] = Player[PowerUps + Weapon];
			}
			return Kept;
		}
	}

	TResult<FOriginalSave> ReadOriginalSave(std::span<const uint8> Bytes, std::string_view Version)
	{
		constexpr std::size_t VersionSize = 4;
		constexpr std::size_t PlayerSize = 0x5a4;
		FByteReader Reader(Bytes);
		const bool bIsOurs = Reader.Text(VersionSize) == Version.substr(0, VersionSize);
		FSavedLevel Saved;
		const std::size_t PictureSize = Reader.U32();
		Saved.Picture = Reader.Unpack(PictureSize, FSavedLevel::PictureWidth * FSavedLevel::PictureHeight);
		Saved.Name = Reader.Text(NameSize);
		Saved.Level = Reader.Text(NameSize);
		Saved.Title = Reader.Text(NameSize);
		const uint32 PlayerCount = Reader.U32();
		const uint32 Mode = Reader.U32();
		// The steps of the program.
		Reader.U32();
		const int32 Episode = Reader.S32();
		// Whether it is a side level; the one that was left for it is kept elsewhere, and is gone.
		Reader.U32();
		Reader.Skip(2 * NameSize);
		if (!bIsOurs || !Reader.Ok() || PlayerCount == 0 || PlayerCount > MostPlayers || Mode > static_cast<uint32>(EGameMode::CaptureTheFlag))
		{
			return MakeError("this is no saved game of the original");
		}
		Saved.Mode = static_cast<EGameMode>(Mode);
		const std::size_t PlayersSize = Reader.U32();
		const std::vector<uint8> Players = Reader.Unpack(PlayersSize, PlayerCount * PlayerSize);
		if (!Reader.Ok())
		{
			return MakeError("the saved game is damaged");
		}
		for (std::size_t Index = 0; Index < PlayerCount; ++Index)
		{
			Saved.Players.push_back(ReadPlayer(std::span(Players).subspan(Index * PlayerSize, PlayerSize)));
		}
		return FOriginalSave{std::move(Saved), Episode};
	}
}
