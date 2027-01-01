#include "Editor/FirstShelf.h"

#include "Editor/FirstStage.h"
#include "Editor/FirstThings.h"
#include "Episodes/ThingCarrier.h"
#include "Jazz1/Picture/PlayImages.h"
#include "Jazz1/Play/Waking.h"

#include <algorithm>
#include <set>

namespace Carrotus::Editor
{
	namespace
	{
		using Jazz1::FEvent;
		using Jazz1::FLevel;

		/** The same for things that are the same, though their levels may have other numbers for what they look like, shoot and sound like. */
		std::string WhatIs(const FLevel& Level, FEvent Event)
		{
			std::string Is;
			for (const uint8 Number : {Event.AnimationLeft, Event.AnimationRight})
			{
				const Jazz1::FAnimation& Animation = Level.Animations[Number & (Jazz1::AnimationCount - 1)];
				std::ranges::for_each(std::span(Animation.Sprites).first(std::min<std::size_t>(Animation.FrameCount, Animation.Sprites.size())), [&Is](uint16 Sprite) { Is += std::to_string(Sprite) + ' '; });
				Is += '/';
			}
			for (uint8 FEvent::*const Each : {&FEvent::RisingAnimation, &FEvent::AnimationLeft, &FEvent::AnimationRight, &FEvent::DeathLeft, &FEvent::DeathRight, &FEvent::ShootingLeft,
					 &FEvent::ShootingRight, &FEvent::ShotKind, &FEvent::Sound})
			{
				Event.*Each = 0;
			}
			const auto* const Bytes = reinterpret_cast<const char*>(&Event);
			return Is + std::string(Bytes, sizeof(Event));
		}

		/** Tables have some that come on no difficulty. */
		bool IsEverThere(const FEvent& Event)
		{
			constexpr uint8 LastWithDifficulty = 5;
			return Event.Difficulty <= LastWithDifficulty;
		}
	}

	void AddEntries(const FFirstStock& Stock, const Episodes::FGameLevel& From, const FAskThing& Asks, std::vector<FThingShelf::FEntry>& Entries)
	{
		const std::optional<Episodes::FFirstPlace> Place = Episodes::FirstPlaceOf(From.File);
		const TResult<std::vector<uint8>> File = Place ? Stock.Folder.Read(From.File) : TResult<std::vector<uint8>>(MakeError("no such level"));
		const TResult<FLevel> Level = File ? Jazz1::ReadLevel(File.Value(), Place->Level, Place->World) : TResult<FLevel>(File.Error());
		if (!Level)
		{
			return;
		}
		std::vector<FThingKind> Kinds = NameThings(Level.Value());
		std::erase_if(Kinds, [&](const FThingKind& Kind) { return Kind.Number > Jazz1::LastWakingEvent || !Asks(Level.Value(), static_cast<int32>(Kind.Number)); });
		if (Kinds.empty())
		{
			return;
		}
		TResult<Jazz1::FPlayWorld> World = Jazz1::LoadPlayWorld(Stock.Folder, Stock.Tables, Level.Value(), Place->World, Place->Level);
		const TResult<Jazz1::FPlayArt> Art = World ? Jazz1::LoadPlayArt(Stock.Folder, World.Value()) : TResult<Jazz1::FPlayArt>(World.Error());
		if (!Art)
		{
			return;
		}
		FFirstStage Stage(Stock.Tables, World.Value(), Art.Value());
		std::shared_ptr<const FColourSet> Colours;
		for (FThingKind& Kind : Kinds)
		{
			Kind.Picture = Stage.Look(Kind.Number);
			Colours = Colours != nullptr ? Colours : std::make_shared<const FColourSet>(Stage.Colours());
			Kind.Colours = Colours;
			const auto Number = static_cast<int32>(Kind.Number);
			Entries.push_back({std::make_shared<const FThingKind>(std::move(Kind)), {From, Number}, Level->Events[static_cast<std::size_t>(Number)]});
		}
	}

	std::vector<FThingShelf::FEntry> EntriesOf(const FFirstStock& Stock, const std::vector<Episodes::FGameLevel>& Levels)
	{
		std::vector<FThingShelf::FEntry> Entries;
		std::set<std::string> Known;
		const FAskThing IsNew = [&Known](const FLevel& Level, int32 Number)
		{
			const FEvent& Event = Level.Events[static_cast<std::size_t>(Number)];
			return Episodes::CanTravel(Event, Level) && IsEverThere(Event) && Known.insert(WhatIs(Level, Event)).second;
		};
		std::ranges::for_each(Levels, [&](const Episodes::FGameLevel& Level) { AddEntries(Stock, Level, IsNew, Entries); });
		std::ranges::stable_sort(Entries, {}, [](const FThingShelf::FEntry& Entry) { return std::pair(Entry.Kind->Group, !Entry.Kind->Picture.IsThere()); });
		return Entries;
	}
}
