#include "FirstJazzPictures.h"

#include "Jazz2/Play/Players.h"
#include "PaintedPictures.h"

#include <algorithm>
#include <array>

namespace Carrotus::Guests
{
	namespace
	{
		/** What he looks like at home, to the right: the numbers of the level's list of his animations. */
		enum class EMove : uint8
		{
			Walks = 0x01,
			Leaps = 0x03,
			Somersaults = 0x05,
			Shoots = 0x07,
			Crouches = 0x09,
			Falls = 0x0b,
			IsHurt = 0x0d,
			OnBoard = 0x11,
			Stands = 0x13,
			Waits = 0x14,
			Balances = 0x17,
			LooksUp = 0x18,
			Swims = 0x1b,
			Runs = 0x1d,
			Dies = 0x1e,
			Skids = 0x23,
			IsThrownUp = 0x24,
			/** He cannot fly with his ears: leaping and falling in turn come nearest to it. */
			Flaps = 0xff,
		};

		enum class EPace : uint8
		{
			/** As many pictures as the second game's Jazz has. */
			AsThere,
			/** His own pictures, as fast as the second game wants them. */
			Own,
			/** His own pictures as fast as at home. */
			AsAtHome,
		};

		struct FTaken
		{
			EMove Move = EMove::Stands;
			EPace Pace = EPace::Own;
		};

		FTaken TakenFor(int32 Pose)
		{
			namespace Of = Jazz2::Pose;
			using enum EMove;
			using enum EPace;
			switch (Pose)
			{
			case Of::FliesBoard:
				return {OnBoard, Own};
			case Of::FliesBoard + 1:
				return {OnBoard, AsThere};
			case Of::LandsFromStomp:
			case Of::Crouches:
			case Of::SpecialBegins:
				return {Crouches, AsThere};
			case Of::CrouchedAfterShot:
			case Of::CrouchedShoots:
				return {Crouches, Own};
			case Of::Dies:
				return {Dies, AsThere};
			case Of::ClimbsAlong:
			case Of::Swings:
			case Of::FallsFromWarp:
				return {Falls, AsThere};
			case Of::Falls:
			case Of::FallsAhead:
			case Of::AirAfterShot:
			case Of::AirShoots:
			case Of::HangsAfterShotUp:
			case Of::HangsShootsUp:
			case Of::HangsOne:
			case Of::HangsTwo:
			case Of::HangsAfterShot:
			case Of::HangsShoots:
				return {Falls, Own};
			case Of::Bows:
				return {Waits, AsThere};
			case Of::Shoots:
			case Of::AfterShot:
				return {Shoots, AsAtHome};
			case Of::ShootsUp:
			case Of::AfterShotUp:
			case Of::Carries:
				return {LooksUp, Own};
			case Of::LooksUp:
			case Of::ThrowsUp:
				return {LooksUp, AsThere};
			case Of::Copters:
			case Of::CoptersAfterShot:
			case Of::CoptersShoots:
				return {Flaps, Own};
			case Of::Stomps:
			case Of::Tumbles:
			case Of::Whirls:
			case Of::RoundHPole:
			case Of::RoundVPole:
				return {Somersaults, Own};
			case Of::LeavesFrog:
			case Of::WarpsAway:
			case Of::WarpsInInAir:
			case Of::WarpsAwayInAir:
			case Of::WarpsIn:
				return {Somersaults, AsThere};
			case Of::IsHurt:
				return {IsHurt, AsThere};
			case Of::Rises:
				return {Leaps, Own};
			case Of::JumpsAhead:
				return {Leaps, AsThere};
			case Of::Balances:
				return {Balances, AsAtHome};
			case Of::WalksDizzy:
			case Of::Pushes:
				return {Walks, Own};
			case Of::Walks:
				return {Walks, AsAtHome};
			case Of::BeginsDash:
				return {Walks, AsThere};
			case Of::WindsDash:
				return {Runs, Own};
			case Of::Dashes:
				return {Runs, AsThere};
			case Of::Runs:
			case Of::RunsFast:
				return {Runs, AsAtHome};
			case Of::Skids:
				return {Skids, Own};
			case Of::BeginsSkid:
			case Of::EndsSkid:
				return {Skids, AsThere};
			case Of::SpecialFlies:
			case Of::SpecialFlies + 1:
				return {IsThrownUp, Own};
			case Of::Swims:
			case Of::SwimsDown:
			case Of::SwimsUp:
				return {Swims, AsAtHome};
			case Of::TurnsDown:
			case Of::TurnsUp:
				return {Swims, AsThere};
			case Of::Lands:
				return {Stands, AsThere};
			case Jazz2::FFirstJazz::Face:
				return {Waits, Own};
			default:
				return Pose >= Of::FirstIdle && Pose < Of::AirAfterShot ? FTaken{Waits, AsAtHome} : FTaken{Stands, Own};
			}
		}

