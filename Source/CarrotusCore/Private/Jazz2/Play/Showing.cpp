#include "Jazz2/Play/StepContext.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 WhiteParam = 0x0f;

		// Gems are drawn in the colours their object names.
		constexpr int32 GemAnimations[] = {0x16, 0x22, 0x23};
		/** The set whose turned pictures are always seen through. */
		constexpr uint16 AlwaysTranslucent = 0x31;
	}

	void FStepContext::Show(int32 Index)
	{
		const FObject& O = Object(Index);
		if (O.Frame <= 0 || O.Frame >= World.Bank.FrameCount())
		{
			return;
		}
		FPicture Picture;
		Picture.X = O.X;
		Picture.Y = O.Y;
		Picture.Frame = O.Frame;
		Picture.Direction = O.Direction;
		Picture.Layer = 3;
		Picture.Key = static_cast<uint32>(Index);
		if (O.Frozen != 0)
		{
			Picture.Mode = EDrawMode::Frozen;
		}
		else if (O.JustHit != 0)
		{
			Picture.Mode = EDrawMode::Flat;
			Picture.Param = WhiteParam;
		}
		else
		{
			Picture.Mode = FrameOf(O).bTranslucent ? EDrawMode::Translucent : EDrawMode::Plain;
			for (const int32 Gem : GemAnimations)
			{
				if (O.Animation == AnimationOf(AnimationSet::Pickups, Gem))
				{
					Picture.Mode = EDrawMode::Gem;
					Picture.Param = static_cast<uint8>(O.Own[2] - 1);
				}
			}
		}
		Out.Pictures.push_back(Picture);
	}

	void FStepContext::ShowFrame(int32 X, int32 Y, int32 Layer, int32 Direction, EDrawMode Mode, int32 Param, int32 Frame, uint32 Key)
	{
		if (Frame <= 0)
		{
			return;
		}
		FPicture& Picture = Out.Pictures.emplace_back();
		Picture.X = X;
		Picture.Y = Y;
		Picture.Frame = Frame;
		Picture.Mode = Mode == EDrawMode::Plain && World.Bank.Frame(Frame).bTranslucent ? EDrawMode::Translucent : Mode;
		Picture.Param = static_cast<uint8>(Param);
		Picture.Direction = static_cast<int8>(Direction);
		Picture.Layer = static_cast<uint8>(Layer);
		Picture.Key = Key;
	}

	FPicture& FStepContext::ShowTurned(int32 Index, int32 X, int32 Y, int32 Layer, int32 Angle, int32 Scale, int32 Frame, int32 Variant)
	{
		FPicture& Picture = Out.Pictures.emplace_back();
		Picture.X = X;
		Picture.Y = Y;
		Picture.Frame = Frame;
		Picture.Mode = EDrawMode::Turned;
		Picture.Param = static_cast<uint8>(Scale);
		Picture.Direction = static_cast<int8>(Angle);
		Picture.Layer = static_cast<uint8>(Layer);
		Picture.Variant = static_cast<uint8>(Variant);
		Picture.Key = static_cast<uint32>(Index);
		if (Index != 0)
		{
			const FObject& O = Object(Index);
			if (O.SecondAnimation == AlwaysTranslucent)
			{
				Picture.Mode = EDrawMode::TurnedTranslucent;
			}
			else
			{
				Picture.bFrozen = O.Frozen != 0;
				Picture.bFlashes = O.Frozen == 0 && O.JustHit != 0;
			}
		}
		return Picture;
	}

	void FStepContext::ShowScaled(int32 X, int32 Y, int32 Layer, int32 Scale, int32 Frame, uint32 Key)
	{
		FPicture& Picture = Out.Pictures.emplace_back();
		Picture.X = X;
		Picture.Y = Y;
		Picture.Frame = Frame;
		Picture.Mode = EDrawMode::Scaled;
		Picture.Param = static_cast<uint8>(Scale);
		Picture.Direction = 0;
		Picture.Layer = static_cast<uint8>(Layer);
		Picture.Key = Key;
	}

	void FStepContext::ShowShield(int32 X, int32 Y, int32 Layer, int32 Mode, int32 Frame, int32 Param, uint32 Key)
	{
		FPicture& Picture = Out.Pictures.emplace_back();
		Picture.X = X;
		Picture.Y = Y;
		Picture.Frame = Frame;
		Picture.Mode = static_cast<EDrawMode>(Mode);
		Picture.Param = static_cast<uint8>(Param);
		Picture.Direction = 0;
		Picture.Layer = static_cast<uint8>(Layer);
		Picture.Key = Key;
	}
}
