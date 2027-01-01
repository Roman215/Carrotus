#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	/** The numbers and the weapon of the panel run after the player's. */
	void StepPanel(FPlayContext& C);
	/** Another weapon's picture turns in from above; says what its window shows of that after a step. */
	EWeaponPicture TurnIn(FPanel& Panel, uint8 Weapon);
	/** How much the enemy that ends a level has left, in the view of whose turn it is. */
	void ShowBossBar(FPlayContext& C);
	/** The bar goes on moving after a hit. */
	void StepBossBar(FPlayContext& C);
	/** The words over the picture go their way. */
	void StepMessage(FPlayContext& C);
	/** One step of it. */
	void Pass(FMessage& Message, bool bOddStep);
}
