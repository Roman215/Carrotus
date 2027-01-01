#include "Jazz2/Play/Objects.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	/** A tile whose animation is played by a trigger, and which goes back when the trigger does. */
	void StepTriggerScenery(FStepContext& C, int32 Index)
	{
		constexpr int32 Changing = 1;
		constexpr int32 Changed = 2;
		FObject& O = C.Object(Index);
		int32& Whole = O.Own[2];
		int32& LastStep = O.Own[3];
		int32& FirstTile = O.Own[4];
		int32& Trigger = O.Own[5];
		int32& Progress = O.Own[6];
		const int32 TileX = TileOf(O.HomeX);
		const int32 TileY = TileOf(O.HomeY);
		const auto SetTile = [&](int32 Tile) { C.TileCell(TileX, TileY) = static_cast<uint16>(Tile); };
		if (O.State == ObjectState::Starts)
		{
			Trigger = C.EventParameter(TileX, TileY, 0, 5);
			const uint16 Tile = C.TileCell(TileX, TileY);
			Whole = Tile;
			LastStep = C.LastTileStep(Tile) - 1;
			LastStep = LastStep < 0 ? 0 : std::max(LastStep, 1);
			FirstTile = C.TileStep(Tile, 0);
			SetTile(FirstTile);
			O.AnimationStep = 0;
			O.Traits = ObjectTrait::HasOwnHits;
			O.Animation = 0;
			O.Frame = 0;
			O.State = ObjectState::Walks;
		}
		else if (O.State == ObjectState::Walks)
		{
			if (C.S.Triggers[static_cast<std::size_t>(Trigger)])
			{
				if (Progress < Changed && (++O.Counter & 3) == 0)
				{
					const int32 Step = std::min(O.Counter / 4 + 1, LastStep);
					Progress = Step < LastStep ? Changing : Changed;
					SetTile(C.TileStep(static_cast<uint16>(Whole), Step));
				}
			}
			else if (Progress != 0)
			{
				Progress = 0;
				SetTile(FirstTile);
			}
		}
		else if (O.State == ObjectState::FallsAsleep)
		{
			O.State = ObjectState::Walks;
			if (Progress == 0 || C.S.bAllFallAsleep)
			{
				if (Whole != 0)
				{
					SetTile(Whole);
				}
				C.FreeEvent(TileX, TileY, O.Number);
				DeleteObject(C, Index);
			}
		}
	}

	/** Makes a thing again a while after the last one is gone. */
	void StepGenerator(FStepContext& C, int32 Index)
	{
		constexpr int32 UsualDelay = 280;
		constexpr int32 GlittersBefore = 35;
		constexpr int32 Glitter = 0x56;
		constexpr uint8 Makes = 0x0c;
		FObject& O = C.Object(Index);
		int32& Made = O.Own[2];
		int32& Left = O.Own[3];
		int32& Delay = O.Own[4];
		int32& Number = O.Own[5];
		const int32 AsMaker = Index + ObjectMaker::Level;
		if (O.State == ObjectState::Starts)
		{
			O.State = Makes;
			O.Frame = 0;
			Made = -1;
			Left = 0;
			Delay = C.EventParameter(TileOf(O.X), TileOf(O.Y), 8, 5) * 70;
			if (Delay == 0)
			{
				Delay = UsualDelay;
			}
			Number = C.EventParameter(TileOf(O.X), TileOf(O.Y), 0, 8);
			O.Own[7] = 0;
		}
		else if (O.State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
			return;
		}
		else if (O.State == ObjectState::Defeated)
		{
			DeleteObject(C, Index);
			return;
		}
		if (Made > 0 && C.Object(Made).Behaviour != EBehaviour::None && C.Object(Made).Maker == AsMaker)
		{
			Left = Delay;
		}
		else if (Left > 0)
		{
			--Left;
		}
		if (Left == GlittersBefore)
		{
			AddEffect(C, O.X, O.Y, C.AnimationOf(AnimationSet::Pickups, Glitter));
		}
		else if (Left == 0)
		{
			Made = AddObject(C, O.X, O.Y, Number, AsMaker);
			Left = Delay;
		}
	}
}
