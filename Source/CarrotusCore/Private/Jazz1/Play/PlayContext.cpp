#include "Jazz1/Play/PlayContext.h"

#include "Guests/WeaponPairs.h"
#include "Jazz1/Dice.h"
#include "Jazz1/Play/Touch.h"
#include "Jazz1/Sines.h"

#include <algorithm>
#include <cstdlib>
#include <limits>

namespace Carrotus::Jazz1
{
	int16 Sine(int32 Angle, int32 Amplitude)
	{
		return static_cast<int16>(static_cast<int16>(Amplitude * 2) * FullSine(Angle) >> 16);
	}

	const FAnimation& FPlayContext::Animation(int32 Number) const
	{
		static const FAnimation None;
		return Number >= 0 && Number < MostAnimations ? World.Level.Animations[static_cast<std::size_t>(Number)] : None;
	}

	bool FPlayContext::IsEndless(uint8 Weapon) const
	{
		const int32 Arm = Guests::SecondWeaponOf(Weapon) - 1;
		return Arm >= 0 && World.Endless.Has(static_cast<EArm>(Arm)) && (Weapon < FirstLentWeapon || (Guest != nullptr && Guest->Fires(Weapon)));
	}

	uint16 FPlayContext::Random(uint16 Limit)
	{
		FDice Dice(S.RandomSeed);
		const uint16 Rolled = Dice.Roll(Limit);
		S.RandomSeed = Dice.Now();
		return Rolled;
	}

	void FPlayState::GiveTurn(int32 Index)
	{
		if (Index != Turn)
		{
			FOwnState& Own = *this;
			Others[static_cast<std::size_t>(Turn)] = Own;
			Own = Others[static_cast<std::size_t>(Index)];
			Turn = Index;
		}
	}

	void FPlayOutput::GiveTurn(int32 Index)
	{
		if (Index != Turn)
		{
			FOwnOutput& Own = *this;
			Others[static_cast<std::size_t>(Turn)] = Own;
			Own = Others[static_cast<std::size_t>(Index)];
			Turn = Index;
		}
	}

	void FPlayContext::GiveTurn(int32 Index)
	{
		S.GiveTurn(Index);
		Out.GiveTurn(Index);
		const auto Place = static_cast<std::size_t>(Index);
		Guest = Place < Guests.size() ? Guests[Place] : nullptr;
	}

	bool FPlayContext::IsAnotherStanding() const
	{
		for (int32 Index = 0; Index < S.PlayerCount; ++Index)
		{
			if (Index != S.Turn && S.Of(Index).IsStanding())
			{
				return true;
			}
		}
		return false;
	}

	void FPlayContext::GiveTurnNear(int32 Column, int32 Y, int32 Platform)
	{
		if (S.PlayerCount == 1)
		{
			return;
		}
		int32 Nearest = S.Turn;
		int32 Least = std::numeric_limits<int32>::max();
		for (int32 Index = 0; Index < S.PlayerCount; ++Index)
		{
			const FOwnState& Own = S.Of(Index);
			if (!Own.IsStanding())
			{
				continue;
			}
			const bool bStandsOnIt = Platform != NoPlatform && Own.Player.bOnPlatform && Own.Player.PlatformObject == Platform;
			const int32 Away = bStandsOnIt ? -1 : std::abs(Own.Player.Column - Column) * PixelsPerColumn + std::abs(Own.Player.Y - Y);
			if (Away < Least)
			{
				Least = Away;
				Nearest = Index;
			}
		}
		GiveTurn(Nearest);
	}

	void FPlayContext::PlaySound(uint8 Sound)
	{
		PlaySoundAt(FSoundStart::NoPlace, Sound);
	}

	void FPlayContext::PlaySoundAt(int32 Place, uint8 Sound)
	{
		if (Sound != 0 && Sound <= FSoundStart::LastSound && Out.SoundCount < FPlayOutput::MaxSounds)
		{
			Out.Sounds[static_cast<std::size_t>(Out.SoundCount++)] = {Sound, static_cast<int16>(Place), static_cast<uint8>(S.Turn)};
		}
	}

	void FPlayContext::ShowSprite(uint8 Mode, int32 Shift, int32 Sprite, int32 Y, int32 Column)
	{
		if (Out.PictureCount < FPlayOutput::MaxPictures)
		{
			FPicture& Picture = Out.Pictures[static_cast<std::size_t>(Out.PictureCount++)];
			Picture = {static_cast<int16>(Column), static_cast<int16>(Y), static_cast<int16>(Sprite), static_cast<uint8>(Shift & 3), Mode};
			Picture.Key = static_cast<uint16>(NextKey);
			Picture.Who = static_cast<uint8>(S.Turn);
			NextKey = NextKey < LastKey ? NextKey + 1 : 0;
		}
	}

	void FPlayContext::ShowBlock(int32 Block, int32 Y, int32 Column)
	{
		ShowSprite(0, 0, Block, Y, Column);
		FPicture& Picture = Out.Pictures[static_cast<std::size_t>(Out.PictureCount - 1)];
		Picture.Kind = EPicture::Block;
		Picture.Key = 0;
	}

