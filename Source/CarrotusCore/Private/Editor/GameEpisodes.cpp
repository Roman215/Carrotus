#include "Editor/GameEpisodes.h"

#include "Episodes/LevelBuild.h"
#include "Guests/Planets.h"
#include "Jazz1/Menus/MenuArt.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz2/Shell/EpisodeList.h"
#include "Jazz2/Shell/GameFiles.h"
#include "Mods/OwnFolders.h"

#include <algorithm>
#include <functional>
#include <map>
#include <set>

namespace Carrotus::Editor
{
	namespace
	{
		/** The first game's names are all in capitals. */
		std::string InWords(std::string Name)
		{
			bool bBeginsWord = true;
			for (char& Letter : Name)
			{
				Letter = Letter >= 'A' && Letter <= 'Z' && !bBeginsWord ? static_cast<char>(Letter + 'a' - 'A') : Letter;
				bBeginsWord = Letter == ' ';
			}
			return Name;
		}

		/** Letters and digits alone, in small. */
		std::string KeyOf(std::string_view Name)
		{
			std::string Key;
			for (const char Letter : Name)
			{
				const char Small = Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter + 'a' - 'A') : Letter;
				Key += (Small >= 'a' && Small <= 'z') || (Small >= '0' && Small <= '9') ? std::string(1, Small) : std::string();
			}
			return Key;
		}

		/** A level on the way through an episode: Id is what the game's own levels know it by. */
		struct FStop
		{
			std::string Id;
			std::string World;
			std::string Name;
			std::string File;
			std::string Next;
			std::string Secret;
			bool bIsSecret = false;
		};
		using FReadStop = std::function<std::optional<FStop>(const std::string& Id)>;

		/** Follows the way from a level to the end, and then each secret way to where it comes back. */
		std::vector<FStop> Follow(std::string First, const FReadStop& Read)
		{
			constexpr std::size_t Most = 90;
			std::vector<FStop> Way;
			std::set<std::string> Known;
			const auto Walk = [&](std::string Id, std::vector<FStop>& Out, bool bIsSecret)
			{
				while (!Id.empty() && Known.size() < Most && !Known.contains(Id))
				{
					std::optional<FStop> Stop = Read(Id);
					if (!Stop)
					{
						return;
					}
					Known.insert(Id);
					Stop->bIsSecret = bIsSecret;
					Id = Stop->Next;
					Out.push_back(std::move(*Stop));
				}
			};
			Walk(std::move(First), Way, false);
			for (std::size_t At = 0; At < Way.size(); ++At)
			{
				if (!Way[At].Secret.empty() && !Known.contains(Way[At].Secret))
				{
					std::vector<FStop> Side;
					Walk(Way[At].Secret, Side, true);
					std::ranges::for_each(Side, [&](FStop& Stop) { Stop.World = Way[At].World; });
					Way.insert(Way.begin() + static_cast<std::ptrdiff_t>(At) + 1, Side.begin(), Side.end());
				}
			}
			return Way;
		}

		/** What the level of a stop says of itself in an own episode with this way. */
		Episodes::FLevelHead HeadOf(const std::vector<FStop>& Way, std::size_t At, EEdition Edition, const std::map<std::string, std::string>& Keys)
		{
			const auto KeyAt = [&Keys](const std::string& Id) { const auto Found = Keys.find(Id); return Found != Keys.end() ? Found->second : std::string(); };
			const FStop& Stop = Way[At];
			Episodes::FLevelHead Head{.Model = {Edition, Stop.File}, .bBeginsEmpty = false, .Name = Stop.Name, .bIsSecret = Stop.bIsSecret};
			const auto After = std::find_if(Way.begin() + static_cast<std::ptrdiff_t>(At) + 1, Way.end(), [](const FStop& Other) { return !Other.bIsSecret; });
			const std::string Usual = After != Way.end() ? KeyAt(After->Id) : std::string();
			const std::string Next = KeyAt(Stop.Next);
			Head.Next = Next == Usual ? std::string() : Next.empty() ? std::string(Episodes::EndOfEpisode) : Next;
			const std::string Secret = KeyAt(Stop.Secret);
			Head.Secret = Secret == Next ? std::string() : Secret;
			return Head;
		}

