#include "Jazz1/Play/BossParts.h"

#include "Jazz1/Play/Effects.h"

namespace Carrotus::Jazz1
{
	int32 StandingY(const FObjectAct& Act)
	{
		return Act.Object.HomeY + 0x20 - Act.C.Animation(1).Height;
	}

	void NextPhase(FObject& Object, uint8 Phase)
	{
		Object.E = 0;
		Object.F = Phase;
	}

	void AdvanceEvery(FObjectAct& Act, uint32 Steps)
	{
		if (Act.C.S.Step % Steps == 0)
		{
			++Act.Object.Frame;
		}
	}

	void ShakeWhileLanding(FObjectAct& Act, uint16 Range)
	{
		if (Act.Object.C != 0)
		{
			--Act.Object.C;
			Act.ShakeUpAndDown(Range);
		}
	}

	void ThrowPieces(FObjectAct& Act, int32 Animation, int32 Count, int32 Column, int32 Y)
	{
		FPlayContext& C = Act.C;
		for (int32 Piece = 0; Piece < Count; ++Piece)
		{
			const int32 FromColumn = Column + C.Random(5);
			const int32 FromY = Y + C.Random(0x14);
			const int32 SpeedX = C.Random(4) - 1;
			const int32 SpeedY = C.Random(0x10) - 8;
			AddPiece(C, EPiece::Sprite, C.Animation(Animation).Sprites[static_cast<std::size_t>(Piece)], SpeedX, SpeedY, FromY, FromColumn);
		}
	}
}
