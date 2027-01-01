#pragma once

#include "Foundation/Types.h"

#include <algorithm>

namespace Carrotus
{
	struct FBox
	{
		int32 X = 0;
		int32 Y = 0;
		int32 Width = 0;
		int32 Height = 0;

		bool IsEmpty() const { return Width <= 0 || Height <= 0; }

		friend bool operator==(const FBox&, const FBox&) = default;
	};

	/** What two boxes share; empty where they do not touch. */
	constexpr FBox Common(const FBox& A, const FBox& B)
	{
		const int32 X = std::max(A.X, B.X);
		const int32 Y = std::max(A.Y, B.Y);
		return {X, Y, std::min(A.X + A.Width, B.X + B.Width) - X, std::min(A.Y + A.Height, B.Y + B.Height) - Y};
	}
}
