#pragma once

#include "Jazz2/Picture/DrawContext.h"
#include "Jazz2/Picture/PlainPicture.h"
#include "Jazz2/Play/RandomNumbers.h"

#include <array>
#include <memory>
#include <vector>

namespace Carrotus::Jazz2
{
	/**
	 * A picture that becomes another: it breaks into triangles, each of which flies turning to the place of a different one
	 * and has the new picture on it before it comes to rest.
	 */
	class FBreakingPicture
	{
	public:
		/** Lets From become To. Any number says who flies where. */
		void Begin(const FPlainPicture& From, const FPlainPicture& To, FRandomNumbers& Luck, uint32 Dice);
		/** Whether the pieces still fly; the picture itself is to be shown when they do not. */
		bool IsMoving() const { return PicturesLeft > 0; }
		FFrameItem* Step(const FDrawContext& C);

	private:
		static constexpr int32 Columns = 17;
		static constexpr int32 Rows = 12;
		static constexpr std::size_t PieceCount = Columns * Rows;
		static constexpr int32 Side = 256;
		using FTexture = std::array<uint8, Side * Side>;

		struct FCorner
		{
			/** From the piece's middle. */
			int32 X = 0;
			int32 Y = 0;
			/** On the texture. */
			int32 U = 0;
			int32 V = 0;
			/** At the place it flies to. */
			int32 NextU = 0;
			int32 NextV = 0;
		};
		struct FPiece
		{
			int32 X = 0;
			int32 Y = 0;
			int32 SpeedX = 0;
			int32 SpeedY = 0;
			int32 Lasts = 0;
			int32 Flown = 0;
			int32 Angle = 0;
			int32 AngleSpeed = 0;
			bool bHasNext = false;
			std::array<FCorner, 3> Corners;
		};

		static std::array<FPiece, PieceCount> Cut();
		static std::array<std::size_t, PieceCount> FindGoals(uint32 Dice);
		static void Paint(const FPlainPicture& Picture, FTexture& Texture);
		static void Move(FPiece& Piece);
		void Fill(const FPiece& Piece, int32 Width, int32 Height, std::vector<uint8>& Pixels) const;

		std::vector<FPiece> Pieces;
		FTexture Before{};
		FTexture Next{};
		int32 PicturesLeft = 0;
	};
}