		/** Paints his poses one after the other. */
		class FPosePainter
		{
		public:
			FPosePainter(const Jazz1::FPlayWorld& InLevel, std::size_t InFirstColour, Jazz2::FAnimationSet& InSet) : Level(InLevel), FirstColour(InFirstColour), Set(InSet) {}

			int32 CountOf(EMove Move) const { return Move == EMove::Flaps ? 2 : Move == EMove::OnBoard ? Board().FrameCount : AnimationOf(Move).FrameCount; }

			/** One of a move's pictures, standing as the second game's Jazz does, with the end of his weapon where it is at home. */
			Jazz2::FSprite Paint(EMove Move, int32 Number)
			{
				/** Below his corner, at home. */
				constexpr int32 BoardAt = 0x1d;
				if (Move == EMove::Flaps)
				{
					return Paint(Number == 0 ? EMove::Falls : EMove::Leaps, 0);
				}
				const Jazz1::FAnimation& Looks = AnimationOf(Move);
				FPainted Painted = PictureOf(Looks, Number % Looks.FrameCount);
				if (Move == EMove::OnBoard)
				{
					// At home the board is a picture of its own.
					Painted = OnTop(PictureOf(Board(), Number, BoardAt), Painted);
				}
				Painted = Trimmed(Painted);
				Jazz2::FSprite Sprite = Pack(Painted, FirstColour, Set);
				Sprite.Hot = {static_cast<int16>(Painted.Box.X), static_cast<int16>(Painted.Box.Y)};
				const Jazz1::FPoint Weapon = WeaponOf(Move);
				Sprite.Gun = {static_cast<int16>(Sprite.Hot.X + AsideOfCorner - Weapon.X), static_cast<int16>(Sprite.Hot.Y + BelowCorner - Weapon.Y)};
				return Sprite;
			}

		private:
			/** From the middle and the place of a player of the second game to the corner of one of the first. */
			static constexpr int32 AsideOfCorner = 16;
			static constexpr int32 BelowCorner = 12;

			const Jazz1::FAnimation& Board() const { return Level.Level.Animations[Level.Level.BoardRight]; }

			FPainted PictureOf(const Jazz1::FAnimation& Looks, int32 Number, int32 Down = 0) const
			{
				const auto Frame = static_cast<std::size_t>(Number);
				const Jazz1::FSprite& Shown = Level.Sprites.Sprites[Looks.Sprites[Frame]];
				const FBox Box = Shown.ShownBox();
				return {{Looks.Columns[Frame] * Jazz1::PixelsPerColumn - AsideOfCorner + Box.X, Looks.Rows[Frame] - BelowCorner + Down + Box.Y, Box.Width, Box.Height},
					Shown.ShownPixels()};
			}

			const Jazz1::FAnimation& AnimationOf(EMove Move) const
			{
				return Level.Level.Animations[Level.Level.PlayerAnimations[0][static_cast<std::size_t>(Move)]];
			}

