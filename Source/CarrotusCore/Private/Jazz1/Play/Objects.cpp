#include "Jazz1/Play/Objects.h"

#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/Player.h"
#include "Jazz1/Play/Touch.h"
#include "Jazz1/Play/Waking.h"

#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		uint16& TileOf(FPlayContext& C, const FObject& Object)
		{
			return C.S.Grid[GridIndex(Object.TileX, Object.TileY)];
		}

		/** The borrowed block goes back, and the tile shows Block from now on. */
		void ReturnBlock(FPlayContext& C, const FObject& Object, uint8 Block)
		{
			const std::size_t Slot = Object.F & (BreakingBlockCount - 1);
			C.S.BreakingUsed[Slot] = 0;
			C.S.BlockPictures[Object.E] = C.S.BreakingPictures[Slot];
			uint16& Tile = TileOf(C, Object);
			Tile = static_cast<uint16>(Block + (Tile & ~Tile::BlockMask));
		}

		bool DiesVisibly(const FObject& Object)
		{
			return Object.Kind == ObjectKind::Enemy || Object.Kind == ObjectKind::Platform || Object.Behaviour == ObjectBehaviour::BreakingBlock;
		}
	}

	void ClearTile(FPlayContext& C, const FObject& Object)
	{
		TileOf(C, Object) &= static_cast<uint16>(~Tile::EventMask);
	}

	void DefeatObject(FPlayContext& C, int32 Index, const FHit& Hit)
	{
		FPlayState& S = C.S;
		FObject& Object = S.Objects[static_cast<std::size_t>(Index)];
		uint8& Used = S.ObjectUsed[static_cast<std::size_t>(Index)];
		if (Object.Behaviour == ObjectBehaviour::Segmented && Object.B != 0)
		{
			AddPiece(C, EPiece::Animation, Object.D, Hit.PieceSpeedX, 0, Object.Y, Object.X);
			--Object.B;
			Used = 1;
			Object.Health = C.Event(Object.Number).Health;
			return;
		}
		if (DiesVisibly(Object))
		{
			const uint8 Death = Object.Direction < 0 ? Object.DeathLeft : Object.DeathRight;
			if (Death != 0)
			{
				AddEffect(C, 0, Death, Object.Y, Object.X);
			}
			else
			{
				AddEffect(C, 0, Hit.EffectAnimation, Hit.EffectY, Hit.EffectColumn);
			}
			if (Object.Behaviour != ObjectBehaviour::BreakingBlock)
			{
				++S.Player.Kills;
			}
			S.Player.Score += Object.Points;
			Used = 0;
		}
		else
		{
			AddEffect(C, 0, Hit.EffectAnimation, Hit.EffectY, Hit.EffectColumn);
		}
		C.PlaySoundAt(Hit.SoundColumn - S.Camera.Column, Object.Sound);
		Object.Health = NoHealth;
		Object.Frame = 0;
		Object.FrameTimer = 0;
		ClearTile(C, Object);
		if (Object.Behaviour == ObjectBehaviour::BreakingBlock)
		{
			ReturnBlock(C, Object, Object.A);
			C.ShowBlock(Object.A, Object.HomeY, Object.HomeX);
		}
		else if (Object.Behaviour == ObjectBehaviour::Reviving && Object.F == 1)
		{
			Object.F = 0;
			Used = 1;
			Object.Health = 1;
		}
	}

	bool CanFreeze(const FObject& Object)
	{
		switch (Object.Behaviour)
		{
		// Blocks and what is unseen.
		case ObjectBehaviour::BreakingBlock:
		case ObjectBehaviour::Scenery:
		case ObjectBehaviour::Bridge:
		// Those on arms and paths are where the clock has them, and those of a boss where that is.
		case ObjectBehaviour::Segmented:
		case ObjectBehaviour::TurnsOnChain:
		case ObjectBehaviour::SwingsOnChain:
		case ObjectBehaviour::Circles:
		case ObjectBehaviour::SwingsOnArc:
		case ObjectBehaviour::FollowsLeader:
		case ObjectBehaviour::Hunts:
		case ObjectBehaviour::CirclesBoss:
			return false;
		default:
			return Object.Kind == ObjectKind::Enemy;
		}
	}

	std::optional<Carrotus::FBox> PictureOf(const FPlayWorld& World, const FObject& Object)
	{
		const std::size_t Number = ShownAnimation(Object);
		if (Number >= World.Level.Animations.size() || World.Level.Animations[Number].FrameCount == 0)
		{
			return std::nullopt;
		}
		const FAnimation& Looks = World.Level.Animations[Number];
		const std::size_t Picture = FrameOf(Looks, Object.Frame);
		const uint16 Sprite = Looks.Sprites[Picture];
		return Carrotus::FBox{(Object.X + Looks.Columns[Picture]) * PixelsPerColumn, Object.Y + Looks.Rows[Picture], World.Sprites.Width(Sprite) * PixelsPerColumn, World.Sprites.Height(Sprite)};
	}

	std::optional<FPoint> MiddleOf(const FPlayContext& C, const FObject& Object)
	{
		const std::optional<Carrotus::FBox> Picture = PictureOf(C.World, Object);
		return Picture ? std::optional(FPoint{static_cast<int16>(Picture->X + Picture->Width / 2), static_cast<int16>(Picture->Y + Picture->Height / 2)}) : std::nullopt;
	}

	void HurtObject(FPlayContext& C, int32 Index, int32 Strength, const FHit& Hit)
	{
		constexpr int32 LeastInIce = 3;
		FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
		const bool bInIce = std::exchange(C.S.ObjectFrozen[static_cast<std::size_t>(Index)], uint8{0}) != 0;
		Strength = bInIce ? std::max(Strength, LeastInIce) : Strength;
		C.S.ObjectFlash[static_cast<std::size_t>(Index)] = 4;
		Object.Health = static_cast<int8>(std::max(Object.Health - Strength, 0));
		if (Object.Kind == ObjectKind::Boss)
		{
			if (C.S.Boss.Shielded == 0)
			{
				C.S.Boss.Fall = 0x7e;
			}
			else
			{
				C.S.Boss.Shielded = 0;
			}
		}
		else if (Object.Health == 0)
		{
			if (bInIce)
			{
				BreakIce(C, Object, false);
			}
			DefeatObject(C, Index, Hit);
		}
		else if (!DamageBlock(C, Object))
		{
			AddEffect(C, 0, Hit.EffectAnimation, Hit.EffectY, Hit.EffectColumn);
			C.PlaySoundAt(Hit.SoundColumn - C.S.Camera.Column, C.ShotKind(Object.Behaviour).HitSound);
		}
	}

	bool DamageBlock(FPlayContext& C, FObject& Object)
	{
		if (Object.Behaviour != ObjectBehaviour::BreakingBlock || Object.B == 0)
		{
			return false;
		}
		const std::size_t Slot = Object.F & (BreakingBlockCount - 1);
		C.S.BlockPictures[FirstBreakingBlock + Slot] = C.S.BlockPictures[Object.B];
		C.S.BreakingMasks[Slot] = MaskOf(C, Object.B);
		C.ShowBlock(Object.B, Object.HomeY, Object.HomeX);
		return true;
	}

	void PutToSleep(FPlayContext& C, int32 Index)
	{
		const FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
		C.S.ObjectUsed[static_cast<std::size_t>(Index)] = 0;
		C.S.Awake[GridIndex(Object.TileX, Object.TileY)] = 0;
		if (Object.Behaviour == ObjectBehaviour::BreakingBlock)
		{
			ReturnBlock(C, Object, Object.E);
		}
		else if (Object.Behaviour == ObjectBehaviour::Bridge)
		{
			ReleaseBridge(C, Object);
		}
	}

	void ReleaseObjects(FPlayContext& C)
	{
		FPlayState& S = C.S;
		// The last place is forgotten: what sat there goes on in the next life.
		const uint8 Last = S.ObjectUsed.back();
		for (int32 Index = 0; Index < ObjectCount; ++Index)
		{
			if (S.ObjectUsed[static_cast<std::size_t>(Index)] != 0)
			{
				PutToSleep(C, Index);
			}
		}
		S.ObjectUsed.back() = Last;
		S.Awake.fill(0);
	}
}
