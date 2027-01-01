#include "Jazz1/Play/Camera.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 PlayerInViewX = 0x92;
		constexpr int32 PlayerInViewY = 0x4e;

		/** The original's video memory while it plays: lines of 84 bytes, of which the last may start only so late. */
		constexpr int32 LineBytes = 0x54;
		constexpr int32 FirstStart = 0x0ad4;
		constexpr int32 LastStart = 0x4590;
		constexpr int32 LinesWrap = 0x3a68;
		constexpr int32 BytesWrap = 0x3abb;

		void Shake(FPlayContext& C)
		{
			FCamera& Camera = C.S.Camera;
			if (Camera.ShakeTime > 0 && (C.S.Step & 3) == 0)
			{
				--Camera.ShakeTime;
				Camera.ShakeX = static_cast<int16>(C.Random(0x14) - 10);
				Camera.ShakeY = static_cast<int16>(C.Random(0x14) - 10);
			}
		}

		int16 Settled(int16 Shake)
		{
			return static_cast<int16>(Shake > 0 ? Shake - 1 : Shake < 0 ? Shake + 1 : 0);
		}

		void FollowSideways(FPlayContext& C)
		{
			FCamera& Camera = C.S.Camera;
			const int32 Off = C.S.Player.X - static_cast<uint16>(Camera.X + PlayerInViewX);
			// Left of the level the two are far apart, but only in more than 16 bits.
			const int32 Way = static_cast<int16>(Camera.ShakeX + (Off == 0 ? C.S.Player.SpeedX : Off));
			Camera.MoveX = static_cast<int16>(Off < 0 ? std::max<int32>(Way, -Camera.TopSpeed) : Off > 0 ? std::min<int32>(Way, Camera.TopSpeed) : Way);
		}

		/** How far from the top the view holds the player; some levels show more of what is above. */
		int32 HeightInView(const FPlayContext& C)
		{
			switch (C.World.Level.View)
			{
			case 0:
			case 1:
			case 2:
				return PlayerInViewY;
			case 3:
				return PlayerInViewY + 0x1e;
			default:
				return PlayerInViewY + 0x32;
			}
		}

		void FollowUpAndDown(FPlayContext& C)
		{
			// Guests fall faster than Jazz, and must not fall out of sight.
			constexpr int16 BehindGuest = 12;
			FCamera& Camera = C.S.Camera;
			const FPlayer& Player = C.S.Player;
			const int16 TopSpeed = C.GuestMoves() ? std::max(Camera.TopSpeedY, BehindGuest) : Camera.TopSpeedY;
			const int32 Upper = static_cast<int16>(Camera.Y + HeightInView(C) - Player.LookOffset);
			const int32 Lower = Upper + 2;
			if (Player.Y < Upper)
			{
				// Above the level the last way is kept.
				if (Player.Y >= 0)
				{
					Camera.MoveY = static_cast<int16>(Player.Y - Upper + Camera.ShakeY);
				}
				Camera.MoveY = std::max(Camera.MoveY, static_cast<int16>(-TopSpeed));
			}
			else if (Player.Y > Lower)
			{
				Camera.MoveY = std::min(static_cast<int16>(Player.Y - Lower + Camera.ShakeY), TopSpeed);
			}
			else
			{
				Camera.MoveY = static_cast<int16>(Player.SpeedY + Camera.ShakeY);
			}
		}

		void SmoothUpAndDown(FCamera& Camera)
		{
			int16& Last = Camera.MovesY[static_cast<std::size_t>(Camera.MovePlace)];
			Last = Camera.MoveY;
			Camera.MoveY = static_cast<int16>((Camera.MoveY / 2 + Camera.MovesY[0] + Camera.MovesY[1]) / 2);
			Last = Camera.MoveY;
			Camera.MovePlace = Camera.MovePlace == 0 ? 1 : 0;
		}

		int16 Approach(int32 Off)
		{
			return static_cast<int16>(std::abs(Off) > 1 ? std::clamp<int32>(static_cast<int16>(Off), -2, 2) : 0);
		}

		void GoToEndSign(FPlayContext& C)
		{
			FCamera& Camera = C.S.Camera;
			FLevelEnd& End = C.S.End;
			C.S.Player.LookOffset = 0;
			C.S.Player.LookTime = 0;
			Camera.MoveX = 0;
			Camera.MoveY = 0;
			// The sums begin when the one who finished the level is there; the others' views still go on to it.
			const bool bIsFinisher = C.S.Turn == End.Finisher;
			if (bIsFinisher && End.Phase != EEndPhase::Approach)
			{
				return;
			}
			const int32 OffX = End.CameraX - static_cast<uint16>(Camera.X);
			const int32 OffY = static_cast<int16>(End.CameraY - Camera.Y);
			Camera.MoveX = Approach(OffX);
			Camera.MoveY = Approach(OffY);
			if (bIsFinisher && std::abs(OffX) < 2 && std::abs(OffY) < 2)
			{
				End.Phase = EEndPhase::Counting;
			}
		}

		/** The picture's start in video memory goes along; true if it ran over an end. */
		bool ShiftPicture(FCamera& Camera, int32 Bytes, int32 Wrap)
		{
			const int32 Start = Camera.PictureStart + Bytes;
			const bool bWraps = Start < FirstStart || Start > LastStart;
			Camera.PictureStart = static_cast<uint16>(!bWraps ? Start : Camera.PictureStart + (Bytes < 0 ? Wrap : -Wrap));
			return bWraps;
		}

		bool ScrollUpAndDown(FCamera& Camera)
		{
			constexpr int16 LowestY = 0x759;
			bool bWrapped = false;
			while (Camera.MoveY < 0 && Camera.Y > 0)
			{
				--Camera.Y;
				++Camera.MoveY;
				bWrapped = ShiftPicture(Camera, -LineBytes, LinesWrap) || bWrapped;
			}
			while (Camera.MoveY > 0 && Camera.Y < LowestY)
			{
				++Camera.Y;
				--Camera.MoveY;
				bWrapped = ShiftPicture(Camera, LineBytes, LinesWrap) || bWrapped;
			}
			return bWrapped;
		}

		/** Going sideways a second wrap undoes the first. */
		bool ScrollSideways(FCamera& Camera, bool bWrapped)
		{
			constexpr uint16 LastColumn = 0x7ab;
			while (Camera.MoveX < 0 && Camera.X != 0)
			{
				if ((Camera.X & 3) == 0)
				{
					bWrapped = ShiftPicture(Camera, -1, BytesWrap) != bWrapped;
					--Camera.Column;
				}
				--Camera.X;
				++Camera.MoveX;
			}
			while (Camera.MoveX > 0 && static_cast<uint16>(Camera.Column) < LastColumn)
			{
				if ((Camera.X & 3) == 3)
				{
					bWrapped = ShiftPicture(Camera, 1, BytesWrap) != bWrapped;
					++Camera.Column;
				}
				++Camera.X;
				--Camera.MoveX;
			}
			return bWrapped;
		}
	}

	void AimCamera(FPlayContext& C)
	{
		FCamera& Camera = C.S.Camera;
		Shake(C);
		if (C.S.End.Phase != EEndPhase::None)
		{
			GoToEndSign(C);
			return;
		}
		FollowSideways(C);
		FollowUpAndDown(C);
		Camera.ShakeX = Settled(Camera.ShakeX);
		Camera.ShakeY = Settled(Camera.ShakeY);
		SmoothUpAndDown(Camera);
	}

	void ScrollCamera(FPlayContext& C)
	{
		FCamera& Camera = C.S.Camera;
		const int16 WantedX = Camera.MoveX;
		const int16 WantedY = Camera.MoveY;
		const bool bWrapped = ScrollSideways(Camera, ScrollUpAndDown(Camera));
		Camera.MovedX = static_cast<int16>(WantedX - Camera.MoveX);
		Camera.MovedY = static_cast<int16>(WantedY - Camera.MoveY);
		if (bWrapped && C.S.Turn == 0)
		{
			C.S.bOddStep = !C.S.bOddStep;
		}
	}

	void WatchAnother(FPlayContext& C)
	{
		constexpr int32 FurtherThanItGoes = 0x20;
		FPlayState& S = C.S;
		int32 Watched = S.End.Finisher;
		if (S.End.Phase == EEndPhase::None)
		{
			Watched = S.Turn;
			do
			{
				Watched = (Watched + 1) % S.PlayerCount;
			} while (Watched != S.Turn && S.Of(Watched).Player.bOut);
		}
		if (Watched == S.Turn)
		{
			return;
		}
		const FCamera& Seen = S.Of(Watched).Camera;
		const bool bJumps = std::abs(Seen.X - S.Camera.X) > FurtherThanItGoes || std::abs(Seen.Y - S.Camera.Y) > FurtherThanItGoes;
		C.Out.bViewPut = C.Out.bViewPut || C.Out.Of(Watched).bViewPut || bJumps;
		S.Camera = Seen;
	}
}
