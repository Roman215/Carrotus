#include "Jazz2/Shell/SavedLevel.h"

#include "Foundation/Crc32.h"
#include "Jazz1/Formats/SavedMoment.h"
#include "Shell/PlainArchive.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::array<char, 8> Sign{'C', 'A', 'R', 'R', 'O', 'T', 'J', '2'};
		/** The first one says nothing of who gave the name, and none before the third who is a character of the player's own. */
		constexpr uint32 FirstVersion = 1;
		constexpr uint32 VersionWithOwn = 3;
		/** Nor any before this one what the levels were like. */
		constexpr uint32 VersionWithSums = 4;
		/** Until then no level had things of the first game. */
		constexpr uint32 Version = 5;
		constexpr std::size_t BeforeContents = Sign.size() + 2 * sizeof(uint32);

		/** Counts up whenever what the numbers in a level's state mean changes, though the state is as large as before. */
		constexpr uint32 PlayVersion = 1;

		static_assert(std::is_trivially_copyable_v<FPlayValues>);

		template <typename TArchive, typename TState>
		void GoOverPlay(TArchive& Archive, TState& Play)
		{
			using FValues = std::conditional_t<TArchive::bReads, FPlayValues, const FPlayValues>;
			Archive.Plain(static_cast<FValues&>(Play));
			Archive.List(Play.Objects);
			Archive.List(Play.Events);
			Archive.List(Play.Groups);
			auto CycleCount = static_cast<uint32>(Play.TileCycles.size());
			Archive.Plain(CycleCount);
			if constexpr (TArchive::bReads)
			{
				Play.TileCycles.resize(std::min<std::size_t>(CycleCount, MostAnimatedTiles));
			}
			for (auto& Cycle : Play.TileCycles)
			{
				Archive.List(Cycle);
			}
		}

		void WritePlay(FPlainWriter& Archive, const std::shared_ptr<const FPlayState>& Play)
		{
			Archive.Plain(Play != nullptr);
			if (Play)
			{
				GoOverPlay(Archive, *Play);
			}
		}

		std::shared_ptr<FPlayState> ReadPlay(FPlainReader& Archive)
		{
			bool bIsThere = false;
			Archive.Plain(bIsThere);
			if (!bIsThere)
			{
				return nullptr;
			}
			auto Play = std::make_shared<FPlayState>();
			GoOverPlay(Archive, *Play);
			return Play;
		}

		/** Another number whenever the state of the first game's things in a level is laid out otherwise. */
		uint32 LayoutOfFirst()
		{
			uint32 Layout = Jazz1::LayoutOfPlay();
			for (const std::size_t Mark : {sizeof(Guests::FFirstRegion), sizeof(Guests::FFirstVisitor)})
			{
				constexpr uint32 Stir = 16777619;
				Layout = (Layout ^ static_cast<uint32>(Mark)) * Stir;
			}
			return Layout;
		}

		template <typename TArchive, typename TFirst>
		void GoOverFirst(TArchive& Archive, TFirst& First)
		{
			Archive.Plain(First.Mark);
			Archive.List(First.Regions);
			Archive.Plain(First.Visitors);
			Archive.List(First.RowsBelow);
		}

		template <typename TArchive, typename TSaved>
		void GoOverGame(TArchive& Archive, TSaved& Saved)
		{
			Archive.Text(Saved.Name);
			Archive.Text(Saved.Title);
			Archive.List(Saved.Picture);
			Archive.Text(Saved.Level);
			Archive.Text(Saved.Episode);
			Archive.Plain(Saved.Mode);
			Archive.Plain(Saved.Difficulty);
			Archive.Plain(Saved.GemsToWin);
			Archive.Plain(Saved.Cheats);
			Archive.List(Saved.Players);
			Archive.Text(Saved.LeftLevel);
		}
	}

	uint32 LayoutOfPlay()
	{
		constexpr std::array<std::size_t, 12> Marks{PlayVersion, sizeof(FPlayValues), sizeof(FPlayer), sizeof(FObject), sizeof(FParticle), sizeof(FSoundPlace),
			sizeof(FMessage), offsetof(FPlayer, Weapon), offsetof(FPlayer, Health), offsetof(FPlayer, CameraX), offsetof(FObject, Own), offsetof(FObject, Behaviour)};
		uint32 Layout = 0;
		for (const std::size_t Mark : Marks)
		{
			constexpr uint32 Stir = 16777619;
			Layout = (Layout ^ static_cast<uint32>(Mark)) * Stir;
		}
		return Layout;
	}

	std::vector<uint8> KeepPlay(const FPlayState& Play)
	{
		FPlainWriter Archive;
		Archive.Plain(LayoutOfPlay());
		GoOverPlay(Archive, Play);
		return std::move(Archive.Bytes);
	}

	std::shared_ptr<const FPlayState> ReadKeptPlay(std::span<const uint8> Bytes)
	{
		FPlainReader Archive(Bytes);
		uint32 Layout = 0;
		Archive.Plain(Layout);
		if (!Archive.Ok() || Layout != LayoutOfPlay())
		{
			return nullptr;
		}
		auto Play = std::make_shared<FPlayState>();
		GoOverPlay(Archive, *Play);
		return Archive.Ok() ? Play : nullptr;
	}

	FSavedLevel::FKeptPlayer KeepPlayer(const FPlayer& Player)
	{
		return {Player.OwnCharacter, Player.OwnColours, Player.Score, Player.Lives, Player.Ammo, Player.PowerUp};
	}

	std::vector<uint8> WriteSavedLevel(const FSavedLevel& Saved)
	{
		FPlainWriter Contents;
		GoOverGame(Contents, Saved);
		for (std::size_t Index = 0; Index < Saved.Players.size(); ++Index)
		{
			Contents.Text(Index < Saved.Own.size() ? Saved.Own[Index] : std::string());
		}
		Contents.Plain(Saved.LevelSum);
		Contents.Plain(Saved.LeftSum);
		Contents.Plain(LayoutOfPlay());
		WritePlay(Contents, Saved.Play);
		WritePlay(Contents, Saved.Left);
		Contents.Plain(Saved.bNameIsMadeUp);
		Contents.Plain(LayoutOfFirst());
		for (const FPlayState* const Play : {Saved.Play.get(), Saved.Left.get()})
		{
			if (Play != nullptr)
			{
				GoOverFirst(Contents, Play->First);
			}
		}
		FPlainWriter File;
		File.Plain(Sign);
		File.Plain(Version);
		File.Plain(Crc32(Contents.Bytes));
		File.Bytes.insert(File.Bytes.end(), Contents.Bytes.begin(), Contents.Bytes.end());
		return std::move(File.Bytes);
	}

	TResult<FSavedLevel> ReadSavedLevel(std::span<const uint8> Bytes)
	{
		FPlainReader Head(Bytes);
		std::array<char, Sign.size()> Found{};
		uint32 FoundVersion = 0;
		uint32 Checksum = 0;
		Head.Plain(Found);
		Head.Plain(FoundVersion);
		Head.Plain(Checksum);
		if (!Head.Ok() || Found != Sign || FoundVersion < FirstVersion || FoundVersion > Version)
		{
			return MakeError("this is no saved game of this port");
		}
		const std::span<const uint8> Contents = Bytes.subspan(BeforeContents);
		if (Crc32(Contents) != Checksum)
		{
			return MakeError("the saved game is damaged");
		}
		FPlainReader Archive(Contents);
		FSavedLevel Saved;
		GoOverGame(Archive, Saved);
		if (FoundVersion >= VersionWithOwn && Saved.Players.size() <= MostPlayers)
		{
			Saved.Own.resize(Saved.Players.size());
			for (std::string& Own : Saved.Own)
			{
				Archive.Text(Own);
			}
		}
		if (FoundVersion >= VersionWithSums)
		{
			Archive.Plain(Saved.LevelSum);
			Archive.Plain(Saved.LeftSum);
		}
		uint32 Layout = 0;
		Archive.Plain(Layout);
		if (Archive.Ok() && Layout == LayoutOfPlay())
		{
			const std::shared_ptr<FPlayState> Play = ReadPlay(Archive);
			const std::shared_ptr<FPlayState> Left = ReadPlay(Archive);
			if (FoundVersion != FirstVersion)
			{
				Archive.Plain(Saved.bNameIsMadeUp);
			}
			uint32 LayoutOfThings = 0;
			if (FoundVersion == Version)
			{
				Archive.Plain(LayoutOfThings);
			}
			for (FPlayState* const Each : {Play.get(), Left.get()})
			{
				if (Each != nullptr && LayoutOfThings == LayoutOfFirst())
				{
					GoOverFirst(Archive, Each->First);
				}
			}
			Saved.Play = Play;
			Saved.Left = Left;
		}
		if (!Archive.Ok() || Saved.Players.empty() || Saved.Players.size() > MostPlayers)
		{
			return MakeError("the saved game is damaged");
		}
		return Saved;
	}
}
