#pragma once

#include "Jazz1/Formats/HighScores.h"
#include "Jazz1/Formats/SavedName.h"
#include "Jazz1/Sound/SoundFiles.h"
#include "Presentation/ColouredPicture.h"

#include <memory>
#include <optional>
#include <string>

namespace Carrotus::Jazz1
{
	/** Where games can be saved. The original has as many slots as are seen at once, without numbers, and begins with the first whenever it lists them. */
	struct FSlots
	{
		static constexpr int32 Originals = 4;

		int32 Count = Originals;
		/** So many of the first ones hold all that has been saved, and no fewer than the original has. */
		int32 InUse = Originals;
		/** Where the player saved or loaded the last time. */
		int32 Latest = 0;
		/** There are pictures of what was seen. */
		bool bHavePictures = false;

		bool AreNumbered() const { return Count > Originals; }
	};

	/** What the menus ask of whoever shows them. */
	class IMenuHost
	{
	public:
		virtual ~IMenuHost() = default;

		virtual void StartSound(EMenuSound Sound) = 0;
		/** One of the effects of the level that was played last, by its number; none where none was. */
		virtual void StartLevelSound(uint8 Sound) = 0;

		virtual FHighScores HighScores() = 0;
		/** Holds until the program ends: whoever gives no name to their score sees it only so long. */
		virtual void SetHighScores(const FHighScores& Scores) = 0;
		/** Writes them down; false where they cannot be written. */
		virtual bool SaveHighScores() = 0;

		virtual FSlots Slots() const { return {}; }
		/** What a saved game is called; nothing where there is none in the slot. */
		virtual std::optional<FSavedName> SavedGame(int32 Slot) = 0;
		/** What the game that is played now is called if the player gives it no name; nothing where it has none then, as in the original. */
		virtual std::string NameForNow() const { return {}; }
		/** What was seen when it was saved, as large as FSavedMoment has it. */
		virtual std::shared_ptr<const FColouredPicture> PictureOfSaved(int32) { return nullptr; }
	};
}
