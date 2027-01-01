#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	/** Which of the player's animations is which move, where play asks for one by itself. */
	namespace PlayerMove
	{
		inline constexpr std::size_t FireLeft = 6;
		inline constexpr std::size_t FireRight = 7;
		inline constexpr std::size_t CrouchLeft = 8;
		inline constexpr std::size_t CrouchRight = 9;
		inline constexpr std::size_t StandLeft = 0x12;
		inline constexpr std::size_t StandRight = 0x13;
		inline constexpr uint8 IdleLong = 0x14;
		inline constexpr std::size_t Death = 0x1e;
	}

	/** What the keys do to the player this step. */
	void SteerPlayer(FPlayContext& C);
	/** What they do to a guest, who moves by themselves: looking up and down, and the weapons. */
	void SteerGuest(FPlayContext& C);
	/** Fires what the player and the bird have to fire. A guest's shot is only due then: it leaves once they are seen with their weapon raised. */
	void FirePlayer(FPlayContext& C);
	/** The weapon goes off. */
	void FireWeapon(FPlayContext& C);
	/** So does the bird's, at what it sees. */
	void FireBird(FPlayContext& C);
	/** The picture of who fires as the player stands now, which says where the weapon ends. */
	uint8 AnimationToFire(const FPlayer& Player);
	/** Goes on to the best weapon that has anything left. */
	void TakeLoadedWeapon(FPlayContext& C);

	/** Standing about, being pushed, then a step sideways and one up or down. */
	void MovePlayer(FPlayContext& C);
	/** Steering and moving of a guest. */
	void StepGuest(FPlayContext& C, bool bSteered);
	/** Guests fall further in a step than a plank is thick, and land on it all the same. YBefore is the player's place before it. */
	void LandOnBridge(FPlayContext& C, int32 YBefore);
	/** Shows a guest's shots where the guest is not seen: otherwise they are among the guest's own pictures. */
	void ShowGuestShots(FPlayContext& C);
	void StepGuestShots(FPlayContext& C);
	/** The same for what the things of the second game fire. */
	void StepAnnexShots(FPlayContext& C);
	/** The ice around an object flies apart, as its own game shows it. */
	void BreakIce(FPlayContext& C, const FObject& Object, bool bByBlow);
	/** A guest meets something that lives or breaks: true where that comes out other than for Jazz. */
	bool MeetGuest(FPlayContext& C, int32 Index);
	/** What the player stands on takes them along. */
	void CarryPlayer(FPlayContext& C);

	/** Finds the animation for what the player does. */
	void ChooseAnimation(FPlayContext& C);
	/** On the edge the player waves their arms; which way their feet hang over matters. */
	bool IsOnEdge(const FPlayer& Player);

	/** Who was hurt lately and still suffers from it is seen now in their own colours, now in a single one. */
	inline bool IsBlinking(const FPlayer& Player)
	{
		return (Player.bHurt || (Player.BlinkTime >= 1 && !Player.bThrown)) && Player.Health < Player.FullHealth;
	}

	/** Shows the player, lets their times run down, and ends their life when it is over. */
	void LivePlayer(FPlayContext& C);

	/** The sparks of invulnerability, or the shields in their stead. */
	void StepSparks(FPlayContext& C);
	void StepBird(FPlayContext& C);

	/** Reads the grid of the level anew, as its file has it. */
	void ReloadGrid(FPlayContext& C);
}
