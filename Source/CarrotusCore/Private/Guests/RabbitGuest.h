#pragma once

#include "GuestArms.h"
#include "GuestGround.h"
#include "GuestPictures.h"
#include "GuestVoice.h"
#include "Guests/Blows.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz1/Play/ObjectState.h"
#include "PanelFace.h"

#include <memory>

namespace Carrotus::Guests
{
	/** What a guest needs of the player's copy of the second game. */
	struct FGuestFiles
	{
		Jazz2::FProgramTables Tables;
		Jazz2::FAnimationBank Bank;
		std::shared_ptr<const std::vector<Jazz2::FSample>> Samples;
		std::shared_ptr<const Jazz2::FFirstJazz> FirstJazz;
		FColourSet Colours{};
		/** None of the first game's Jazz. */
		Jazz1::FGuestPortrait Portrait;
		/** It is that of somebody the player has made, of whom the port has no drawing. */
		bool bHasOwnFace = false;
	};

	/** The second game's rabbits, or Jazz as if he were one, in the levels of the first: they move as in their own game, on the ground of this one, or are led. */
	class FRabbitGuest final : public Jazz1::IGuest
	{
	public:
		FRabbitGuest(FGuestFiles Files, int32 InCharacter);

		void SetStyle(EPlayStyle Style) override { Ground.World.Style = Style; }
		bool IsLed() const override { return Ground.World.Style == EPlayStyle::FirstGame && !bTaken; }
		bool IsHeld() const override;
		FRabbitGuest* Rabbit() override { return this; }
		bool IsSeen() const override { return Character != Jazz2::Character::FirstJazz || !IsLed(); }
		void SetArms(EPlayStyle Of) override { Arms.SetOn(Of == EPlayStyle::SecondGame); }
		bool Fires(uint8 Weapon) const override { return Arms.Fires(Weapon); }
		std::optional<int32> WaitToFire(const Jazz1::FPlayer& Player) const override { return Arms.WaitToFire(Player); }
		void Shoot(Jazz1::IGuestTargets& Targets) override;
		float Blast() const override { return Ground.Output.Blast[0]; }
		void BreakIce(Jazz1::FPoint Place, bool bByBlow) override { BrokenIce.push_back({Place, bByBlow}); }
		FColourSet InIce(const FColourSet& Colours) const override;
		std::vector<uint8> PaintWindows(std::span<const Jazz1::FPanelInk> Inks) const override;
		void EnterLevel(const Jazz1::FPlayWorld& Level) override;
		bool Fits(const Jazz1::FPlayState& Play) override { return FitsAt(Play.Player.X, Play.Player.Y); }
		bool IsStopped() const override;
		void Move(const Jazz1::FPlayWorld& Level, Jazz1::FPlayState& Play) override;
		void Follow(const Jazz1::FPlayWorld& Level, Jazz1::FPlayState& Play) override;
		bool Stands() const override { return bStands; }
		bool Say(Jazz1::EGuestWord Word) override;
		void EnterStage() override { Voice.Silence(); }
		bool LeapInStage() override;
		Jazz1::FPoint Gun() override;

		bool Strikes() const override { return Blows.bStrikes; }
		Jazz1::EGuestTouch Touch(int32 Object, bool bInIce) override;
		void EndStrike(bool bGoesOn) override;

		void PutOn(FImageSheet& Sheet) override;
		const FColourSet& Colours() const override { return OwnColours; }
		void Show(std::vector<FFrameItem>& Items) const override { Pictures.Show(Ground, Items); }
		void ShowFace(std::vector<FFrameItem>& Items) const override { Face.Show(IGuest::OwnColours, LevelColours, Items); }
		const Jazz1::FGuestPortrait& Portrait() const override { return OwnPortrait; }

		void SetVolume(int32 Volume) override { Voice.SetVolume(Volume); }
		void AddSound(std::span<int16> Out) override { Voice.AddTo(Out); }

		const Jazz2::FPlayer& Player() const { return Ground.State.Players[0]; }

		// The annex (RabbitVisit.cpp) -----------------------------------------------------------------------------------
		/** From now on the rabbit is let to these things, which live in a world of their own, and knows what they do to its tiles. */
		void GoWith(Jazz2::FPlayState& Things);
		/** The rabbit as it stands there now, with all that the first game has done to it since its own step. */
		const Jazz2::FPlayer& SetOut(const Jazz1::FPlayer& Now);
		/** What the things have made of it. Whoever goes the first game's way is taken out of that one's hands while they have them in their power. */
		void ComeBack(const Jazz2::FPlayer& Is, Jazz1::FPlayer& Now);
		/** The rabbit is shown only when it is back. */
		void ShowAfterVisit();
		FGuestGround& OwnGround() { return Ground; }
		bool GoesFirstWay() const { return Ground.World.Style == EPlayStyle::FirstGame; }

