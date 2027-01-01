#pragma once

#include "Jazz1/Picture/PlayHud.h"
#include "Jazz1/Picture/PlayImages.h"
#include "Jazz1/Play/Play.h"
#include "Presentation/Frame.h"

#include <array>

namespace Carrotus::Jazz1
{
	/** The panel as the steps of play left it: much of it is drawn only when it changes. */
	class FPanelPicture
	{
	public:
		/** The original's panel is its 32 rows and a line below them. */
		static constexpr int32 Height = 32;

		void Begin(const FPlayState& State);
		void Step(const FPlayState& State, const FPlayOutput& Output);
		/** Level counts from 1, and 0 is none. */
		void Draw(int32 Level, const FPlayState& State, const FPanelImages& Images, uint8 Layer, FFrame& Frame) const;
		/** Where Jazz's face is painted, for that of somebody else. */
		static constexpr FPoint Face{88, 17};
		/** What it tells, for a HUD that shows it in another way. */
		FHudContent Content(const FPlayState& State) const;

	private:
		/** A row of the weapon's window: which picture it comes from. */
		struct FWeaponRow
		{
			uint8 Weapon = 0;
			uint8 Row = 0;
		};

		void StepHealth(const FPlayState& State, bool bAlways);
		void DrawHealth(uint8 Layer, FFrame& Frame) const;
		void StepWeapon(const FPlayState& State, const FPlayOutput& Output);
		void DrawNoise(uint8 Layer, FFrame& Frame) const;
		/** The panel is an item of the frame already. */
		void DrawWeapon(const FPanelImages& Images, uint8 Layer, int32 PanelItem, FFrame& Frame) const;

		int32 Seconds = 0;
		int32 Tenths = 0;
		/** The most the enemy whose strength is shown had left. */
		int32 BossStrongest = 0;
		int32 LastAmmo = -1;
		int32 HealthLength = 0;
		uint8 HealthColour = 0;
		std::array<FWeaponRow, FPanelPictures::WeaponHeight> WeaponRows{};
		/** A picture has come one row further in this step. */
		bool bTurnsIn = false;
		bool bNoise = false;
		std::array<uint16, 2> Noise{};
	};
}
