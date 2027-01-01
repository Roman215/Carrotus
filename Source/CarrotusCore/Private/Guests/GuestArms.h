#pragma once

#include "Jazz1/Play/Guest.h"
#include "Jazz2/Play/StepContext.h"

namespace Carrotus::Guests
{
	/** Whose shots are meant: a player's as the second game numbers makers, with whom go those that are nobody's, or all there are. */
	inline constexpr int32 AnyMaker = -1;

	/** Looks at what has just been fired. YOfJazz is where a shot of the first game's own would fly, and RowsBelow how far below each of the shots, by their places among the things. */
	void NoteShots(const Jazz2::FStepContext& C, int32 Whose, int32 YOfJazz, std::span<uint8> RowsBelow);
	/** What is under way strikes the first game's things, and so does what has gone off. */
	void ShootAt(Jazz2::FStepContext& C, Jazz1::IGuestTargets& Targets, int32 Whose, std::span<uint8> RowsBelow);

	/**
	 * The second game's weapons in the first one's levels. They strike the first game's things. Each stands for one that game knows and fires as often as there is something to
	 * fire for that; those that are like none there have numbers of their own, and are only for who has them without end.
	 */
	class FGuestArms
	{
	public:
		void SetOn(bool bInOn) { bOn = bInOn; }
		bool AreOn() const { return bOn; }
		/** Whether one of these stands for that weapon of the first game. */
		bool Fires(uint8 Weapon) const;
		/** For how many steps a held key waits for the next shot; nothing where each takes a press of its own. */
		std::optional<int32> WaitToFire(const Jazz1::FPlayer& Now) const;

		/** Room is how many things there can be on the ground they are fired on. */
		void EnterLevel(std::size_t Room = Jazz2::FPlayState::ObjectsAlone);
		/** Gives a player of the second game the weapon that stands for the one in hand. */
		void Load(Jazz2::FPlayer& P, const Jazz1::FPlayer& Now) const;
		/** Takes from the first game's shots what has been fired since. */
		void Unload(const Jazz2::FPlayer& P, Jazz1::FPlayer& Now);

		void NoteShots(const Jazz2::FStepContext& C, int32 YOfJazz) { Guests::NoteShots(C, AnyMaker, YOfJazz, RowsBelow); }
		void Shoot(Jazz2::FStepContext& C, Jazz1::IGuestTargets& Targets) { ShootAt(C, Targets, AnyMaker, RowsBelow); }
		/** Adds whom a seeker that is under way could fly to. */
		static void FindQuarry(const Jazz2::FPlayState& State, const Jazz1::IGuestTargets& Targets, std::vector<Jazz2::FQuarry>& Quarry);

	private:
		bool bOn = false;
		/** What the toaster has burnt of the first game's shot it is at. */
		int32 FlamesUsed = 0;
		std::vector<uint8> RowsBelow;
	};
}
