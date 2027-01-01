#pragma once

#include "Jazz1/Play/Annex.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz1/Sound/SoundBoard.h"
#include "Settings/PlayerSettings.h"

#include <mutex>
#include <optional>

namespace Carrotus::Jazz1
{
	/** Who plays for each of the players; none while Jazz plays as he always has. */
	using FShellGuests = std::array<std::shared_ptr<IGuest>, FParty::Most>;

	/** What the shell lets be heard. The game asks for it in its steps, and another thread may take the sound that comes of it. */
	class FShellSound
	{
	public:
		explicit FShellSound(const FSoundOptions& Options);

		/** Takes new volumes; another kind of sound begins the song anew. */
		void SetOptions(const FSoundOptions& Options);
		const FSoundOptions& Options() const { return Chosen; }

		/** Loads nothing by itself: the song takes the place of the one before and is still. */
		void SetSong(std::shared_ptr<const FSong> NewSong);
		void SetSounds(std::shared_ptr<const FSoundSet> NewSounds);
		const std::shared_ptr<const FSoundSet>& Sounds() const { return SoundsNow; }
		/** Whose voices are heard besides, and the second game's things that a level has. */
		void SetGuests(FShellGuests NewGuests, std::shared_ptr<IAnnex> NewAnnex = nullptr);

		void StartSong();
		/** It is this song that is heard. */
		bool IsPlaying(const std::shared_ptr<const FSong>& Which);
		/** Ends everything at once. */
		void Silence();
		bool IsSongPlaying();
		void SetPace(EMusicPace Pace, bool bKeepsTempo = false);
		void StartEffect(uint8 Sound);
		void StartEffect(const FSoundStart& Start);
		void FadeOut(const FSoundBoard::FFade& Fade);
		/** Fades by itself, step after step, until all is still or a song starts. */
		void FadeAway(const FSoundBoard::FFade& Fade) { Leaving = Fade; }
		bool IsFadingAway() const { return Leaving.has_value(); }
		/** Everything stops where it is, to go on from there. */
		void Hold(bool bHolds);

		/** What the keys and the lines for the volumes do: a little louder or softer. Music that cannot get softer ends, and starts anew when it is louder. */
		void TurnMusic(bool bLouder);
		void TurnEffects(bool bLouder);
		/** Ends the song, or starts it anew. */
		void ToggleSong();

		/** After each step of the shell. */
		void Step();
		/** From any thread. */
		void Render(std::span<int16> Out);

	private:
		void MakeBoard();
		void RenderBoard(std::span<int16> Out);
		/** Sets both, and ends what a fade has done to them. */
		void SetVolumes();
		void SetEffectVolume();

		FSoundOptions Chosen;
		std::shared_ptr<const FSong> Song;
		std::shared_ptr<const FSoundSet> SoundsNow;
		FShellGuests Guests;
		std::shared_ptr<IAnnex> Annex;
		std::optional<FSoundBoard::FFade> Leaving;

		std::mutex Lock;
		std::optional<FSoundBoard> Board;
		bool bHeld = false;
		/** The sound card's own frame that is heard, and how far the next one is, in parts of a second. */
		std::array<int16, 2> Heard{};
		int32 ToNext = 0;
	};
}
