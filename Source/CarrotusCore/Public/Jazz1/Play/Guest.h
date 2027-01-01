#pragma once

#include "Foundation/Colour.h"
#include "Guests/PlayStyle.h"
#include "Jazz1/Play/Hero.h"
#include "Jazz1/Play/PlayerState.h"
#include "Presentation/Frame.h"

#include <optional>
#include <span>
#include <vector>

namespace Carrotus
{
	class FImageSheet;
}

namespace Carrotus::Guests
{
	class FRabbitGuest;
}

namespace Carrotus::Jazz1
{
	struct FPlayState;
	struct FPlayWorld;

	/** What comes of it when a guest meets something with a health of its own. */
	enum class EGuestTouch : uint8
	{
		Hurts,
		/** A kick or a stomp of the guest's lands. */
		Strikes,
		/** One has just landed there, and nothing comes of the touch. */
		Passes,
	};

	/** What Jazz has a word of his own for. */
	enum class EGuestWord : uint8
	{
		/** Somebody or something has hurt him. */
		Hurt,
		/** He jumps by the first game's rules. */
		Leap,
		Eat,
		Cheer,
	};
	inline constexpr std::size_t GuestWordCount = 4;

	/** Guests are taller than Jazz: so many rows higher than his are their middle and the top of their head. */
	namespace GuestHeight
	{
		inline constexpr int32 MiddleAbove = 12;
		inline constexpr int32 HeadAbove = 24;
	}

	/** What lives or breaks in a level, as the weapons of a guest's own game find it. Places are pixels of the level. */
	class IGuestTargets
	{
	public:
		virtual ~IGuestTargets() = default;

		/** The first of them that a box touches; -1 for none. */
		virtual int32 FirstIn(const Carrotus::FBox& Box) const = 0;
		virtual int32 Count() const = 0;
		/** Nothing where there is none of this number. */
		virtual std::optional<FPoint> MiddleOf(int32 Index) const = 0;
		virtual void Hurt(int32 Index, int32 Strength, FPoint Place, bool bToRight) = 0;
		/** Whether it is one to be hunted. */
		virtual bool IsFoe(int32 Index) const = 0;
		/** Puts it in ice for so many steps; false where ice only hurts it. */
		virtual bool Freeze(int32 Index, uint8 Steps) = 0;
	};

	/** A guest's face as their own game shows it, in the numbers of their own colours. */
	struct FGuestPortrait
	{
		int32 Width = 0;
		int32 Height = 0;
		/** Row by row. */
		std::vector<uint8> Pixels;
		/** The number where nothing of it is. */
		uint8 Clear = 0;

		bool IsThere() const { return !Pixels.empty(); }
		uint8 At(int32 X, int32 Y) const { return Pixels[static_cast<std::size_t>(Y * Width + X)]; }
	};

	/** One of the numbers that the panel's pictures are made of, and its colour, which is the same in every level. */
	struct FPanelInk
	{
		uint8 Number = 0;
		FColour Colour{};
	};

	/**
	 * Someone from another game who is played in Jazz's stead, or Jazz himself moving as he does there. A guest looks and sounds
	 * by the rules of that game, and moves and shoots by them or by the first one's; the level and its things stay the first game's.
	 */
	class IGuest
	{
	public:
		virtual ~IGuest() = default;

		/** Whose way the guest goes from the next step on. */
		virtual void SetStyle(EPlayStyle Style) = 0;
		/** The guest goes the first game's way, which then does all the moving. Not while a thing of the second game has them in its power. */
		virtual bool IsLed() const = 0;
		/** Something of the second game holds the guest: a pole, a tube, a vine or whatever they ride. Until it lets go nothing of the first moves them. */
		virtual bool IsHeld() const = 0;
		/** The guest as those things know them; nothing for one they do not. */
		virtual Guests::FRabbitGuest* Rabbit() { return nullptr; }
		/** False for who is Jazz as the first game shows and moves him itself, and only carries another game's weapons. */
		virtual bool IsSeen() const = 0;

