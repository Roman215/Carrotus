#pragma once

#include "AnnexGifts.h"
#include "AnnexPictures.h"
#include "GuestArms.h"
#include "GuestGround.h"
#include "GuestVoice.h"
#include "Jazz1/Play/Annex.h"
#include "Jazz1/Play/PlayContext.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "RabbitGuest.h"
#include "SameSets.h"

namespace Carrotus::Guests
{
	/** The second game's things in a level of the first, as solid ground of their own lies under them and as the guests' own engine moves them. */
	class FAnnex final : public Jazz1::IAnnex
	{
	public:
		/** Drawn is the files' bank without the pictures of the players, whom their guests show. */
		FAnnex(FGuestFiles Files, Jazz2::FAnimationBank Drawn);

		void EnterLevel(const Jazz1::FPlayWorld& World, const Jazz1::FPlayState& State, std::span<Jazz1::IGuest* const> Guests) override;
		void SetGuests(std::span<Jazz1::IGuest* const> Guests) override;
		void Step(Jazz1::FPlayContext& C) override;
		std::vector<uint8> Keep() const override { return Jazz2::KeepPlay(Ground.State); }
		void GoOn(std::span<const uint8> Kept) override;

		// AnnexShots.cpp
		bool MeetShot(Jazz1::FPlayContext& C, const Jazz1::FAnnexShot& Shot) override;
		void MeetGuestShots(Jazz1::FPlayContext& C) override;
		void Shoot(Jazz1::IGuestTargets& Targets) override;
		void BlowUpAll(Jazz1::FPlayContext& C) override;
		bool LosesBird(int32 Player) override;

		void PutOn(FImageSheet& Sheet) override { Pictures.PutOn(Sheet); }
		void Show(FImageSheet& Sheet, const Jazz1::FAnnexView& View, std::vector<FFrameItem>& Items) override { Pictures.Show(Sheet, Ground, View, Items); }
		const FColourSet& Colours() const override { return Pictures.Colours(); }
		FColourSet Painted(uint8 Set, const FColourSet& Seen) const override { return Pictures.Painted(Set, Seen); }

		void SetVolume(int32 Volume) override { Voice.SetVolume(Volume); }
		void AddSound(std::span<int16> Out) override { Voice.AddTo(Out); }

		const Jazz2::FPlayState& State() const { return Ground.State; }

	private:
		struct FVisitor
		{
			FRabbitGuest* Guest = nullptr;
			/** The guest's pictures among the annex's, and the other way round. */
			FSameSets There;
			FSameSets Back;
			/** As they set out in the latest step. */
			Jazz2::FPlayer Before;
			/** Not while they are out, or their life ends or has not begun again. */
			bool bIsHere = false;
			/** They have not been here yet. */
			bool bIsNew = true;
		};

		Jazz2::FStepContext Things() { return {Ground.World, Ground.State, Ground.Output}; }
		FVisitor& VisitorOf(const Jazz1::FPlayContext& C) { return Visitors[static_cast<std::size_t>(C.S.Turn)]; }

		void Arrive(Jazz1::FPlayContext& C, Jazz2::FStepContext& Here);
		void Depart(Jazz1::FPlayContext& C, Jazz2::FStepContext& Here);
		void WakeAround(Jazz1::FPlayContext& C, Jazz2::FStepContext& Here);
		/** What the player's tile does beside moving them. */
		void MeetTile(Jazz1::FPlayContext& C, Jazz2::FStepContext& Here);
		void EndLevel(Jazz1::FPlayContext& C, bool bIsSecret);
		/** A sign has said so, in this step or since the one before. */
		void HeedSigns(Jazz1::FPlayContext& C);
		void StepRush(Jazz1::FPlayContext& C);
		void MakeHeard(Jazz2::FStepContext& Here);

		/** Does something to the things between two steps. What comes of it for the player whose turn it is becomes theirs at once, as they set out anew for the next step. */
		template <typename TDo>
		void Strike(Jazz1::FPlayContext& C, TDo Do)
		{
			Jazz2::FPlayer& V = Ground.State.Players[static_cast<std::size_t>(C.S.Turn)];
			const Jazz2::FPlayer Was = V;
			Do();
			GiveWhatWasTaken(C, Was, V);
		}
		void GoOff(Jazz2::FStepContext& Here, const Jazz2::FBlast& Blast, int32 Maker);
		void SetOffTnt(Jazz2::FStepContext& Here, Jazz2::FObject& Tnt) const;

		FGuestGround Ground;
		FGuestArms Arms;
		FAnnexPictures Pictures;
		FGuestVoice Voice;
		std::array<FVisitor, Jazz2::MostPlayers> Visitors;
		std::vector<Jazz2::FSoundOrder> Heard;
	};
}
