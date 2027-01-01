#pragma once

#include "Guests/FirstThings.h"
#include "Jazz1/Play/Annex.h"
#include "Jazz1/Play/PlayContext.h"
#include "Jazz2/Play/StepContext.h"

namespace Carrotus::Guests
{
	/** A place in pixels of the first game's numbers, which go round where a column to the left of its first is taken for a large one. */
	inline int32 PixelsOfColumn(int32 Column) { return static_cast<int16>(static_cast<uint16>(Column * Jazz1::PixelsPerColumn)); }

	/** The level as its tiles stand now, in the cells of the first game. */
	class FLevelGround final : public Jazz1::IGround
	{
	public:
		FLevelGround(const Jazz2::FStepContext& InC, const FFirstRegion& InRegion) : C(InC), Region(InRegion) {}
		bool IsFree(int32 Y, int32 Column) const override;
		std::optional<int32> GroundFrom(int32 Y, int32 Column) const override;

	private:
		/** The same for one row of pixels alone. */
		bool IsRowFree(int32 Y, int32 Column) const;

		const Jazz2::FStepContext& C;
		const FFirstRegion& Region;
	};

	/** A player of the level as the first game's things meet them. Nothing moves them here, and they show themselves. */
	class FHost final : public Jazz1::IGuest
	{
	public:
		FHost(Jazz2::FStepContext& InC, FFirstRegion& InRegion, int32 InIndex) : C(InC), Region(InRegion), Index(InIndex) {}

		bool Stands() const override { return !Me().bRoomBelow; }
		bool Strikes() const override { return Region.Blows[static_cast<std::size_t>(Index)].bStrikes; }
		Jazz1::EGuestTouch Touch(int32 Object, bool bInIce) override;
		void EndStrike(bool bGoesOn) override;
		bool TakeHurt() override;
		bool Say(Jazz1::EGuestWord Word) override;
		void Shoot(Jazz1::IGuestTargets& Targets) override;
		void BreakIce(Jazz1::FPoint Place, bool bByBlow) override;

		void SetStyle(EPlayStyle) override {}
		bool IsLed() const override { return false; }
		bool IsHeld() const override { return true; }
		bool IsSeen() const override { return true; }
		void SetArms(EPlayStyle) override {}
		bool Fires(uint8) const override { return false; }
		std::optional<int32> WaitToFire(const Jazz1::FPlayer&) const override { return std::nullopt; }
		FColourSet InIce(const FColourSet& Colours) const override { return Colours; }
		std::vector<uint8> PaintWindows(std::span<const Jazz1::FPanelInk>) const override { return {}; }
		void EnterLevel(const Jazz1::FPlayWorld&) override {}
		bool Fits(const Jazz1::FPlayState&) override { return true; }
		bool IsStopped() const override { return false; }
		void Move(const Jazz1::FPlayWorld&, Jazz1::FPlayState&) override {}
		void Follow(const Jazz1::FPlayWorld&, Jazz1::FPlayState&) override {}
		void EnterStage() override {}
		bool LeapInStage() override { return false; }
		Jazz1::FPoint Gun() override { return {}; }
		void PutOn(FImageSheet&) override {}
		const FColourSet& Colours() const override { return C.World.Tileset.Colours; }
		void Show(std::vector<FFrameItem>&) const override {}
		void ShowFace(std::vector<FFrameItem>&) const override {}
		const Jazz1::FGuestPortrait& Portrait() const override;
		void SetVolume(int32) override {}
		void AddSound(std::span<int16>) override {}

	private:
		Jazz2::FPlayer& Me() const { return C.S.Players[static_cast<std::size_t>(Index)]; }

		Jazz2::FStepContext& C;
		FFirstRegion& Region;
		int32 Index;
	};

	/** The second game's own things, which the bird's shots strike too. */
	class FLevelThings final : public Jazz1::ITakesShots
	{
	public:
		FLevelThings(Jazz2::FStepContext& InC, const FFirstRegion& InRegion) : C(InC), Region(InRegion) {}
		bool MeetShot(Jazz1::FPlayContext& F, const Jazz1::FAnnexShot& Shot) override;

	private:
		Jazz2::FStepContext& C;
		const FFirstRegion& Region;
	};

	/** What a step in one region has done to a player, for all regions together. */
	struct FDone
	{
		bool bCarried = false;
		bool bPushed = false;
	};

	/** Whether a bird or a shield of the first game's goes with somebody. */
	bool HasCompanions(const Jazz1::FPlayer& Now);
	/** Whether what a player sees reaches into a region, or nearly so. Things may have left it a little. */
	bool IsInSight(const Jazz2::FPlayWorld& World, const FFirstRegion& Region, const Jazz2::FPlayer& P);

	/** A step of one region, with the players who are near. */
	class FRegionStep
	{
	public:
		FRegionStep(Jazz2::FStepContext& InC, const FFirstThings& InThings, int32 InNumber);
		void Run(std::span<FDone> Done);

	private:
		// FirstVisits.cpp
		void Arrive(int32 Index);
		void Depart(int32 Index, FDone& Done);
		/** What only lasts until the next is taken, of the player whose turn it is. */
		void TakeSafety();
		void TakeGifts(int32 Index);
		void HeedSigns(int32 Index);

		void Wake();
		void StepCompanions();
		void ShowAll(int32 First, int32 End, bool bOverPlayers);
		void MakeHeard();
		/** Whether the region has the player's shields and bird. */
		bool IsHomeOf(int32 Index) const { return C.S.First.Visitors[static_cast<std::size_t>(Index)].Home == Number; }

		Jazz2::FPlayer& PlayerOf(int32 Index) { return C.S.Players[static_cast<std::size_t>(Index)]; }
		FFirstVisitor& VisitorOf(int32 Index) { return C.S.First.Visitors[static_cast<std::size_t>(Index)]; }

		/** What the first game was told of a player: what is different at the end it has done. */
		struct FGiven
		{
			int16 X = 0;
			int16 Y = 0;
			int16 SpeedX = 0;
			int16 Health = 0;
			bool bWasPushed = false;
		};

		Jazz2::FStepContext& C;
		const FFirstThings& Things;
		int32 Number;
		FFirstRegion& Region;
		Jazz1::FPlayState& S;
		Jazz1::FPlayOutput Out;
		FLevelGround Ground;
		FLevelThings Others;
		std::array<FHost, Jazz2::MostPlayers> Hosts;
		std::array<Jazz1::IGuest*, Jazz2::MostPlayers> Guests;
		Jazz1::FPlayContext F;
		std::array<FGiven, Jazz2::MostPlayers> Given{};
		std::array<bool, Jazz2::MostPlayers> bAreNear{};
	};
}
