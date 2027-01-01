#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	/** Something hit the player: the bird, a shield or their health takes it, if they can be hurt at all. */
	void HurtPlayer(FPlayContext& C);
	/** The bird is driven off, and flies away along a trail of its own. */
	void ScareBird(FPlayer& Player);
	/** A shield takes a hit; false where there is none. */
	bool LoseShield(FPlayer& Player);

	/** Feels the blocks around the player, and the event of the tile they are in. */
	void TouchBlocks(FPlayContext& C);
	/** Of them the ones below. */
	void FeelGround(FPlayContext& C);
	/** Tiles that hurt whoever is in them. */
	void TouchSpikes(FPlayContext& C);
	/** Settles what the player's touching things does. */
	void TouchObjects(FPlayContext& C);

	/** The player has an object that is of use to them. */
	void PickUp(FPlayContext& C, FObject& Object);
	/** What some of these do. A guise that flies has no use for a board. */
	void TakeBoard(FPlayer& Player);
	void LoseBoard(FPlayContext& C);
	void FireFaster(FPlayer& Player);
	/** The blast that strikes everything awake. */
	void BlowUpAll(FPlayContext& C);
}
