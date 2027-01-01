#pragma once

#include "Foundation/Types.h"
#include "Sound/Wave.h"

#include <memory>
#include <span>

namespace Carrotus::Sound
{
	/** A song on its way. */
	class ISongPlay
	{
	public:
		virtual ~ISongPlay() = default;

		/** Fills Out with its next frames, left and right in turn; false once it is over. */
		virtual bool Next(std::span<int16> Out) = 0;
	};

	/** A song of a kind the game does not know, heard in the place of one of its own. */
	class IOtherSong
	{
	public:
		virtual ~IOtherSong() = default;

		/** From its beginning, at so many frames a second: once, or on and on. */
		virtual std::unique_ptr<ISongPlay> Play(int32 Rate, bool bLoops) const = 0;
	};

	/** A recorded one. It goes on from where its loop says, or else begins again. */
	CARROTUSCORE_API std::shared_ptr<const IOtherSong> SongOf(FWave Wave);
}
