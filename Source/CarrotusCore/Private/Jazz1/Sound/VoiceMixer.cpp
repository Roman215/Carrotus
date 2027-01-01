#include "Jazz1/Sound/VoiceMixer.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint32 FractionBits = 16;
		constexpr uint32 FractionMask = 0xffff;
		constexpr uint8 WholeVolume = 0x7f;

		constexpr int8 HardLeft = -127;
		constexpr int8 HardRight = 127;

		/** The original knows 32 volumes: the two lowest bits are of no effect. */
		constexpr int32 CoarseShift = 2;
		constexpr int32 CoarseVolumeBits = 5;
		/** Of a sum, how much is let through to the card's eight bits, in 256ths. */
		constexpr int32 Gain = 0xc0;
		/** Where a sum of nothing stands in the way from silence to the loudest the card can do. */
		constexpr int32 MiddleSum = 171;
		constexpr int32 MiddleSample = 0x80;

		int16 ToCard(int32 Sum)
		{
			const int32 Sample = std::clamp((Sum + MiddleSum) * Gain >> 8, 0, 0xff);
			return static_cast<int16>((Sample - MiddleSample) * 0x100);
		}

		int16 ToFineCard(int32 Sum)
		{
			// The same share as the original's, of samples and volumes that have eight bits more each.
			return static_cast<int16>(std::clamp((Sum * 3) >> 9, -0x8000, 0x7fff));
		}

		int32 SampleAt(std::span<const int8> Samples, uint32 Position)
		{
			return Position < Samples.size() ? Samples[Position] : 0;
		}

		/** In 16 bits. */
		int32 FineSampleAt(std::span<const int8> Samples, std::span<const int16> Fine, uint32 Position)
		{
			return Position < Fine.size() ? Fine[Position] : SampleAt(Samples, Position) * 0x100;
		}
	}

	void FVoiceMixer::SetVolume(EVoiceOwner Owner, uint8 Volume)
	{
		OwnerVolumes[static_cast<std::size_t>(Owner)] = Volume;
		for (FVoice& Voice : Voices)
		{
			if (Voice.Owner == Owner)
			{
				Voice.OwnerVolume = Volume;
			}
		}
	}

	uint8 FVoiceMixer::Claim(EVoiceOwner Owner, uint8 Otherwise)
	{
		const auto End = Voices.begin() + VoiceCount;
		const auto Free = std::find_if(Voices.begin(), End, [](const FVoice& Voice) { return Voice.Owner == EVoiceOwner::Nobody; });
		const uint8 Number = Free == End ? Otherwise : static_cast<uint8>(Free - Voices.begin());
		if (FVoice* const Voice = Find(Number))
		{
			Voice->Owner = Owner;
		}
		return Number;
	}

	uint8 FVoiceMixer::Start(const FWave& Wave, const FVoiceStart& How)
	{
		if (Wave.Samples.empty())
		{
			return NoVoice;
		}
		const uint8 Number = Claim(How.Owner, How.Otherwise);
		FVoice* const Voice = Find(Number);
		if (Voice == nullptr)
		{
			return NoVoice;
		}
		Voice->Samples = Wave.Samples;
		Voice->Fine = Wave.Fine;
		Voice->From = How.Owner;
		Voice->bLoops = Wave.bLoops;
		Voice->Spread = How.Spread;
		Voice->Volume = How.Volume;
		Voice->OwnerVolume = OwnerVolumes[static_cast<std::size_t>(How.Owner)];
		Voice->Place = How.Place;
		Voice->LoopStart = Wave.LoopStart - (Wave.LoopStart == 0 ? 0 : 1);
		Voice->Last = (Wave.bLoops ? Wave.LoopEnd : static_cast<uint32>(Wave.Samples.size())) - 1;
		SetVoiceRate(Number, How.Rate);
		StartAgain(Number, How.Within);
		return Number;
	}

	void FVoiceMixer::StartAgain(uint8 Voice, uint32 Within)
	{
		if (FVoice* const Found = Find(Voice))
		{
			Found->Position = Within;
			Found->bSounds = true;
		}
	}

	void FVoiceMixer::Stop(uint8 Voice)
	{
		if (FVoice* const Found = Find(Voice))
		{
			Found->Owner = EVoiceOwner::Nobody;
			Found->bSounds = false;
			Found->Volume = 0;
		}
	}

	void FVoiceMixer::StopAll(EVoiceOwner Owner)
	{
		for (FVoice& Voice : Voices)
		{
			if (Voice.Owner == Owner)
			{
				Voice.Owner = EVoiceOwner::Nobody;
				Voice.bSounds = false;
			}
		}
	}

	void FVoiceMixer::Forget(EVoiceOwner Owner)
	{
		StopAll(Owner);
		for (FVoice& Voice : Voices)
		{
			if (Voice.From == Owner)
			{
				const EVoiceOwner Now = Voice.Owner;
				Voice = FVoice();
				Voice.Owner = Now;
			}
		}
	}

	void FVoiceMixer::SetVoiceRate(uint8 Voice, uint32 Rate)
	{
		FVoice* const Found = Find(Voice);
		if (Found != nullptr && Rate != 0)
		{
			Found->Step = static_cast<uint32>((uint64{Rate} << FractionBits) / static_cast<uint32>(Mixing.Rate));
			// The original begins at a whole sample again whenever it says how fast a voice is, even if nothing changes.
			Found->Fraction = Mixing.bSmooth ? Found->Fraction : 0;
		}
	}

	void FVoiceMixer::SetVoiceVolume(uint8 Voice, uint8 Volume)
	{
		if (FVoice* const Found = Find(Voice))
		{
			Found->Volume = Volume;
		}
	}

	void FVoiceMixer::SetVoicePlace(uint8 Voice, int8 Place)
	{
		if (FVoice* const Found = Find(Voice))
		{
			Found->Place = Place;
		}
	}

	FVoiceMixer::FLevels FVoiceMixer::LevelsOf(const FVoice& Voice) const
	{
		constexpr int32 PlaceBits = 7;
		const int32 Product = Voice.Volume * Voice.OwnerVolume;
		const int32 Whole = Mixing.bSmooth ? Product : Product >> 8 & WholeVolume;
		if (Voice.Spread != ESpread::Placed)
		{
			return {Whole, Whole};
		}
		if (Voice.Place == HardLeft)
		{
			return {Whole, 0};
		}
		if (Voice.Place == HardRight)
		{
			return {0, Whole};
		}
		const int32 FromLeft = static_cast<uint8>(Voice.Place + HardRight);
		return FromLeft <= HardRight ? FLevels{Whole, FromLeft * Whole >> PlaceBits} : FLevels{(0x100 - FromLeft) * Whole >> PlaceBits, Whole};
	}

	/** How many of the frames a voice has samples for before it ends or goes back. */
	uint32 FVoiceMixer::FramesToEnd(const FVoice& Voice, uint32 Frames) const
	{
		// Wraps for a voice that is past its end already: one the original did not mix for a while.
		const uint32 Left = Voice.Last - Voice.Position;
		if (Voice.Step == 0)
		{
			return Left == 0 ? 0 : Frames;
		}
		if (Mixing.bSmooth)
		{
			const uint64 Way = uint64{Frames} * Voice.Step;
			const uint64 WayLeft = (uint64{Left} << FractionBits) - Voice.Fraction;
			return Way < WayLeft ? Frames : static_cast<uint32>((WayLeft + Voice.Step - 1) / Voice.Step);
		}
		// The original leaves the fraction out, and so may go a sample too far. The way of very high notes is too long for its 32 bits.
		const uint32 Way = Frames * Voice.Step;
		return Way >> FractionBits < Left ? Frames : static_cast<uint32>(((uint64{Left} << FractionBits) + Voice.Step - 1) / Voice.Step);
	}

	void FVoiceMixer::Add(FVoice& Voice, std::span<int32> Out) const
	{
		const FLevels Levels = LevelsOf(Voice);
		// The original looks at the left side alone, but where there is only a right one.
		const bool bOnlyRight = Voice.Spread == ESpread::Placed && Voice.Place == HardRight;
		const bool bUnheard = !Mixing.bSmooth && (bOnlyRight ? Levels.Right : Levels.Left) == 0;
		while (!Out.empty() && Voice.bSounds)
		{
			const uint32 Frames = FramesToEnd(Voice, static_cast<uint32>(Out.size() / 2));
			if (Frames == 0)
			{
				break;
			}
			const std::span<int32> Run = Out.first(std::size_t{Frames} * 2);
			Out = Out.subspan(Run.size());
			if (bUnheard)
			{
				// It loses the sum of the fractions, and it does not see its sound's end.
				const uint32 Way = Frames * Voice.Step;
				Voice.Position += Way >> FractionBits;
				Voice.Fraction = (Voice.Fraction + Way) & FractionMask;
				continue;
			}
			Mixing.bSmooth ? AddSmoothRun(Voice, Levels, Run) : AddRun(Voice, Levels, Run);
			if (Voice.Position >= Voice.Last)
			{
				Voice.bSounds = Voice.bLoops;
				// The original forgets how far past the end it came, which puts short loops out of tune.
				const uint32 Past = Mixing.bSmooth ? Voice.Position - Voice.Last : 0;
				Voice.Position = Voice.LoopStart + (Voice.Last > Voice.LoopStart ? Past % (Voice.Last - Voice.LoopStart) : 0);
			}
		}
	}

	void FVoiceMixer::AddRun(FVoice& Voice, FLevels Levels, std::span<int32> Out) const
	{
		const int32 Left = Levels.Left >> CoarseShift;
		const int32 Right = Levels.Right >> CoarseShift;
		const int32 RightSign = Voice.Spread == ESpread::Around ? -1 : 1;
		// A voice that went on unheard may be far behind its sound's end, where the original comes to the start again. None of its own is longer.
		constexpr uint32 Longest = 0xffff;
		const uint32 PositionMask = Voice.Samples.size() > Longest ? ~uint32{0} : Longest;
		for (std::size_t Index = 0; Index < Out.size(); Index += 2)
		{
			const int32 Sample = SampleAt(Voice.Samples, Voice.Position & PositionMask);
			Out[Index] += Sample * Left >> CoarseVolumeBits;
			Out[Index + 1] += (Sample * Right >> CoarseVolumeBits) * RightSign;
			Voice.Fraction += Voice.Step;
			Voice.Position += Voice.Fraction >> FractionBits;
			Voice.Fraction &= FractionMask;
		}
	}

	void FVoiceMixer::AddSmoothRun(FVoice& Voice, FLevels Levels, std::span<int32> Out) const
	{
		const int32 Right = Voice.Spread == ESpread::Around ? -Levels.Right : Levels.Right;
		for (std::size_t Index = 0; Index < Out.size(); Index += 2)
		{
			const int32 Sample = FineSampleAt(Voice.Samples, Voice.Fine, Voice.Position);
			const int32 Next = FineSampleAt(Voice.Samples, Voice.Fine, Voice.Position + 1);
			const int32 Between = Sample + ((Next - Sample) * static_cast<int32>(Voice.Fraction >> 8) >> 8);
			Out[Index] += Between * Levels.Left >> 8;
			Out[Index + 1] += Between * Right >> 8;
			Voice.Fraction += Voice.Step;
			Voice.Position += Voice.Fraction >> FractionBits;
			Voice.Fraction &= FractionMask;
		}
	}

	void FVoiceMixer::Mix(std::span<int16> Out)
	{
		const std::span<int32> All = std::span(Sums).first(Out.size());
		std::fill(All.begin(), All.end(), 0);
		for (FVoice& Voice : std::span(Voices).first(static_cast<std::size_t>(VoiceCount)))
		{
			Add(Voice, All);
		}
		std::transform(All.begin(), All.end(), Out.begin(), Mixing.bSmooth ? ToFineCard : ToCard);
	}
}