		/** Whose weapons the guest carries. */
		virtual void SetArms(EPlayStyle Of) = 0;
		/** Whether one of theirs stands for this weapon of the first game: that one fires them by itself, in Move or Follow, and uses up the first game's shots. */
		virtual bool Fires(uint8 Weapon) const = 0;
		/** For how many steps a held key waits for the next shot of theirs; nothing where each shot takes a press of its own. */
		virtual std::optional<int32> WaitToFire(const FPlayer& Player) const = 0;
		/** What has been fired strikes whom it meets. */
		virtual void Shoot(IGuestTargets& Targets) = 0;
		/** Ice that one of theirs had put around something breaks there: by a shot, or into more pieces by a blow. */
		virtual void BreakIce(FPoint Place, bool bByBlow) = 0;
		/** The colours of the level as they look in that ice. */
		virtual FColourSet InIce(const FColourSet& Colours) const = 0;
		/** The panel's windows for the weapons from FirstLentWeapon on, one after another, each as large as the panel's own. */
		virtual std::vector<uint8> PaintWindows(std::span<const FPanelInk> Inks) const = 0;

		virtual void EnterLevel(const FPlayWorld& World) = 0;
		/** Whether there is room for the guest's body where the player is. */
		virtual bool Fits(const FPlayState& State) = 0;
		/** Whether the guest has been walking against something for some steps and got nowhere. */
		virtual bool IsStopped() const = 0;
		/** A step in place of the player's own: takes over what the level has done to the player, moves, and says where that led. */
		virtual void Move(const FPlayWorld& World, FPlayState& State) = 0;
		/** A step in which the first game has moved the player, and the guest only goes along. */
		virtual void Follow(const FPlayWorld& World, FPlayState& State) = 0;
		/** Whether the latest step left the guest on ground of their own finding: on a slope the broader ones stand higher than Jazz. */
		virtual bool Stands() const = 0;
		/** The guest says it in Jazz's stead. False where his own word is right for them too. */
		virtual bool Say(EGuestWord Word) = 0;
		/** In a bonus stage nothing but the guest's voice takes part, and nothing of the level before is heard any more. */
		virtual void EnterStage() = 0;
		/** The guest is heard to leap there. False where Jazz's own sound is right for them. */
		virtual bool LeapInStage() = 0;
		/** The tip of the weapon in the latest step's picture, in pixels: ahead of the middle of the body, and below the player's corner. */
		virtual FPoint Gun() = 0;

		/** Whether a kick or a stomp is under way. */
		virtual bool Strikes() const = 0;
		/** What is in ice harms nobody, and breaks when someone runs into it. */
		virtual EGuestTouch Touch(int32 Object, bool bInIce) = 0;
		/** After a strike: what it hit is no more and lets the guest through, or throws them back. */
		virtual void EndStrike(bool bGoesOn) = 0;
		/** Something hurts them. True for whom that is an affair of their own game, and nothing comes of it here. */
		virtual bool TakeHurt() { return false; }
		/** How near to them something of their own game went off in the latest step, as in FOwnOutput. */
		virtual float Blast() const { return 0.0f; }

		virtual void PutOn(FImageSheet& Sheet) = 0;
		/** Which set of colours a picture of the guest's has: the level's, or their own. In a frame that is the set of who looks at it; other guests have others there. */
		static constexpr uint8 LevelColours = 0;
		static constexpr uint8 OwnColours = 1;
		/** The level's, with those that a character of the player's own who plays as Jazz does brings. They are the level's alone where he plays himself. */
		static constexpr uint8 HeroColours = 0xff;
		/** The keys of all guests' pictures lie from the one to the other, so that nothing else of a level has one of them. */
		static constexpr uint32 FirstKey = 0x20000000;
		static constexpr uint32 LastKey = 0xbfffffff;
		/** Their own, in the shades of the first game, from 0 to 63. */
		virtual const FColourSet& Colours() const = 0;
		/** What the latest step shows of the guest, or of their weapons alone where they are not seen. In pixels of the level; layers are left to who asks. */
		virtual void Show(std::vector<FFrameItem>& Items) const = 0;

		/** The guest beside the number of lives, in as many pictures as it takes, from the corner of the panel's place for it. None for who looks as the panel has it. */
		virtual void ShowFace(std::vector<FFrameItem>& Items) const = 0;
		/** For what a level shows of the player's face. There is none for whom Jazz's own is right. */
		virtual const FGuestPortrait& Portrait() const = 0;

		/** Up to 255, as the first game's. */
		virtual void SetVolume(int32 Volume) = 0;
		/** Mixes what is heard of the guest into sound that is there already. From any thread. */
		virtual void AddSound(std::span<int16> Out) = 0;
	};
}
