#pragma once

#include "Episodes/LevelBuild.h"
#include "Episodes/SecondLevel.h"
#include "Guests/FirstThings.h"
#include "Support/FirstJazzVisit.h"
#include "Support/OwnEpisodes.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Tests
{
	/** Who meets the first game's things, and by whose rules they move. */
	struct FHostKind
	{
		int32 Character = Jazz2::Character::Jazz;
		EPlayStyle Style = EPlayStyle::SecondGame;
	};
	/** One who moves as at home, one who moves the first game's way, and that game's own Jazz. */
	inline constexpr std::array HostKinds{FHostKind{}, FHostKind{Jazz2::Character::Lori, EPlayStyle::FirstGame}, FHostKind{Jazz2::Character::FirstJazz, EPlayStyle::FirstGame}};

	/** A long floor in a level of the second game with nothing on it but what it has from the first. */
	class FHostLevel
	{
	public:
		/** The players stand on this row from Column on, and the floor is the one below. */
		static constexpr int32 Row = 30;
		static constexpr int32 Column = 100;
		static constexpr int32 TileSize = Jazz2::TileSize;
		static constexpr int32 Pixel = 0x10000;

		FHostLevel(const FJazz2Game& InGame, std::vector<FHostKind> InKinds = {{}}, int32 InWidth = 240, int32 InHeight = 50)
			: Game(InGame), Kinds(std::move(InKinds)), Width(InWidth)
		{
			Head.Model = {EEdition::Jazz2, "castle1.j2l"};
			TResult<Jazz2::FLevelFile> Begun = Episodes::BeginSecond(Game.Folder, Head);
			REQUIRE(Begun);
			Beginning = std::move(Begun.Value());
			Drawn = Beginning;
			Episodes::Resize(Drawn, Jazz2::PlayLayer, Width, InHeight);
			std::ranges::transform(Drawn.Layers, Tiles.begin(), [this](const Jazz2::FLayer& Layer) { return Episodes::TilesOf(Drawn, Layer); });
			Across = Episodes::CellsKept(Width, false);
			const TResult<std::vector<uint8>> File = Game.Folder.Read(Beginning.Tileset);
			REQUIRE(File);
			const TResult<Jazz2::FTileset> Tileset = Jazz2::ReadTileset(File.Value());
			REQUIRE(Tileset);
			const auto IsSolid = [](const Jazz2::FTile& Tile) { return std::ranges::all_of(Tile.Solid, [](uint32 Bits) { return Bits == ~0u; }); };
			const auto Solid = std::ranges::find_if(Tileset.Value().Tiles, IsSolid);
			REQUIRE(Solid != Tileset.Value().Tiles.end());
			Ground = static_cast<uint32>(Solid - Tileset.Value().Tiles.begin());
			for (int32 X = 0; X < Width; ++X)
			{
				Block(X, Row + 1);
			}
			constexpr uint32 AnyStart = 29;
			PutOwn(Column, Row, AnyStart);
			PutOwn(Column, Row, AnyStart + 1);
			PutOwn(Column, Row, AnyStart);
		}

		void Block(int32 X, int32 Y) { SetTile(X, Y, Ground); }
		void Open(int32 X, int32 Y) { SetTile(X, Y, 0); }
		/** One of the level's own. */
		void PutOwn(int32 X, int32 Y, uint32 Word) { Drawn.Events[static_cast<std::size_t>(Y * Width + X)] = Word; }
		/** A thing of the first game's by the level that has it. */
		void Put(int32 X, int32 Y, std::string_view Level, int32 Number)
		{
			REQUIRE(Number != 0);
			const Episodes::FThingSource Source{*Episodes::ReadGameLevel(Level), Number};
			const auto Known = std::ranges::find_if(Sources, [&Source](const auto& Each) { return Each.second == Source; });
			const uint32 Its = Known != Sources.end() ? Known->first : Episodes::FirstBroughtThing + static_cast<uint32>(Sources.size());
			Sources.emplace(Its, Source);
			PutOwn(X, Y, Its | Episodes::OtherGameMark);
		}

		/** Writes it as a level's text, and builds what the game is given of that. */
		void Begin(int32 Difficulty = 1)
		{
			Episodes::SetTiles(Drawn, Tiles);
			Episodes::FLevelText Text;
			Episodes::WriteHead(Head, Text);
			Episodes::PutInto(Text, Drawn, Beginning);
			Episodes::WriteSources(Sources, Text);
			const auto Others = [](EEdition Edition)
			{
				const FInstalledEdition* const Found = PlayerGames().Find(Edition);
				return Found != nullptr ? std::optional(*Found) : std::nullopt;
			};
			TResult<Episodes::FSecondBuild> Built = Episodes::BuildSecond(Game.Folder, Episodes::FLevelText(Text.Write("")), {}, Others);
			REQUIRE(Built);
			Unread = Built.Value().Unread;
			const Jazz2::EGameMode Mode = Kinds.size() > 1 ? Jazz2::EGameMode::Cooperative : Jazz2::EGameMode::Single;
			World = LoadLevel(Game, "castle1", Mode, Difficulty, static_cast<int32>(Kinds.size()), [&](Jazz2::FLevelFile& Level) { Level = std::move(Built.Value().Level); });
			if (std::ranges::any_of(Kinds, [](const FHostKind& Kind) { return Kind.Character == Jazz2::Character::FirstJazz; }))
			{
				static const std::shared_ptr<const Jazz2::FFirstJazz> Jazz = InviteFirstJazz(Game);
				World.Bank.Add(Jazz2::Character::FirstJazz, Jazz2::PicturesOf(Jazz));
				World.FirstJazz = Jazz;
			}
			World.Style = Kinds.front().Style;
			std::vector<Jazz2::FEntrant> Entrants;
			std::ranges::transform(Kinds, std::back_inserter(Entrants), [](const FHostKind& Kind) { return Jazz2::FEntrant{Kind.Character}; });
			*State = {};
			Jazz2::BeginLevel(World, *State, Entrants);
			// Nothing can happen to anybody in their first moments, and then they are in each other's way.
			std::ranges::for_each(State->Players, [](Jazz2::FPlayer& P) { P.Invincible = P.Blinking = 0; });
			for (std::size_t Index = 1; Index < Kinds.size(); ++Index)
			{
				State->Players[Index].X += static_cast<int32>(Index) * 2 * TileSize * Pixel;
			}
		}

		/** Of the floor's tiles only so many rows are solid, from one on. */
		void ShapeFloor(int32 From, int32 Rows)
		{
			for (int32 Each = 0; Each < TileSize; ++Each)
			{
				World.SolidRows[static_cast<std::size_t>(Ground * TileSize + Each)] = Each >= From && Each < From + Rows ? ~0u : 0u;
			}
		}

		void Step(const Jazz2::FPlayerInput& Input = {}, int32 Count = 1)
		{
			for (int32 Left = Count; Left > 0; --Left)
			{
				Jazz2::StepGame(World, *State, Output, std::span(&Input, 1));
			}
		}
		void StepAll(std::span<const Jazz2::FPlayerInput> Inputs) { Jazz2::StepGame(World, *State, Output, Inputs); }
		/** Steps until something holds; whether it came to that. */
		template <typename THolds>
		bool StepUntil(THolds Holds, const Jazz2::FPlayerInput& Input = {}, int32 Most = 700)
		{
			for (int32 Left = Most; Left > 0; --Left)
			{
				if (Holds())
				{
					return true;
				}
				Step(Input);
			}
			return Holds();
		}

		Jazz2::FPlayer& Player(int32 Index = 0) { return State->Players[static_cast<std::size_t>(Index)]; }
		void PutAt(int32 TileX, int32 TileY)
		{
			Player().X = (TileX * TileSize + TileSize / 2) * Pixel;
			Player().Y = (TileY * TileSize + 12) * Pixel;
		}
		int32 X(int32 Index = 0) { return Player(Index).X / Pixel; }
		int32 Y(int32 Index = 0) { return Player(Index).Y / Pixel; }
		/** How many of the first game's things are awake whose event Is holds for. */
		template <typename TIs>
		int32 CountOf(TIs Is) const
		{
			int32 Count = 0;
			for (const Guests::FFirstRegion& Region : State->First.Regions)
			{
				for (std::size_t Index = 0; Index < Region.Play.Objects.size(); ++Index)
				{
					Count += Region.Play.ObjectUsed[Index] != 0 && Is(Region.Play.Objects[Index]) ? 1 : 0;
				}
			}
			return Count;
		}

		const FJazz2Game& Game;
		std::vector<FHostKind> Kinds;
		Episodes::FLevelHead Head;
		Jazz2::FLevelFile Beginning;
		Jazz2::FLevelFile Drawn;
		std::array<std::vector<uint32>, Jazz2::LayerCount> Tiles;
		Episodes::FThingSources Sources;
		int32 Width;
		int32 Across = 0;
		uint32 Ground = 0;
		int32 Unread = 0;
		Jazz2::FPlayWorld World;
		std::unique_ptr<Jazz2::FPlayState> State = std::make_unique<Jazz2::FPlayState>();
		Jazz2::FPlayOutput Output;

	private:
		void SetTile(int32 X, int32 Y, uint32 Tile) { Tiles[Jazz2::PlayLayer][static_cast<std::size_t>(Y * Across + X)] = Tile; }
	};
}