		std::vector<FGameWorld> WorldsOf(const std::vector<FStop>& Way, EEdition Edition, const std::function<std::string(const FStop&)>& KeyFor)
		{
			std::map<std::string, std::string> Keys;
			std::set<std::string> Taken;
			for (const FStop& Stop : Way)
			{
				const std::string First = KeyFor(Stop);
				std::string Key = First;
				for (int32 Number = 2; Taken.contains(Key); ++Number)
				{
					Key = First + "-" + std::to_string(Number);
				}
				Taken.insert(Key);
				Keys.emplace(Stop.Id, Key);
			}
			std::vector<FGameWorld> Worlds;
			for (std::size_t At = 0; At < Way.size(); ++At)
			{
				if (Worlds.empty() || Worlds.back().Name != Way[At].World)
				{
					Worlds.push_back({Way[At].World, {}});
				}
				Worlds.back().Stages.push_back({Keys[Way[At].Id], HeadOf(Way, At, Edition, Keys)});
			}
			return Worlds;
		}

		TResult<Jazz1::FMenuArt> ReadMenus(const FInstalledEdition& Installed, const FGameFolder& Folder)
		{
			const TResult<std::vector<uint8>> Program = Folder.Read(Installed.Program.filename().string());
			return Program ? Jazz1::LoadMenuArt(Folder, Program.Value()) : TResult<Jazz1::FMenuArt>(Program.Error());
		}

		std::string NameOfWorld(const FGameFolder& Folder, int32 World)
		{
			const std::optional<Jazz1::FPlanet> Planet = Jazz1::LoadPlanet(Folder, World);
			return Planet ? InWords(Planet->Name) : "World " + std::to_string(World);
		}

		std::vector<FGameWorld> ReadFirst(const FInstalledEdition& Installed, const FGameEpisode& Episode)
		{
			const FGameFolder Folder = Installed.Files();
			const TResult<Jazz1::FMenuArt> Menus = ReadMenus(Installed, Folder);
			if (!Menus)
			{
				return {};
			}
			const Jazz1::FEpisode& Begins = Menus.Value().Episodes[static_cast<std::size_t>(std::atoi(Episode.Key.c_str()))];
			constexpr int32 WorldsInARow = 3;
			const auto IsOfEpisode = [&Begins](int32 World) { return World == Begins.LastWorld || (World >= Begins.FirstWorld && World < Begins.FirstWorld + WorldsInARow); };
			const FReadStop Read = [&](const std::string& Id) -> std::optional<FStop>
			{
				const std::optional<Episodes::FFirstPlace> Place = Episodes::FirstPlaceOf(Id);
				const TResult<std::vector<uint8>> Bytes = Place && IsOfEpisode(Place->World) ? Folder.Read(Id) : TResult<std::vector<uint8>>(MakeError("no level of the episode"));
				const TResult<Jazz1::FLevel> Level = Bytes ? Jazz1::ReadLevel(Bytes.Value(), Place->Level, Place->World) : TResult<Jazz1::FLevel>(Bytes.Error());
				if (!Level)
				{
					return std::nullopt;
				}
				FStop Stop{.Id = Id, .World = NameOfWorld(Folder, Place->World), .File = Mods::InSmall(Id), .Next = Jazz1::LevelFile(Level->NextWorld, Level->NextLevel)};
				const auto Exit = std::ranges::find(Level->Events, Jazz1::ObjectKind::Exit, &Jazz1::FEvent::Kind);
				if (Exit != Level->Events.end())
				{
					Stop.Secret = Jazz1::LevelFile(Exit->B, Exit->A);
				}
				return Stop;
			};
			std::vector<FStop> Way = Follow(Jazz1::LevelFile(Begins.FirstWorld, 0), Read);
			std::map<std::string, int32> Numbers;
			for (FStop& Stop : Way)
			{
				const bool bIsOnly = std::ranges::count_if(Way, [&Stop](const FStop& Other) { return Other.World == Stop.World && !Other.bIsSecret; }) == 1;
				Stop.Name = Stop.World + (Stop.bIsSecret ? std::string(" Secret") : bIsOnly ? std::string() : " " + std::to_string(++Numbers[Stop.World]));
			}
			return WorldsOf(Way, Installed.Edition, [](const FStop& Stop) { return KeyOf(Stop.Name); });
		}

