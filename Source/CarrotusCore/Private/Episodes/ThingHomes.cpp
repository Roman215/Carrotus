#include "ThingHomes.h"

#include "Jazz1/Mods/GameArt.h"

#include <utility>

namespace Carrotus::Episodes
{
	namespace
	{
		std::unique_ptr<FWorldlyLevel> Open(const FGameFolder& Folder, const FGameLevel& Named)
		{
			const std::optional<FFirstPlace> Place = FirstPlaceOf(Named.File);
			const TResult<std::vector<uint8>> File = Place ? Folder.Read(Named.File) : TResult<std::vector<uint8>>(MakeError("not a level of the first game"));
			TResult<Jazz1::FLevel> Level = File ? Jazz1::ReadLevel(File.Value(), Place->Level, Place->World) : TResult<Jazz1::FLevel>(File.Error());
			if (!Level)
			{
				return nullptr;
			}
			auto Home = std::make_unique<FWorldlyLevel>();
			Home->Level = std::move(Level.Value());
			return FindArt(Folder, Place->World, *Home) ? std::move(Home) : nullptr;
		}
	}

	bool FindArt(const FGameFolder& Folder, int32 World, FWorldlyLevel& Of)
	{
		TResult<Jazz1::FSpriteSet> Sprites = Jazz1::LoadSprites(Folder, World);
		const TResult<Jazz1::FBlocks> Blocks = Jazz1::LoadBlocks(Folder, Jazz1::BlocksOf(Of.Level, World));
		if (!Sprites || !Blocks)
		{
			return false;
		}
		Of.Sprites = std::move(Sprites.Value());
		Of.Colours = Blocks->Colours;
		return true;
	}

	const FWorldlyLevel* FThingHomes::Find(const FGameLevel& Named)
	{
		const auto [Home, bIsNew] = Homes.try_emplace(WriteGameLevel(Named));
		if (bIsNew)
		{
			const std::optional<FGameFolder> Folder = Folders(Named.Edition);
			Home->second = Folder ? Open(*Folder, Named) : nullptr;
		}
		return Home->second.get();
	}
}
