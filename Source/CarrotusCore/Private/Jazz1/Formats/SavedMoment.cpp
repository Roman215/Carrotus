#include "Jazz1/Formats/SavedMoment.h"

#include "Shell/PlainArchive.h"

#include <cstddef>
#include <cstring>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Counts up whenever what is written before the level's state changes. */
		constexpr uint32 Version = 4;
		/** Until then no level of the first game had things of the second. */
		constexpr uint32 BeforeAnnexes = 3;
		/** Until then sprites and animations had a byte each everywhere. */
		constexpr uint32 BeforeLargeNumbers = 2;
		/** Until then nobody could drop through a floor, and where that is kept now there was nothing to rely on. */
		constexpr uint32 BeforeDrops = 1;
		/** The same for what the numbers in that state mean, though it is as large as before. */
		constexpr uint32 PlayVersion = 1;

		template <typename TArchive, typename TMoment, typename TPicture>
		void GoOver(TArchive& Archive, TMoment& Moment, TPicture& Picture)
		{
			Archive.Plain(Picture.Width);
			Archive.Plain(Picture.Height);
			Archive.List(Picture.Pixels);
			Archive.Plain(Picture.Colours);
			Archive.List(Moment.Belongings);
			Archive.Plain(Moment.AwakeWidth);
			Archive.Plain(Moment.AwakeRows);
		}

		void ForgetDrops(FPlayState& Play)
		{
			for (int32 Index = 0; Index < FPlayState::MostPlayers; ++Index)
			{
				FPlayer& Player = Play.Of(Index).Player;
				Player.bJumpKept = false;
				Player.DropRow = 0;
				Player.DropTime = 0;
			}
		}

		/** Shots, pieces, effects and bridges are as large as they were, but parts of them have moved. */
		void WidenNumbers(FPlayState& Play)
		{
			const auto TakeApart = []<typename TThing>(const TThing& Thing)
			{
				std::array<uint8, sizeof(TThing)> Bytes{};
				std::memcpy(Bytes.data(), &Thing, sizeof(TThing));
				return Bytes;
			};
			for (FShot& Shot : Play.Shots)
			{
				const auto Was = TakeApart(Shot);
				Shot.Sprite = Was[8];
				Shot.Flags = Was[9];
				Shot.RowsBelow = Was[10];
				Shot.RowsRaised = Was[11];
				Shot.Owner = Was[12];
			}
			for (FPiece& Piece : Play.Pieces)
			{
				const auto Was = TakeApart(Piece);
				Piece.Animation = Was[6];
				Piece.Frame = Was[7];
				Piece.Kind = static_cast<EPiece>(Was[8]);
			}
			for (FEffect& Effect : Play.Effects)
			{
				Effect.Frame = static_cast<uint8>(Effect.Frame | (Effect.Animation & FEffect::InFront));
				Effect.Animation &= static_cast<uint8>(~FEffect::InFront);
			}
			for (FBridge& Bridge : Play.Bridges)
			{
				const auto Was = TakeApart(Bridge);
				Bridge.Sprite = Was[8];
				Bridge.PlankWidth = Was[9];
				Bridge.PlankHeight = Was[10];
			}
		}

		bool IsWhole(const FColouredPicture& Picture)
		{
			return Picture.Width == FSavedMoment::PictureWidth && Picture.Height == FSavedMoment::PictureHeight
				&& Picture.Pixels.size() == static_cast<std::size_t>(FSavedMoment::PictureWidth) * FSavedMoment::PictureHeight;
		}
	}

	uint32 LayoutOfPlay()
	{
		constexpr std::array<std::size_t, 17> Marks{PlayVersion, sizeof(FPlayState), sizeof(FOwnState), sizeof(FPlayer), sizeof(FCamera), sizeof(FObject), sizeof(FEvent),
			sizeof(FShot), sizeof(FEffect), sizeof(FPiece), sizeof(FBridge), sizeof(FBoss), offsetof(FPlayer, Health), offsetof(FPlayer, Bird), offsetof(FPlayer, Weapon),
			offsetof(FPlayer, Score), sizeof(FLevelEnd)};
		uint32 Layout = 0;
		for (const std::size_t Mark : Marks)
		{
			constexpr uint32 Stir = 16777619;
			Layout = (Layout ^ static_cast<uint32>(Mark)) * Stir;
		}
		return Layout;
	}

	FBelongings FBelongings::Of(const FPlayer& Player)
	{
		return {Player.Score, Player.Lives, Player.ShieldHits, Player.Bird, Player.Ammo, Player.Weapon, static_cast<uint8>(Player.bRapidFire ? 1 : 0), Player.RapidFireWait};
	}

	void FBelongings::GiveTo(FPlayer& Player) const
	{
		Player.Score = Score;
		Player.Lives = Lives;
		Player.ShieldHits = ShieldHits;
		Player.Bird = Bird;
		Player.Ammo = Ammo;
		Player.Weapon = Weapon;
		Player.bRapidFire = bRapidFire != 0;
		Player.RapidFireWait = RapidFireWait;
	}

	std::vector<uint8> WriteMoment(const FSavedMoment& Moment)
	{
		const FColouredPicture None;
		FPlainWriter Archive;
		Archive.Plain(Version);
		GoOver(Archive, Moment, Moment.Picture != nullptr ? *Moment.Picture : None);
		Archive.Plain(LayoutOfPlay());
		if (Moment.Play != nullptr)
		{
			Archive.Plain(*Moment.Play);
			Archive.List(Moment.Annex);
		}
		return std::move(Archive.Bytes);
	}

	std::optional<FSavedMoment> ReadMoment(std::span<const uint8> Bytes)
	{
		FPlainReader Archive(Bytes);
		uint32 FoundVersion = 0;
		Archive.Plain(FoundVersion);
		if (FoundVersion < BeforeDrops || FoundVersion > Version)
		{
			return std::nullopt;
		}
		FSavedMoment Moment;
		auto Picture = std::make_shared<FColouredPicture>();
		uint32 Layout = 0;
		GoOver(Archive, Moment, *Picture);
		Archive.Plain(Layout);
		if (!Archive.Ok() || Moment.Belongings.empty() || Moment.Belongings.size() > FPlayState::MostPlayers)
		{
			return std::nullopt;
		}
		if (IsWhole(*Picture))
		{
			Moment.Picture = std::move(Picture);
		}
		if (Layout == LayoutOfPlay())
		{
			auto Play = std::make_shared<FPlayState>();
			Archive.Plain(*Play);
			if (FoundVersion == BeforeDrops)
			{
				ForgetDrops(*Play);
			}
			if (FoundVersion <= BeforeLargeNumbers)
			{
				WidenNumbers(*Play);
			}
			if (FoundVersion > BeforeAnnexes)
			{
				Archive.List(Moment.Annex);
			}
			if (Archive.Ok() && Play->PlayerCount == static_cast<int32>(Moment.Belongings.size()))
			{
				Moment.Play = std::move(Play);
			}
		}
		return Moment;
	}
}