		std::vector<FGameWorld> ReadSecond(const FInstalledEdition& Installed, const FGameEpisode& Episode, const FPlanets& Planets)
		{
			const FGameFolder Folder = Installed.Files();
			const auto Episodes = Jazz2::ReadEpisodes(Folder, Installed.Edition == EEdition::ChristmasChronicles, {});
			const auto Begins = std::ranges::find(Episodes, Episode.Key, &Jazz2::FEpisode::File);
			if (Begins == Episodes.end())
			{
				return {};
			}
			const FReadStop Read = [&](const std::string& Id) -> std::optional<FStop>
			{
				const std::string File = Jazz2::WithEnding(Id, ".j2l");
				const TResult<std::vector<uint8>> Bytes = Id.starts_with("end") ? TResult<std::vector<uint8>>(MakeError("the end")) : Folder.Read(File);
				const TResult<Jazz2::FLevelFile> Level = Bytes ? Jazz2::ReadLevelFile(Bytes.Value()) : TResult<Jazz2::FLevelFile>(Bytes.Error());
				if (!Level)
				{
					return std::nullopt;
				}
				const std::string World = InWords(Planets.Find(Level->Tileset, Level->Name).Planet.Name);
				return FStop{.Id = Id, .World = World, .Name = Jazz2::PlainName(Level->Name), .File = File, .Next = Jazz2::LevelKey(Level->NextLevel), .Secret = Jazz2::LevelKey(Level->SecretLevel)};
			};
			return WorldsOf(Follow(Jazz2::LevelKey(Begins->Content.FirstLevel), Read), Installed.Edition, [](const FStop& Stop) { return Stop.Id; });
		}
	}

	std::vector<FGameEpisode> ListEpisodes(const FInstalledEdition& Installed)
	{
		const FGameFolder Folder = Installed.Files();
		std::vector<FGameEpisode> All;
		if (EditionOf(Installed.Edition).Game == EGame::Jazz1)
		{
			const TResult<Jazz1::FMenuArt> Menus = ReadMenus(Installed, Folder);
			for (std::size_t Number = 0; Menus && Number < Jazz1::FMenuArt::BonusEpisode; ++Number)
			{
				if (Menus.Value().Episodes[Number].bIsThere)
				{
					All.push_back({Installed.Edition, std::to_string(Number), InWords(Menus.Value().Words.Episodes[Number]), Mods::InSmall(Jazz1::LevelFile(Menus.Value().Episodes[Number].FirstWorld, 0))});
				}
			}
			return All;
		}
		for (const Jazz2::FEpisode& Episode : Jazz2::ReadEpisodes(Folder, Installed.Edition == EEdition::ChristmasChronicles, {}))
		{
			if (!Episode.bIsHome)
			{
				All.push_back({Installed.Edition, Episode.File, Jazz2::PlainName(Episode.Content.Name), Jazz2::WithEnding(Episode.Content.FirstLevel, ".j2l")});
			}
		}
		return All;
	}

	std::vector<FGameWorld> ReadWorlds(const FInstalledEdition& Installed, const FGameEpisode& Episode, const FPlanets& Planets)
	{
		return EditionOf(Installed.Edition).Game == EGame::Jazz1 ? ReadFirst(Installed, Episode) : ReadSecond(Installed, Episode, Planets);
	}

	std::vector<Episodes::FGameLevel> AllLevels(const FInstalledEdition& Installed)
	{
		const bool bIsFirst = EditionOf(Installed.Edition).Game == EGame::Jazz1;
		std::vector<Episodes::FGameLevel> All;
		for (const std::string& File : Installed.Files().Names(bIsFirst ? "" : ".j2l"))
		{
			if (!bIsFirst || Episodes::FirstPlaceOf(File))
			{
				All.push_back({Installed.Edition, Mods::InSmall(File)});
			}
		}
		return All;
	}

	std::vector<std::string> AllSongs(const FGameFolder& Folder, EGame Game) { return Folder.Names(Game == EGame::Jazz1 ? ".psm" : ".j2b"); }
}
