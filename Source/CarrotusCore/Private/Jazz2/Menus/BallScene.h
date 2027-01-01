#pragma once

#include "BallPictures.h"
#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Formats/ProgramTables.h"
#include "Jazz2/Play/RandomNumbers.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The numbers of the logo's colours; those between them are free. */
	namespace BallColours
	{
		inline constexpr uint8 Sky = 0x10;
		inline constexpr int32 SkyCount = 0x40;
		inline constexpr uint8 Greys = 0xc0;
	}

	/** The logo of the game's makers: balls that rain onto a floor of squares, whirl up into the air and come together as letters. */
	class FBallScene
	{
	public:
		/** What time is counted in here. */
		static constexpr int32 MillisecondsPerStep = 15;
		/** From here on it all turns to white. */
		static constexpr int32 WhiteFrom = 1125;

		static TResult<FBallScene> Read(const FDataLibrary& Data, const FProgramTables& Tables);

		/** The picture at a time since its start, which is never sooner than the last one's. A wider one shows more to both sides. */
		const FScreenPicture& Show(int32 Time, int32 Width, int32 Height, FRandomNumbers& Luck);
		bool IsOver() const { return Now > Keys.back().Time; }

	private:
		using FPlace = FLogoKey::FPlace;

		static constexpr float FloorDepth = 70.0f;
		/** From the middle of the floor to its edges. */
		static constexpr float FloorReach = 512.0f;

		struct FBall
		{
			/** The first of its 32 colours, from dark to bright. */
			uint8 Colours = 0;
			uint8 Size = 0;
			/** To the right, away from the foot of the letters, and down. */
			FPlace At{};
			FPlace Speed{};
			/** Where it belongs among the letters. */
			float HomeX = 0.0f;
			float HomeY = 0.0f;
			/** Its own way in the whirl. */
			uint32 Turned = 0;
			float WhirlRadius = 0.0f;
			float WhirlHeight = 0.0f;
		};

		/** A ball on the screen, for a picture. */
		struct FSeenBall
		{
			int32 Left = 0;
			int32 Top = 0;
			int32 Side = 0;
			uint16 Depth = 0;
		};

		struct FSeenPoint
		{
			float X = 0.0f;
			float Y = 0.0f;
			/** 1 over how far it is away. */
			float Nearness = 0.0f;
		};

		FBallScene(FBallPictures InPictures, const std::array<FLogoKey, 5>& InKeys);

		void PlaceCamera();
		FSeenPoint See(const FPlace& Point) const;
		void Throw(FRandomNumbers& Luck);
		void See();
		void DrawShadows();
		void DrawShadow(const FBall& Ball);
		void Move(int32 Steps);
		void DrawFloor();
		void DrawBalls();
		void DrawBall(const FBall& Ball, const FSeenBall& Seen, int32 Light);
		void MixColours();

		FBallPictures Pictures;
		std::array<FLogoKey, 5> Keys;
		std::vector<FBall> Balls;
		std::size_t Thrown = 0;
		int32 Now = 0;

		/** The camera of this picture, and its way from one key to the next. */
		std::array<FPlace, 3> Axes{};
		FPlace Eye{};
		FPlace Light{};
		float WayToKey = 0.0f;
		bool bMayWhirl = false;
		float Zoom = 0.0f;

		bool bWhirls = false;
		float WhirlPace = 1.0f;
		int32 WhirlAngle = 0;

		static constexpr int32 FloorSide = 128;
		std::vector<uint8> Floor = std::vector<uint8>(FloorSide * FloorSide);
		std::vector<FSeenBall> Seen;
		std::vector<std::size_t> Order;
		std::vector<uint16> Depths;
		FColourSet Unmixed{};
		FScreenPicture Picture;
	};
}
