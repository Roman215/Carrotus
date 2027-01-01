#pragma once

#include "Jazz2/Sound/Module.h"
#include "Jazz2/Sound/SampleVoice.h"

#include <array>

namespace Carrotus::Jazz2
{
	/** How far a note is along one of its instrument's lines. */
	struct FEnvelopeWalk
	{
		static constexpr uint16 Whole = 0x7fff;

		int16 Value = 0;
		int16 Step = 0;
		uint16 Time = 0;
		uint8 Point = 0;
		/** What is left of it since the note was let go. */
		uint16 Fade = 0;
	};

	/** What a channel of a song plays, and how it moves. */
	struct FModuleChannel
	{
		FSampleVoice Voice;
		/** Of the note it played last; nothing before the first. */
		const FModuleSample* Sample = nullptr;
		const FArticulation* Articulation = nullptr;
		/** Counted from 0. */
		uint8 Note = 0;
		uint8 Instrument = 0;
		uint32 Rate = 0;
		/** Up to 7fffh: what it is set to, and with the trembling. */
		uint16 Volume = 0;
		uint16 VolumeNow = 0;
		/** From 0 on the left to 7fffh on the right; FPan::Around may be added. */
		uint16 Pan = 0;
		/** Its height, in what the song keeps heights in, and the same with all that moves it. */
		uint16 Period = 0;
		uint16 PeriodNow = 0;
		/** Where it slides to, and how far in a small step. */
		uint16 GlideTarget = 0;
		uint16 GlideSpeed = 0;
		int16 Arpeggio = 0;
		FTremble Vibrato;
		FTremble Tremolo;
		uint16 VibratoPhase = 0;
		uint16 TremoloPhase = 0;
		FEnvelopeWalk VolumeWalk;
		FEnvelopeWalk PitchWalk;
		FEnvelopeWalk PanWalk;
		/** What effects without a parameter of their own go on with. */
		uint8 GlideMemory = 0;
		uint8 VibratoMemory = 0;
		uint8 TremoloMemory = 0;
		uint8 StartMemory = 0;
		uint8 Effect = 0;
		uint8 Parameter = 0;

		/** Its loudness on either side; Volume, up to 7fffh, is that of the whole song. */
		CARROTUSCORE_API FSideLevels Levels(int32 SongVolume) const;
	};

	/**
	 * Plays a song just as the original does, tick by tick and with sixteen small steps to each. A plain value: it reads the song it
	 * is given, which has to outlast it.
	 */
	class FModulePlayer
	{
	public:
		static constexpr uint8 UsualSpeed = 48;
		static constexpr uint8 UsualTempo = 120;

		/** Where a song is. */
		struct FPlace
		{
			/** In the order; 255 before the first. */
			uint8 Entry = 0xff;
			/** The rows of the pattern that are done. */
			int32 RowsDone = 0;
			/** Ticks since the row began. */
			uint16 Tick = 0;
		};

		explicit FModulePlayer(int32 InFramesInSecond) : FramesInSecond(InFramesInSecond) {}

		/** Takes a song and has it stand before its beginning; nothing for none. */
		CARROTUSCORE_API void SetModule(const FModule* NewModule);
		/** Goes on where it was. */
		CARROTUSCORE_API void Start();
		CARROTUSCORE_API void Pause();
		/** After the row that comes next the song goes on with the second entry of its order. */
		CARROTUSCORE_API void GoToSecondEntry();
		/** Whether it begins anew after its end. */
		CARROTUSCORE_API void SetLoops(bool bInLoops) { bLoops = bInLoops; }

		/** Goes a tick on; does nothing while it pauses or is over. */
		CARROTUSCORE_API void Tick();
		/** Moves what sounds; goes on in a pause. */
		CARROTUSCORE_API void SmallStep();

		/** Whether ticks go on. What sounded at the end of a song sounds on after it. */
		bool IsPlaying() const { return bPlays; }
		bool IsHeard() const { return bHeard; }
		const FPlace& Place() const { return At; }
		/** Ticks a row. */
		uint8 Speed() const { return TicksInRow; }
		/** Five for every two ticks in a second. */
		uint8 Tempo() const { return TempoNow; }
		std::span<FModuleChannel> Channels() { return std::span(Voices).first(ChannelCount); }
		std::span<const FModuleChannel> Channels() const { return std::span(Voices).first(ChannelCount); }

	private:
		bool GoOn();
		void PlayRow();
		void PlayCell(const FModuleCell& Cell);
		void PlayNote(FModuleChannel& Channel, const FModuleCell& Cell);
		void NextPattern();

		void Strike(FModuleChannel& Channel, bool bAnew);
		void SetPeriodNow(FModuleChannel& Channel, uint32 Period);
		uint32 PeriodOf(int32 Note, uint32 Rate) const;

		void DoEffects();
		void DoEffect(FModuleChannel& Channel);
		void DoFineEffect(FModuleChannel& Channel);
		void GoTo(uint8 Entry);
		void LoopRows(uint8 Times);
		void SetPace(uint8 Parameter);

		void Move(FModuleChannel& Channel);
		void Tremble(FModuleChannel& Channel);

		const FModule* Module = nullptr;
		const FModulePattern* Pattern = nullptr;
		int32 FramesInSecond = 0;
		std::array<FModuleChannel, FModule::MaxChannels> Voices{};
		std::size_t ChannelCount = 0;

		bool bPlays = false;
		bool bHeard = false;
		bool bLoops = true;
		FPlace At;
		uint8 TicksInRow = 0;
		uint8 TempoNow = UsualTempo;
		/** The pattern ends with the row that is played, and the next one begins this many rows down. */
		bool bLeavesPattern = false;
		int32 RowsToSkip = 0;
		/** How often a row is still held. */
		uint8 RowsHeld = 0;
		/** The row that a loop within a pattern goes back to, and how often it still does. */
		int32 LoopRow = 0;
		uint8 LoopsLeft = 0;
	};
}