	private:
		/** What the first game was told of the player at the end of the step before: what is different now it has done itself. */
		struct FGiven
		{
			int32 X = 0;
			int32 Y = 0;
			int32 SpeedX = 0;
			bool bPushed = false;
			bool bThrown = false;
		};
		struct FBrokenIce
		{
			Jazz1::FPoint Place;
			bool bByBlow = false;
		};
		/** What was under way when the latest step began, for blows that go through what they break. */
		struct FBlow
		{
			int32 Special = 0;
			int32 Stomp = Jazz2::FPlayer::NoStomp;
			int32 SpeedX = 0;
			int32 SpeedY = 0;
		};

		/** What the rabbit has to do with among those things, each with a place of its own on its ground. */
		enum ELentPlace : std::size_t
		{
			Below,
			Held,
			Touched,
			Ridden,
			LentPlaces,
		};
		/** Its own game looks for these things on the ground it moves on: they are there while it does. */
		void Borrow();
		void HandBack();
		int32 Lend(int32 Number, ELentPlace Place);
		int32 Return(int32 Number) const;
		bool IsWithThing(int32 Number) const { return Things != nullptr && Number > 0 && Number < static_cast<int32>(Things->Objects.size()); }
		bool IsMovedByTile();
		void LeaveThings();

		Jazz2::FPlayer& Me() { return Ground.State.Players[0]; }
		Jazz2::FStepContext Context() { return {Ground.World, Ground.State, Ground.Output}; }
		Jazz2::FStepContext BeginStep(const Jazz1::FPlayWorld& Level, const Jazz1::FPlayState& Play);
		void EndStep(Jazz2::FStepContext& C, const Jazz1::FPlayWorld& Level, const Jazz1::FPlayer& Now);

		bool FitsAt(int32 X, int32 Y);
		void TakeOver(Jazz2::FStepContext& C, const Jazz1::FPlayState& Play);
		void BeThrown();
		void Hold(const Jazz1::FPlayState& Play);
		void SettleUnderCeiling(Jazz2::FStepContext& C);
		void StayInLevel();
		void GiveBack(Jazz1::FPlayState& Play);
		void TakeKeys(const Jazz1::FPlayState& Play);
		void MakeHeard(Jazz2::FStepContext& C);
		void ShowDeath(Jazz2::FStepContext& C, const Jazz1::FPlayWorld& Level, const Jazz1::FPlayer& Now);
		void BeLed(const Jazz1::FPlayState& Play);
		void PullTrigger(const Jazz1::FPlayer& Now);
		void GoUnseen(Jazz2::FStepContext& C);
		void TurnBoard(const Jazz1::FPlayer& Now);
		void SayLastWords(Jazz2::FStepContext& C, const Jazz1::FPlayState& Play);
		int32 SpeedOfJump(int32 JumpSpeed);

		int32 Character;
		FGuestGround Ground;
		FGuestArms Arms;
		FGuestPictures Pictures;
		FPanelFace Face;
		Jazz1::FGuestPortrait OwnPortrait;
		FColourSet OwnColours;
		/** As they were before the white among them got its place. */
		FColourSet FigureColours;
		/** As one stands there who has done nothing yet. */
		Jazz2::FPlayer Fresh;
		FGiven Given;
		FBlow Blow;
		Jazz2::FPlayState* Things = nullptr;
		/** Their numbers among the things. */
		std::array<int32, LentPlaces> Lent{};
		/** One of the things, or a tile of the second game's, moves who otherwise goes the first game's way. */
		bool bTaken = false;
		/** Not while the first game's own Jazz is there in the guest's stead, or a guise of his. */
		bool bIsSeenNow = true;
		bool bStands = false;
		int32 StepsStopped = 0;
		/** What is to be said in the next step. */
		std::array<bool, Jazz1::GuestWordCount> Words{};
		bool bSaidLastWords = false;
		/** Its shards fly from the next step on. */
		std::vector<FBrokenIce> BrokenIce;
		/** The latest jump speed of the first game that was looked at, and what its jumps need here. */
		int32 JumpOfLevel = 0;
		int32 JumpHere = 0;

		FBlows Blows;

		FGuestVoice Voice;
	};
}
