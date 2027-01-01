#include "Jazz2/Play/Explosives.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace Flight;
	using namespace Blast;

	namespace
	{
		bool IsBeside(const FObject& O, int32 X, int32 Y, int32 Reach)
		{
			return std::abs((O.X - X) / Pixel) < Reach && std::abs((O.Y - Y) / Pixel) < Reach;
		}

		bool IsSetOff(FStepContext& C, int32 Index)
		{
			constexpr int32 PlayerReach = 0x20;
			constexpr int32 ObjectReach = 0x40;
			const FObject& O = C.Object(Index);
			if (C.World.IsVersus())
			{
				for (int32 Each = 0; Each < MostPlayers; ++Each)
				{
					const FPlayer& P = C.Player(Each);
					if (O.Maker != Each + ObjectMaker::FirstPlayer && P.bPlays && P.Blinking == 0 && IsBeside(O, P.X, P.Y, PlayerReach))
					{
						return true;
					}
				}
			}
			return std::any_of(C.S.Objects.begin() + 1, C.S.Objects.begin() + C.S.ObjectEnd, [&O](const FObject& Other)
			{
				return Other.Behaviour != EBehaviour::None && (Other.Class & ObjectClass::SetsOffTnt) != 0 && IsBeside(O, Other.X, Other.Y, ObjectReach);
			});
		}

		void Glow(FObject& O)
		{
			O.Traits = ObjectTrait::Blastproof;
			O.Class = ObjectClass::Vanishing;
			O.LightType = 5;
			O.Light = 0x12;
		}

		/** It hisses and grows small, then the light of the blast dies away. */
		void GoOff(FStepContext& C, int32 Index)
		{
			constexpr int32 HissA = 0x44;
			constexpr int32 HissB = 0x43;
			FObject& O = C.Object(Index);
			++O.Counter;
			if ((O.Counter & 3) == 3)
			{
				C.Animate(O);
			}
			if (O.Counter < HissSteps)
			{
				if (O.Counter == 1)
				{
					O.Own[2] = (C.Random() & 1) == 0 ? HissA : HissB;
				}
				C.HoldSound(O, O.Own[2]);
				O.Frame = C.FrameAt(O.Animation, 0);
				C.ShowScaled(O.X, O.Y, 2, SizeOfHiss(O.Counter), O.Frame, static_cast<uint32>(Index));
				return;
			}
			if (O.Class != ObjectClass::Vanishing)
			{
				C.PlaySoundAt(O, BlastSound, Loud);
				AddEffect(C, O.X, O.Y, O.LastAnimation);
				O.Traits = ObjectTrait::Blastproof;
				BlastAll(C, Index, TntReach);
				Glow(O);
			}
			if (--O.Light < 2)
			{
				O.LightType = 0;
				O.Light = 0;
				DeleteObject(C, Index);
			}
		}
	}

	void AddBlastLight(FStepContext& C, int32 X, int32 Y)
	{
		if (const int32 Index = AddObject(C, X, Y, Thing::Tnt, 0); Index > 0)
		{
			FObject& O = C.Object(Index);
			O.State = ObjectState::Bursts;
			O.Counter = HissSteps;
			Glow(O);
		}
	}

	void StepTnt(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Bursts)
		{
			GoOff(C, Index);
			return;
		}
		O.State = ObjectState::Walks;
		if (++O.Counter > O.Range)
		{
			O.Counter = 0;
			O.State = ObjectState::Bursts;
		}
		else if ((O.Counter & 3) == 0)
		{
			C.Animate(O);
			if (IsSetOff(C, Index))
			{
				O.Counter = 0;
				O.State = ObjectState::Bursts;
			}
		}
		C.ShowStep(O);
		C.Show(Index);
	}
}
