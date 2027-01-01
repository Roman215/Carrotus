#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <cstdlib>
#include <limits>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 UsualVolume = 0x3f;
		constexpr int32 FullVolume = 0xff;
		constexpr int32 LeastHeard = 4;
		constexpr int32 MiddlePan = 0x20;
		constexpr int32 RateUnderWater = 5000;
		constexpr int32 EchoUnderWater = 20;
		constexpr int32 StepsASecond = 70;

		struct FHeard
		{
			int32 Volume = 0;
			int32 Pan = MiddlePan;
		};

		void StopVoice(FStepContext& C, int32 Voice)
		{
			C.Out.Sounds.push_back({FSoundOrder::EKind::Stops, Voice, 0, 0, 0, 0});
			for (FSoundPlace& Place : C.S.Sounds)
			{
				if (Place.Voice == Voice)
				{
					Place.VoiceEnds = C.S.Steps;
				}
			}
		}

		/** A rabbit's voice is that of whoever is nearest among its kind, who may be somebody with a voice of their own. */
		int32 InOwnVoice(const FStepContext& C, const FSoundPlace& Place)
		{
			int32 Heard = Place.Sample;
			int64 Nearest = std::numeric_limits<int64>::max();
			for (const std::shared_ptr<const FLook>& Look : C.World.Looks)
			{
				const std::optional<int32> Own = Look->SampleFor(Place.Sample);
				for (std::size_t Index = 0; Own && Index < C.S.Players.size(); ++Index)
				{
					const FPlayer& Player = C.S.Players[Index];
					const int64 Aside = Place.X == 0 ? 0 : int64{Player.X} - Place.X;
					const int64 Down = Place.X == 0 ? 0 : int64{Player.Y} - Place.Y;
					const int64 Distance = (Aside * Aside + Down * Down) >> 16;
					if (Player.bPlays && Player.Character == Look->Character && Distance < Nearest)
					{
						const int32 Wears = C.World.Wears[Index];
						Nearest = Distance;
						Heard = Wears != 0 ? C.World.Looks[static_cast<std::size_t>(Wears) - 1]->SampleFor(Place.Sample).value_or(Place.Sample) : Place.Sample;
					}
				}
			}
			return Heard;
		}

		void StartVoice(FStepContext& C, FSoundPlace& Place, int32 Volume, int32 Pan, bool bInItsRate = false)
		{
			Place.Voice = 0;
			const auto Sample = static_cast<std::size_t>(Place.Sample);
			if (Sample >= C.World.Samples.size() || C.World.Samples[Sample].Rate == 0)
			{
				return;
			}
			const FSampleLength& Length = C.World.Samples[Sample];
			const int32 Rate = bInItsRate ? 0 : Place.Rate;
			const int64 Steps = int64{Length.Count} * StepsASecond / (Rate > 0 ? Rate : static_cast<int32>(Length.Rate)) + 1;
			Place.Voice = ++C.S.LastVoice;
			Place.VoiceEnds = Length.bLoops ? std::numeric_limits<int32>::max() : C.S.Steps + static_cast<int32>(Steps);
			C.Out.Sounds.push_back({FSoundOrder::EKind::Starts, Place.Voice, InOwnVoice(C, Place), Rate, Volume, Pan});
		}

		void Quiet(FStepContext& C, FSoundPlace& Place)
		{
			if (Place.Voice != 0)
			{
				StopVoice(C, Place.Voice);
				Place.Voice = 0;
			}
		}

		/** A place for a new sound: a free one, one that only waits for an echo, or else any at all, whoever sounds there. */
		int32 FindPlace(FStepContext& C)
		{
			auto& Places = C.S.Sounds;
			auto Found = std::ranges::find(Places, ESoundPlace::Free, &FSoundPlace::State);
			if (Found != Places.end())
			{
				Quiet(C, *Found);
				return static_cast<int32>(Found - Places.begin());
			}
			if (C.S.Echo != 0)
			{
				Found = std::ranges::find_if(Places, [](const FSoundPlace& Place) { return Place.State > ESoundPlace::PlaysEverywhere; });
				if (Found != Places.end())
				{
					Quiet(C, *Found);
					Found->State = ESoundPlace::Free;
					return static_cast<int32>(Found - Places.begin());
				}
			}
			const auto Index = static_cast<std::size_t>(C.Random() % FPlayState::SoundPlaces);
			Quiet(C, Places[Index]);
			Places[Index].State = ESoundPlace::Free;
			return static_cast<int32>(Index);
		}

		/** How loud and from where all players on this machine together hear a sound. */
		FHeard Hear(const FStepContext& C, const FSoundPlace& Place)
		{
			FHeard Heard;
			if (Place.X == 0)
			{
				Heard.Volume = Place.Volume;
			}
			else
			{
				constexpr int32 NearBy = 0x30;
				constexpr int32 MostAside = 0x1f;
				int32 Aside = 0;
				for (const FPlayer& Player : C.S.Players)
				{
					if (!Player.bPlays)
					{
						continue;
					}
					const int32 Down = Wrapped(int64{Place.Y} - Player.Y) / (4 * Pixel);
					const int32 Across = Wrapped(int64{Place.X} - Player.X) / (8 * Pixel);
					const int32 Distance = Down * Down + Across * Across;
					const int32 Volume = Distance <= NearBy ? Place.Volume : Place.Volume - Distance / NearBy;
					Heard.Volume = std::max(Heard.Volume, Volume);
					if (Volume > 0)
					{
						Aside += std::clamp(Across * Heard.Volume / 128, -MostAside, MostAside);
					}
				}
				Heard.Pan = Aside < -MiddlePan ? 0 : Aside > MiddlePan ? 2 * MiddlePan : Aside + MiddlePan;
			}
			Heard.Volume = std::clamp(Heard.Volume, 0, UsualVolume);
			return Heard;
		}

		/** Has a sound come back quieter from another place. */
		void AddEcho(FStepContext& C, std::size_t From, int32 Quieter, int32 AtMost, ESoundPlace State)
		{
			const auto Index = static_cast<std::size_t>(FindPlace(C));
			if (Index != From)
			{
				FSoundPlace& Place = C.S.Sounds[Index];
				Place = C.S.Sounds[From];
				Place.Volume = Place.Volume <= UsualVolume ? Place.Volume / Quieter : AtMost;
				Place.State = State;
			}
		}

		void WaitForEcho(const FStepContext& C, FSoundPlace& Place, int32 Delay, ESoundPlace State)
		{
			Place.State = ESoundPlace::Plays;
			if (Delay >= 1)
			{
				Place.State = State;
				Place.Since = C.S.Steps & 0xff;
			}
		}

		void StepPlace(FStepContext& C, std::size_t Index)
		{
			FSoundPlace& Place = C.S.Sounds[Index];
			if (Place.State == ESoundPlace::Free)
			{
				return;
			}
			const FHeard Heard = Hear(C, Place);
			const int32 Delay = Place.Y > C.S.WaterLevel ? EchoUnderWater : C.S.Echo;
			const int32 Waited = ((C.S.Steps & 0xff) - Place.Since) & 0xff;
			const auto Start = [&](ESoundPlace Next, int32 Pan)
			{
				if (Heard.Volume < LeastHeard)
				{
					Place.State = ESoundPlace::Free;
					return;
				}
				StartVoice(C, Place, Heard.Volume, Pan);
				Place.State = Next;
			};
			switch (Place.State)
			{
			case ESoundPlace::Starts:
				Start(ESoundPlace::Plays, Heard.Pan);
				break;
			case ESoundPlace::StartsWithEcho:
				Start(ESoundPlace::WaitsForFirstEcho, Heard.Pan);
				if (Place.State == ESoundPlace::WaitsForFirstEcho)
				{
					Place.Since = C.S.Steps & 0xff;
				}
				break;
			case ESoundPlace::StartsAsEcho:
				Start(ESoundPlace::Plays, UsualVolume - Heard.Pan);
				break;
			case ESoundPlace::LastingStarts:
				Start(ESoundPlace::LastingHeld, Heard.Pan);
				break;
			case ESoundPlace::LastingHeld:
				C.Out.Sounds.push_back({FSoundOrder::EKind::Changes, Place.Voice, Place.Sample, Place.Rate, Heard.Volume, Heard.Pan});
				Place.State = ESoundPlace::LastingUnheld;
				break;
			case ESoundPlace::Stops:
			case ESoundPlace::LastingUnheld:
				StopVoice(C, Place.Voice);
				Place.State = ESoundPlace::Free;
				break;
			case ESoundPlace::StartsEverywhere:
				StartVoice(C, Place, FullVolume, MiddlePan, true);
				Place.State = ESoundPlace::PlaysEverywhere;
				break;
			case ESoundPlace::WaitsForFirstEcho:
				if (Delay < Waited)
				{
					AddEcho(C, Index, 2, 0x1f, ESoundPlace::StartsAsEcho);
					WaitForEcho(C, Place, Delay / 2, ESoundPlace::WaitsForSecondEcho);
				}
				break;
			case ESoundPlace::WaitsForSecondEcho:
				if (Delay / 2 < Waited)
				{
					AddEcho(C, Index, 4, 0x0f, ESoundPlace::StartsAsEcho);
					WaitForEcho(C, Place, Delay / 4, ESoundPlace::WaitsForThirdEcho);
				}
				break;
			case ESoundPlace::WaitsForThirdEcho:
				if (Delay / 4 < Waited)
				{
					AddEcho(C, Index, 8, 7, ESoundPlace::Starts);
					Place.State = ESoundPlace::Plays;
				}
				break;
			case ESoundPlace::Free:
			case ESoundPlace::Plays:
			case ESoundPlace::PlaysEverywhere:
				break;
			}
		}
	}

	void FStepContext::PlaySoundAt(int32 X, int32 Y, int32 Sample, int32 Volume, int32 Rate)
	{
		FSoundPlace& Place = S.Sounds[static_cast<std::size_t>(FindPlace(*this))];
		Place.X = X;
		Place.Y = Y;
		Place.Sample = Sample;
		Place.Volume = Volume == 0 ? UsualVolume : Volume;
		const bool bUnderWater = X != 0 && Y > S.WaterLevel;
		Place.Rate = bUnderWater ? RateUnderWater : Rate;
		Place.State = bUnderWater || (S.Echo != 0 && X != 0) ? ESoundPlace::StartsWithEcho : ESoundPlace::Starts;
	}

	void FStepContext::PlaySoundEverywhere(int32 Sample)
	{
		FSoundPlace& Place = S.Sounds[static_cast<std::size_t>(FindPlace(*this))];
		Place.X = 0;
		Place.Y = 0;
		Place.Sample = Sample;
		Place.Volume = UsualVolume;
		Place.Rate = 0;
		Place.State = ESoundPlace::StartsEverywhere;
	}

	int32 FStepContext::PlayLastingSoundAt(int32 X, int32 Y, int32 Sample, int32 Volume, int32 Rate, int32 Index)
	{
		const auto IsHeld = [this, Sample](int32 Which)
		{
			// A thing that never made a sound asks with place 0, and may take over there what another began.
			const FSoundPlace& Place = S.Sounds[static_cast<std::size_t>(Which)];
			return (Place.State == ESoundPlace::LastingUnheld || Place.State == ESoundPlace::LastingHeld) && Place.Sample == Sample;
		};
		if (Index >= 0 && Index < FPlayState::SoundPlaces && IsHeld(Index))
		{
			S.Sounds[static_cast<std::size_t>(Index)].State = ESoundPlace::LastingHeld;
		}
		else
		{
			Index = FindPlace(*this);
			S.Sounds[static_cast<std::size_t>(Index)].State = ESoundPlace::LastingStarts;
		}
		FSoundPlace& Place = S.Sounds[static_cast<std::size_t>(Index)];
		Place.X = X;
		Place.Y = Y;
		Place.Sample = Sample;
		Place.Volume = Volume == 0 ? UsualVolume : Volume;
		Place.Rate = Y > S.WaterLevel ? RateUnderWater : Rate;
		return Index;
	}

	void FStepContext::StepSounds()
	{
		for (std::size_t Index = 0; Index < S.Sounds.size(); ++Index)
		{
			StepPlace(*this, Index);
		}
	}

	void FStepContext::FreeFinishedSounds()
	{
		for (FSoundPlace& Place : S.Sounds)
		{
			if (Place.State != ESoundPlace::Free && Place.Voice != 0 && S.Steps >= Place.VoiceEnds)
			{
				Quiet(*this, Place);
				Place.State = ESoundPlace::Free;
			}
		}
	}
}
