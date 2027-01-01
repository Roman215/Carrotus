#pragma once

#include "Jazz2/Play/StepContext.h"

// The first game's things in a level of the second: they live by their own rules in regions of their own, and what they do to a player becomes the second game's.
namespace Carrotus::Guests
{
	/** The level begins: they are where they were put. */
	void PlaceFirstThings(const Jazz2::FPlayWorld& World, Jazz2::FPlayState& State);
	/** They are seen as far as the level itself. */
	void FitViewOfFirstThings(Jazz2::FPlayWorld& World);
	/** Puts their pictures and sounds with those of a level that is about to begin. */
	void LoadFirstThings(const Jazz2::FAnimationLibrary& Library, Jazz2::FPlayWorld& World);

	/** Between the players' own steps and those of what they have fired. */
	void NoteShotsAtFirstThings(Jazz2::FStepContext& C);
	/** They move, and the players meet them. Pictures of theirs that are before the players go to OverPlayers. */
	void StepFirstThings(Jazz2::FStepContext& C);
	/** Something hurts a player: whether a bird or a shield of the first game's takes it. */
	bool TakesHit(Jazz2::FPlayState& State, int32 Player);

	/** The level goes on from where a player was last seen to: a sign stands there. */
	void KeepPlaceForAll(Jazz2::FStepContext& C, int32 X, int32 Y);
}