			/** Where it ends, from his corner. Only the pictures he fires with say so. */
			Jazz1::FPoint WeaponOf(EMove Move) const
			{
				if (Move == EMove::LooksUp)
				{
					return {static_cast<int16>(20), int16{-4}};
				}
				const Jazz1::FAnimation& Looks = AnimationOf(Move == EMove::Crouches ? EMove::Crouches : EMove::Shoots);
				return {static_cast<int16>(Looks.MuzzleColumn * Jazz1::PixelsPerColumn), static_cast<int16>(Looks.MuzzleRow)};
			}

			const Jazz1::FPlayWorld& Level;
			std::size_t FirstColour;
			Jazz2::FAnimationSet& Set;
		};
	}

	FColour InAllShades(const FColour& Colour)
	{
		const auto Wider = [](uint8 Part) { return static_cast<uint8>(Part << 2 | Part >> 4); };
		return {Wider(Colour[0]), Wider(Colour[1]), Wider(Colour[2])};
	}

	void PaintPoses(const Jazz1::FPlayWorld& Level, const Jazz2::FAnimationSet& SecondJazz, std::size_t FirstColour, Jazz2::FFirstJazz& Jazz)
	{
		constexpr int32 PicturesASecond = 10;
		constexpr Jazz2::FSpot BesideLives{4, -36};
		FPosePainter Painter(Level, FirstColour, Jazz.Set);
		for (int32 Pose = 0; Pose <= Jazz2::FFirstJazz::Face; ++Pose)
		{
			const auto Slot = static_cast<std::size_t>(Pose);
			const FTaken Taken = TakenFor(Pose);
			const int32 Own = Painter.CountOf(Taken.Move);
			const int32 Count = Taken.Pace == EPace::AsThere && Slot < SecondJazz.Animations.size() ? SecondJazz.Animations[Slot].Count : Own;
			Jazz.bOwnPace[Slot] = Taken.Pace == EPace::AsAtHome;
			Jazz.Set.Animations.push_back({static_cast<uint16>(Jazz.Set.Sprites.size()), static_cast<uint16>(Count), PicturesASecond});
			for (int32 Number = 0; Number < Count; ++Number)
			{
				Jazz2::FSprite Sprite = Painter.Paint(Taken.Move, Number * Own / Count);
				Sprite.Hot = Pose == Jazz2::FFirstJazz::Face ? BesideLives : Sprite.Hot;
				Jazz.Set.Sprites.push_back(Sprite);
			}
		}
	}

	void PaintPortraits(const Jazz1::FMenuPictures& Pictures, Jazz2::FFirstJazz& Jazz)
	{
		constexpr int32 Count = 3;
		constexpr int32 PageWidth = Jazz1::FMenuPictures::PageWidth;
		constexpr int32 Width = PageWidth / 2;
		constexpr int32 Height = Jazz1::FMenuPictures::PageHeight / 2;
		Jazz.Set.Animations.push_back({static_cast<uint16>(Jazz.Set.Sprites.size()), Count, 1});
		for (int32 Number = 0; Number < Count; ++Number)
		{
			FPainted Painted;
			Painted.Box = {0, 0, Width, Height};
			for (int32 Y = 0; Y < Height; ++Y)
			{
				const auto Row = Pictures.Difficulties.Page.begin() + (Number / 2 * Height + Y) * PageWidth + Number % 2 * Width;
				std::transform(Row, Row + Width, std::back_inserter(Painted.Pixels), [](uint8 Pixel) { return Pixel == 0 ? int16{Clear} : int16{Pixel}; });
			}
			// The second game's menus have twice the pixels. Its own stand with their feet where they are put, so he does too.
			Painted = Doubled(Trimmed(Painted));
			Jazz2::FSprite& Sprite = Jazz.Set.Sprites.emplace_back(Pack(Painted, 0, Jazz.Set));
			Sprite.Hot = {static_cast<int16>(-Painted.Box.Width / 2), static_cast<int16>(-Painted.Box.Height)};
		}
		std::ranges::transform(Pictures.Difficulties.Colours, Jazz.PortraitColours.begin(), InAllShades);
	}
}