	void FPlayContext::ShowAll(EPicture Of)
	{
		const auto Index = static_cast<std::size_t>(Out.PictureCount);
		ShowSprite(0, 0, 0, S.Player.Y, S.Player.Column);
		if (Index < static_cast<std::size_t>(Out.PictureCount))
		{
			Out.Pictures[Index].Kind = Of;
		}
	}

	void FPlayContext::ShowAnimation(uint8 Mode, int32 Shift, int32 Frame, int32 Y, int32 Column, int32 Number)
	{
		constexpr int32 LongestChain = 10;
		const int32 PlaceColumn = Column;
		const int32 PlaceY = Y;

		for (int32 Link = 0; Link < LongestChain; ++Link)
		{
			const FAnimation& Shown = Animation(Number);
			if (Shown.FrameCount == 0 || Number == WholeBlockAnimation)
			{
				return;
			}
			const std::size_t Picture = FrameOf(Shown, Frame);
			if (Shown.Sprites[Picture] != NoSprite)
			{
				ShowSprite(Mode, Shift, Shown.Sprites[Picture], Y + Shown.Rows[Picture], Column + Shown.Columns[Picture]);
				FPicture& Entry = Out.Pictures[static_cast<std::size_t>(Out.PictureCount - 1)];
				Entry.FromColumn = static_cast<int16>(Column + Shown.Columns[Picture] - PlaceColumn);
				Entry.FromRow = static_cast<int16>(Y + Shown.Rows[Picture] - PlaceY);
			}
			if (Shown.Next == 0)
			{
				return;
			}
			Column += Shown.NextColumn;
			Y += Shown.NextRow;
			Number = Shown.Next;
		}
	}

	bool FPlayContext::IsFree(int32 Y, int32 Column) const
	{
		if (Ground != nullptr)
		{
			return Ground->IsFree(Y, Column);
		}
		const uint32 InLevelY = static_cast<uint32>(Y) & (LevelRows * 32 - 1);
		const uint32 InLevelColumn = static_cast<uint32>(Column) & (LevelColumns * 8 - 1);
		const std::size_t Block = S.Grid[GridIndex(InLevelColumn >> 3, InLevelY >> 5)] & Tile::BlockMask;
		const std::size_t Row = InLevelY >> 2 & 7;
		const uint8 Solid =
			Block < FirstBreakingBlock ? World.Level.Masks[Block][Row] : S.BreakingMasks[Block - FirstBreakingBlock][Row];
		return (Solid >> (InLevelColumn & 7) & 1) == 0;
	}

	bool FPlayContext::IsFloorAt(int32 Y, int32 Column) const
	{
		return EventAt((static_cast<uint32>(Column) & (LevelColumns * 8 - 1)) >> 3, (static_cast<uint32>(Y) & (LevelRows * 32 - 1)) >> 5) == InWallEvent;
	}

	bool FPlayContext::IsFreeToPlayer(int32 Y, int32 Column) const
	{
		return IsFree(Y, Column) || (S.Player.DropTime != 0 && Y < S.Player.DropRow * 32 && IsFloorAt(Y, Column));
	}

	uint8 FPlayContext::EventAt(uint32 TileX, uint32 TileY) const
	{
		if (Ground != nullptr && (TileX >= LevelColumns || TileY >= LevelRows))
		{
			return 0;
		}
		return static_cast<uint8>((S.Grid[GridIndex(TileX, TileY)] & Tile::EventMask) >> 8);
	}

	void FPlayContext::FadeTo(EFadeTo To, uint16 Length, std::array<uint8, 3> Colour)
	{
		S.Fade = {true, To, Colour, 0, Length};
	}

	void FPlayContext::FadeAllToBlack(uint16 Length)
	{
		for (int32 Index = 0; Index < S.PlayerCount; ++Index)
		{
			S.Of(Index).Fade = {true, EFadeTo::Black, {}, 0, Length};
		}
	}

	int32 FPlayContext::ViewColumnOf(const FCamera& Camera) const
	{
		const int32 Left = Camera.X - (World.AwakeWidth - PictureWidth) / 2;
		if (Ground != nullptr)
		{
			return Left >> 2;
		}
		if (World.AwakeWidth <= PictureWidth)
		{
			return static_cast<uint16>(Camera.Column);
		}
		return std::clamp(Left, 0, LevelColumns * 32 - World.AwakeWidth) >> 2;
	}

	int32 FPlayContext::ViewTopOf(const FCamera& Camera) const
	{
		const int32 Top = Camera.Y - ExtraRows() / 2;
		return ExtraRows() == 0 || Ground != nullptr ? Top : std::clamp(Top, 0, LevelRows * 32 - World.AwakeHeight);
	}

	void FPlayContext::FindViewTile()
	{
		S.Camera.TileX = static_cast<int16>(ViewColumn() >> 3);
		S.Camera.TileY = static_cast<int16>((Ground != nullptr ? ViewTop() : static_cast<uint16>(ViewTop())) >> 5);
	}

	void FPlayContext::Flash(std::array<uint8, 3> Colour, uint16 Length, int16 Wait)
	{
		FadeTo(EFadeTo::Colour, Length, Colour);
		S.WarpWait = Wait;
	}
}
