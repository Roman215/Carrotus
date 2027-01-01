#pragma once

#include "Jazz1/Formats/BroughtArt.h"
#include "Jazz1/Formats/Level.h"
#include "Library/Editions.h"

#include <array>
#include <map>
#include <optional>
#include <utility>

namespace Carrotus::Episodes
{
	/** The things that are let go by their numbers, whatever a level has there: air from under water, and the companions of two bosses. */
	inline constexpr std::array<std::size_t, 3> LetGoByNumber{0x04, 0x12, 0x74};

	/** A level of the first game with the pictures of its world. */
	struct FWorldlyLevel
	{
		Jazz1::FLevel Level;
		Jazz1::FSpriteSet Sprites;
		FColourSet Colours{};
	};

	/** Whether a thing of a level can do in another what it does at home: some need blocks, places or others of its kind that only their own level has. */
	bool CanTravel(const Jazz1::FEvent& Event, const Jazz1::FLevel& Goal);
	/** The same for any level of the second game. */
	bool CanGoToSecondGame(const Jazz1::FEvent& Event);

	/**
	 * Brings things of other levels into one, each with its animations, sprites, shots, sounds and ways through the air. All of these get
	 * numbers that the level has no use for, but where it has the very same at the same number, that will do.
	 */
	class FThingCarrier
	{
	public:
		/** Goal is as its file has it, but for what it will be brought. */
		explicit FThingCarrier(FWorldlyLevel& InGoal, EGame InPlayedIn = EGame::Jazz1);

		/** The number the thing has there from now on; nothing where no room is left for it. Home outlives the carrier. */
		std::optional<uint8> Bring(const FWorldlyLevel& Home, int32 Number);
		/** Gives the level the pictures of all it was brought. */
		void Finish();

	private:
		using FNumber = std::pair<const FWorldlyLevel*, int32>;
		using FNumbers = std::map<FNumber, uint16>;

		uint8 BringEvent(const FWorldlyLevel& Home, int32 Number);
		uint8 BringAnimation(const FWorldlyLevel& Home, uint8 Number);
		/** For what comes by itself or hangs on another: there number 0 stands for none. */
		uint8 BringEffect(const FWorldlyLevel& Home, uint8 Number) { return Number != 0 ? BringAnimation(Home, Number) : uint8{0}; }
		/** For one that is shown by its number alone, which has to fit into a byte. */
		uint8 BringSmallSprite(const FWorldlyLevel& Home, uint8 Number);
		uint16 BringSprite(const FWorldlyLevel& Home, uint16 Number);
		uint8 BringShotKind(const FWorldlyLevel& Home, uint8 Number);
		uint8 BringPath(const FWorldlyLevel& Home, uint8 Number);
		uint8 BringSound(const FWorldlyLevel& Home, uint8 Number);

		void AddPicture(const FWorldlyLevel& Home, std::size_t From, std::size_t Number);
		bool HasSameSprite(const FWorldlyLevel& Home, std::size_t Number) const;
		bool HasSameAnimation(const FWorldlyLevel& Home, uint8 Number, int32 Links = 0) const;
		void NoteUse(const Jazz1::FEvent& Event);

		/** Nothing is left of something a thing needs. */
		uint8 Lack()
		{
			bHasRoom = false;
			return 0;
		}

		FWorldlyLevel& Goal;
		/** Whose level it is part of. */
		EGame PlayedIn;
		Jazz1::FBroughtArt Art;
		bool bHasRoom = true;
		FNumbers Events;
		FNumbers Animations;
		FNumbers Sprites;
		FNumbers SmallSprites;
		FNumbers ShotKinds;
		FNumbers Paths;
		std::array<bool, Jazz1::EventCount> EventsUsed{};
		std::array<bool, Jazz1::ShotKindCount> ShotKindsUsed{};
		/** Kinds of shots by the number of a behaviour: things that behave so burst as shots of the kind do when they are hit. */
		std::array<bool, Jazz1::ShotKindCount> BehavioursUsed{};
		std::array<bool, Jazz1::PathCount> PathsUsed{};
		std::array<bool, 256> SpritesUsed{};
	};
}
