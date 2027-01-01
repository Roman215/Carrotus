#include "Jazz2/Sound/TrackerReaders.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint8 LowHalf = 0x0f;
		constexpr uint8 HighHalf = 0xf0;

		void Put(FModuleCell& Cell, EModuleEffect Effect, int32 Parameter)
		{
			Cell.Effect = static_cast<uint8>(Effect);
			Cell.Parameter = static_cast<uint8>(Parameter);
		}

		void PutFine(FModuleCell& Cell, EFineEffect Effect, int32 Parameter)
		{
			Put(Cell, EModuleEffect::Fine, static_cast<int32>(Effect) << 4 | (Parameter & LowHalf));
		}

		/** Up in the upper half of the parameter, down in the lower one; with the other half full, once with the row. */
		void PutVolumeSlide(FModuleCell& Cell, uint8 Parameter)
		{
			const int32 Down = Parameter & LowHalf;
			const int32 Up = Parameter >> 4;
			if (Down == LowHalf && Up != 0)
			{
				PutFine(Cell, EFineEffect::LouderOnce, Up);
			}
			else if (Parameter > HighHalf)
			{
				PutFine(Cell, EFineEffect::SofterOnce, Down);
			}
			else
			{
				Put(Cell, EModuleEffect::SlideVolume, Down != 0 ? Down : Parameter);
			}
		}

		/** A quarter, rounded. */
		int32 Quarter(int32 Value)
		{
			return (Value + 2) >> 2;
		}

		/** Parameters from f0h on slide once with the row, and those from e0h on a quarter as far. */
		void PutSlide(FModuleCell& Cell, EModuleEffect Slide, EFineEffect Once, uint8 Parameter)
		{
			constexpr uint8 FirstQuarter = 0xe0;
			if (Parameter >= HighHalf)
			{
				PutFine(Cell, Once, Parameter);
			}
			else if (Parameter >= FirstQuarter)
			{
				PutFine(Cell, Once, Quarter(Parameter & LowHalf));
			}
			else
			{
				Put(Cell, Slide, Parameter);
			}
		}

		void PutSpecial(FModuleCell& Cell, uint8 Parameter)
		{
			constexpr uint8 AllAround = 0xa4;
			switch (Parameter >> 4)
			{
			case 0x1:
				// Gliding in half tones, which the player passes over.
				Put(Cell, EModuleEffect::Fine, 0x30 | (Parameter & LowHalf));
				break;
			case 0x3:
				PutFine(Cell, EFineEffect::VibratoWave, Parameter);
				break;
			case 0x4:
				PutFine(Cell, EFineEffect::TremoloWave, Parameter);
				break;
			case 0x9:
				Put(Cell, EModuleEffect::Pan, AllAround);
				break;
			case 0xb:
				PutFine(Cell, EFineEffect::LoopRows, Parameter);
				break;
			case 0x0:
			case 0x8:
			case 0xc:
			case 0xd:
			case 0xe:
			case 0xf:
				Put(Cell, EModuleEffect::Fine, Parameter);
				break;
			default:
				break;
			}
		}
	}

	void PutLetterEffect(FModuleCell& Cell, ELetter Letter, uint8 Parameter, uint8& Kept)
	{
		constexpr uint8 LongestRow = 0x20;
		const auto OrKept = [&]
		{
			Kept = Parameter != 0 ? Parameter : Kept;
			return Kept;
		};
		switch (Letter)
		{
		case ELetter::Speed:
			Put(Cell, EModuleEffect::Pace, std::min(Parameter, LongestRow));
			break;
		case ELetter::GoTo:
			Put(Cell, EModuleEffect::GoTo, Parameter);
			break;
		case ELetter::NextPattern:
			Put(Cell, EModuleEffect::NextPattern, Parameter);
			break;
		case ELetter::SlideVolume:
			PutVolumeSlide(Cell, OrKept());
			break;
		case ELetter::Lower:
			PutSlide(Cell, EModuleEffect::Lower, EFineEffect::Lower, OrKept());
			break;
		case ELetter::Higher:
			PutSlide(Cell, EModuleEffect::Higher, EFineEffect::Higher, OrKept());
			break;
		case ELetter::Glide:
			Put(Cell, EModuleEffect::Glide, Parameter);
			break;
		case ELetter::Vibrato:
			Put(Cell, EModuleEffect::Vibrato, Parameter);
			break;
		case ELetter::Arpeggio:
			Put(Cell, EModuleEffect::Arpeggio, Parameter);
			break;
		case ELetter::VibratoAndVolume:
			Put(Cell, EModuleEffect::VibratoAndVolume, OrKept());
			break;
		case ELetter::GlideAndVolume:
			Put(Cell, EModuleEffect::GlideAndVolume, OrKept());
			break;
		case ELetter::StartWithin:
			Put(Cell, EModuleEffect::StartWithin, Parameter);
			break;
		case ELetter::StrikeAgain:
			PutFine(Cell, EFineEffect::StrikeAgain, Parameter);
			break;
		case ELetter::Tremolo:
			Put(Cell, EModuleEffect::Tremolo, Parameter);
			break;
		case ELetter::Special:
			PutSpecial(Cell, Parameter);
			break;
		case ELetter::Tempo:
			// To the player a lower number is a speed.
			if (Parameter >= LongestRow)
			{
				Put(Cell, EModuleEffect::Pace, Parameter);
			}
			break;
		case ELetter::FineVibrato:
			Put(Cell, EModuleEffect::Vibrato, (Parameter & HighHalf) | Quarter(Parameter & LowHalf));
			break;
		case ELetter::Pan:
			Put(Cell, EModuleEffect::Pan, Parameter);
			break;
		default:
			break;
		}
	}
}
