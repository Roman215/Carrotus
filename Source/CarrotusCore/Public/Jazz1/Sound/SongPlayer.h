#pragma once

#include "Jazz1/Formats/Song.h"
#include "Jazz1/Sound/VoiceMixer.h"

#include <array>

namespace Carrotus::Jazz1
{
	/** Plays a song a tick at a time on a mixer's voices, which it shares with the effects. A plain value. */
	class FSongPlayer
	{
	public:
		/** What the original starts songs with, and goes back to after the faster music of fast feet, whatever the song asks for. */
		static constexpr uint8 UsualTempo = 125;

		/** Begins a song, which has to outlast its playing and to have a sound at least. The voices of the one before are free already. */
		void Start(const FSong& InSong);
		/** The next tick; false where the song has ended. */
		bool Tick(FVoiceMixer& Mixer);

		void SetTempo(uint8 Tempo);
		void SetRate(int32 Ticks) { TickRate = Ticks; }
		int32 TicksInASecond() const { return TickRate; }

	private:
		/** A channel, which plays one note at a time. */
		struct FChannel
		{
			/** Rate of an instrument nobody has given one. */
			static constexpr uint32 UsualRate = 0x2100;
			static constexpr uint8 Muted = 0x01;
			static constexpr uint8 Around = 0x02;
			static constexpr uint8 InTheMiddle = 0x04;

			/** What this row says; a parameter stays until there is another. */
			uint8 Note = 0;
			ESongEffect Effect = ESongEffect::None;
			uint8 Parameter = 0;

			uint8 Instrument = 0;
			uint8 LastNote = 0;
			uint8 Marks = 0;
			uint8 Volume = 0;
			/** What its volumes are a share of. */
			uint8 WholeVolume = 0xff;
			uint8 Voice = FVoiceMixer::NoVoice;
			int8 Place = 0;
			uint32 Rate = UsualRate;
			/** The sample an instrument was last started at. */
			uint32 LastWithin = 0;
			/** A note's height, the less the higher. */
			uint16 Period = 0;
			uint16 GlideTo = 0;

			/** The last slide of the volume, the upper bit for up. */
			uint8 VolumeSlide = 0;
			uint8 GlideStep = 0;
			/** Speed in the upper half, depth in the lower. */
			uint8 Vibrato = 0;
			uint8 Tremolo = 0;
			int8 VibratoAt = 0;
			int8 TremoloAt = 0;
			/** The tremolo's shape in the upper half, the vibrato's in the lower. */
			uint8 Waves = 0;

			ESpread Spread() const
			{
				return (Marks & Around) != 0 ? ESpread::Around : (Marks & InTheMiddle) != 0 ? ESpread::Middle : ESpread::Placed;
			}
		};

		/** What a tick changes about a channel's voice. */
		struct FChange
		{
			static constexpr uint8 NoVolume = 0xff;

			uint8 Volume = NoVolume;
			uint16 Period = 0;
		};

		enum class EJump : uint8
		{
			None,
			ToLoop,
			ToNextPattern,
		};

		// The song's order and its rows.
		bool GoOn();
		bool FollowOrder();
		void StartPattern(uint16 Number, int32 FirstRow, int32 EndRow);
		void PlayRow(FVoiceMixer& Mixer);
		void StepChannels(FVoiceMixer& Mixer);

		// Notes.
		FChange PlayCell(FChannel& Channel, const FSongCell& Cell, FVoiceMixer& Mixer);
		FChange StartNote(FChannel& Channel, FChange Change, bool bNewInstrument, FVoiceMixer& Mixer);
		const FWave& WaveOf(const FChannel& Channel) const;
		uint16 PeriodOf(uint8 Note, uint32 Rate) const;
		void Hand(const FChannel& Channel, const FChange& Change, FVoiceMixer& Mixer) const;

		// Effects.
		FChange BeginEffect(FChannel& Channel, FChange Change, FVoiceMixer& Mixer);
		FChange ContinueEffect(FChannel& Channel, FVoiceMixer& Mixer);
		static uint8 SlideVolume(FChannel& Channel, bool bUp);
		static uint16 SlidePeriod(FChannel& Channel, bool bUp);
		static uint16 Glide(FChannel& Channel, uint8 Parameter);
		uint16 Vibrate(FChannel& Channel, uint8 Parameter) const;
		uint8 Tremble(FChannel& Channel) const;
		uint16 Arpeggiate(const FChannel& Channel) const;
		FChange Cut(FChannel& Channel, FChange Change) const;
		FChange StrikeLate(const FChannel& Channel, FChange Change, FVoiceMixer& Mixer) const;
		void StrikeAgain(const FChannel& Channel, FVoiceMixer& Mixer) const;
		void LoopRows(uint8 Count);

		const FSong* Song = nullptr;
		std::array<FChannel, FSong::MaxChannels> Channels{};
		/** Which of the song's sounds an instrument is. */
		std::array<uint8, 256> WaveNumbers{};

		std::size_t Command = 0;
		uint16 Pattern = 0;
		int32 Row = 0;
		int32 EndRow = 0;
		uint8 Speed = 1;
		uint8 TickOfRow = 0;
		int32 TickRate = 1;
		EJump Jump = EJump::None;
		int32 LoopRow = 0;
		uint8 LoopsLeft = 0;
		/** Rows' lengths a row is held for: the one playing, and one that has just asked. */
		uint8 Held = 0;
		uint8 Hold = 0;
	};
}
