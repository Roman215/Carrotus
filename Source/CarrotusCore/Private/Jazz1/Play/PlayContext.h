#pragma once

#include "Jazz1/Play/Pace.h"
#include "Jazz1/Play/Play.h"

#include <optional>
#include <span>

namespace Carrotus::Jazz1
{
	/** Who shows something, numbered so that each of its pictures can be told from all others in the next step too. */
	namespace ShownBy
	{
		inline constexpr int32 Nothing = 0;
		inline constexpr int32 FirstObject = 1;
		inline constexpr int32 FirstShot = FirstObject + ObjectCount;
		inline constexpr int32 FirstEffect = FirstShot + ShotCount;
		inline constexpr int32 FirstPiece = FirstEffect + EffectCount;
		/** The drops of a whirl. */
		inline constexpr int32 Drops = FirstPiece + PieceCount;
		inline constexpr int32 Player = Drops + 1;
		inline constexpr int32 Shield = Player + 1;
		inline constexpr int32 Bird = Shield + 1;
		/** Sparks are single pictures, so that each of these stands for a whole group. */
		inline constexpr int32 FirstSparks = Bird + 1;
		inline constexpr int32 PartCount = 32;
		/** From here on it is the same again for each further player. */
		inline constexpr int32 OfOnePlayer = FirstSparks + SparkCount / PartCount - Player;

		/** What it is of a player, whoever that is. */
		constexpr int32 OfAnyPlayer(int32 Who) { return Who < Player ? Who : Player + (Who - Player) % OfOnePlayer; }
	}

	/** Shots, what they burst into, and the sparks around a player. */
	inline bool IsShot(const FPicture& Picture)
	{
		const int32 Who = ShownBy::OfAnyPlayer(Picture.Key / ShownBy::PartCount);
		return (Who >= ShownBy::FirstShot && Who < ShownBy::FirstPiece) || Who == ShownBy::Shield || Who >= ShownBy::FirstSparks;
	}

	/** Whether a player looks like the guest in their place: whoever has been given another shape has one of the first game's. */
	inline bool LooksLikeGuest(const FPlayWorld& World, const FPlayer& Player, const IGuest* Guest)
	{
		return Guest != nullptr && Guest->IsSeen() && Player.Animations == World.Level.PlayerAnimations[0];
	}

	/** A tile with this event is a floor that one can jump up through. */
	inline constexpr uint8 InWallEvent = 0x7a;
	/** One with this hurts whoever stands in it. */
	inline constexpr uint8 SpikesEvent = 0x7e;

	/** What is solid where the things of this game live in a level that is not its own. */
	class IGround
	{
	public:
		virtual ~IGround() = default;
		/** Whether the cell of four pixels there lets things through. Places may lie outside of the level. */
		virtual bool IsFree(int32 Y, int32 Column) const = 0;
		/** How far below this row the ground begins, or above it for one that is within; nothing where it does not within a block. */
		virtual std::optional<int32> GroundFrom(int32 Y, int32 Column) const = 0;
	};

	/** A step at work: the level it is played in, the state it changes, what it shows. */
	struct FPlayContext
	{
		const FPlayWorld& World;
		FPlayState& S;
		FPlayOutput& Out;
		/** The key the next picture gets, and the last one of who shows it. */
		int32 NextKey = 0;
		int32 LastKey = 0;
		/** Who plays in Jazz's stead for the one whose turn it is, and for each of them. */
		IGuest* Guest = nullptr;
		std::span<IGuest* const> Guests;
		/** What the level has of the second game's things; nothing in most. */
		IAnnex* Annex = nullptr;
		/** Who else is struck by the shots of this game: the annex, or a level that is not its own. */
		ITakesShots* Others = nullptr;
		/** Nothing where the level's blocks are what is solid. With it the views are anywhere: the level is not as large as one of this game. */
		const IGround* Ground = nullptr;

		void GiveTurn(int32 Index);

		/** Whether play goes on without the player: they are out, or the others play on behind the fade that ends their life. */
		bool IsAway() const { return S.Player.bOut || (S.PlayerCount > 1 && S.Player.RespawnWait > 0); }

		/** Does something in each player's turn, for those as well who are away: they still have a view. */
		template <typename TDo>
		void ForEachView(TDo Do)
		{
			const int32 Before = S.Turn;
			for (int32 Index = 0; Index < S.PlayerCount; ++Index)
			{
				GiveTurn(Index);
				Do();
			}
			GiveTurn(Before);
		}

		template <typename TDo>
		void ForEachPlayer(TDo Do)
		{
			ForEachView(
				[&]
				{
					if (!IsAway())
					{
						Do();
					}
				});
		}

		/** Whether somebody but the one whose turn it is stands in the level. */
		bool IsAnotherStanding() const;
		/** Gives the turn to who stands on a thing, or else to the nearest player who stands at all. */
		void GiveTurnNear(int32 Column, int32 Y, int32 Platform = NoPlatform);
		static constexpr int32 NoPlatform = -1;

		bool ShowsGuest() const { return LooksLikeGuest(World, S.Player, Guest); }

		/** Whether a guest says it in the player's stead, and Jazz is not to be heard. */
		bool GuestSays(EGuestWord Word) const { return ShowsGuest() && Guest->Say(Word); }

		/** Whether what the player holds is a weapon of a guest's own game, which fires by itself. */
		bool FiresForGuest() const { return Guest != nullptr && Guest->Fires(S.Player.Weapon); }

		/** Whether a weapon never runs out, as the blaster does not. */
		bool IsEndless(uint8 Weapon) const;
		/** A lent weapon has none left once nobody is there to fire it. */
		bool HasShots(uint8 Weapon) const { return (S.Player.Ammo[Weapon] != 0 && (Weapon < FirstLentWeapon || (Guest != nullptr && Guest->Fires(Weapon)))) || IsEndless(Weapon); }

		/** Whether it is a guest who moves the player, where the first game does not have to help. */
		bool GuestMoves() const { return ShowsGuest() && !Guest->IsLed(); }

		void ShowsNow(int32 Who, int32 Part = 0)
		{
			NextKey = Who == ShownBy::Nothing ? 0 : Who * ShownBy::PartCount + Part;
			LastKey = NextKey == 0 ? 0 : (Who + 1) * ShownBy::PartCount - 1;
		}
		/** The same for what belongs to the player whose turn it is. */
		void ShowsNowOfPlayer(int32 Who, int32 Part = 0) { ShowsNow(Who + S.Turn * ShownBy::OfOnePlayer, Part); }

		const FAnimation& Animation(int32 Number) const;
		/** Whether it is one of what the level was brought. In a number of the level's own what is beyond them all is a mark. */
		bool IsBrought(int32 Number) const { return Number > WholeBlockAnimation && Animation(Number).FrameCount != 0; }
		const FEvent& Event(int32 Number) const { return S.Events[static_cast<std::size_t>(Number & 0x7f)]; }
		const FShotKind& ShotKind(int32 Number) const { return World.Level.ShotKinds[static_cast<std::size_t>(Number & 0x1f)]; }
		int16 SpriteWidth(int32 Sprite) const { return static_cast<int16>(World.Sprites.Width(Sprite)); }
		int16 SpriteHeight(int32 Sprite) const { return static_cast<int16>(World.Sprites.Height(Sprite)); }

		/** The game's own dice: 0 to Limit - 1. */
		uint16 Random(uint16 Limit);

		void PlaySound(uint8 Sound);
		void PlaySoundAt(int32 Place, uint8 Sound);

		void ShowAnimation(uint8 Mode, int32 Shift, int32 Frame, int32 Y, int32 Column, int32 Animation);
		void ShowSprite(uint8 Mode, int32 Shift, int32 Sprite, int32 Y, int32 Column);
		void ShowBlock(int32 Block, int32 Y, int32 Column);
		void ShowGuest() { ShowAll(EPicture::Guest); }
		void ShowAnnex() { ShowAll(EPicture::Annex); }
		/** Stands for as many pictures as others make of it. */
		void ShowAll(EPicture Of);

		/** Whether the cell of four pixels there lets things through. Everything in a level is stopped by this alone. */
		bool IsFree(int32 Y, int32 Column) const;
		/** The same for the player alone, who may be dropping through a floor. */
		bool IsFreeToPlayer(int32 Y, int32 Column) const;
		bool IsFloorAt(int32 Y, int32 Column) const;
		uint8 EventAt(uint32 TileX, uint32 TileY) const;

		void FadeTo(EFadeTo To, uint16 Length, std::array<uint8, 3> Colour = {});
		/** Every view goes black: the level is being left. */
		void FadeAllToBlack(uint16 Length);
		/** A flash in one colour from which play comes back after Wait steps. */
		void Flash(std::array<uint8, 3> Colour, uint16 Length, int16 Wait);

		/** The leftmost column in sight, and how many are in sight beyond the 80 of the original's picture. */
		int32 ViewColumn() const { return ViewColumnOf(S.Camera); }
		int32 ExtraColumns() const { return (World.AwakeWidth - PictureWidth) / PixelsPerColumn; }
		/** The same up and down, in pixels. */
		int32 ViewTop() const { return ViewTopOf(S.Camera); }
		int32 ExtraRows() const { return World.AwakeHeight - PlayHeight; }
		/** The first row below what is in sight. */
		int32 ViewBottom() const { return ViewTop() + World.AwakeHeight + World.AwakeBelow; }
		int32 ViewColumnOf(const FCamera& Camera) const;
		int32 ViewTopOf(const FCamera& Camera) const;
		/** Whether something holds for one of the views, told by its leftmost column, its first row and the row below its last. */
		template <typename THolds>
		bool IsInAnyView(THolds Holds) const
		{
			for (int32 Index = 0; Index < S.PlayerCount; ++Index)
			{
				const FCamera& Camera = S.Of(Index).Camera;
				const int32 Top = ViewTopOf(Camera);
				if (Holds(ViewColumnOf(Camera), Top, Top + World.AwakeHeight + World.AwakeBelow))
				{
					return true;
				}
			}
			return false;
		}
		/** More things are awake than the original had room for. */
		bool SeesMore() const { return S.PlayerCount > 1 || World.AwakeWidth > PictureWidth || World.AwakeHeight > PlayHeight; }
		/** Finds the tile the view starts at, from which things wake. */
		void FindViewTile();

		/** The places there are for a kind of thing: the original's, or all of them where the view is larger than its own. */
		template <typename T, std::size_t Count>
		std::span<T> Room(std::array<T, Count>& Places, int32 InOriginal) const
		{
			return std::span(Places).first(SeesMore() ? Count : static_cast<std::size_t>(InOriginal));
		}

		bool IsInWater() const { return S.WaterY < S.Player.Y; }
		FPace Pace() const { return {S.Step, S.bOddStep, S.bFourthStep, IsInWater(), World.Level.Physics == 1, S.Camera.TopSpeed}; }
	};

	/** Where a tile lies in the grid. Rows beyond the last run on into the next column, as they always have. */
	inline std::size_t GridIndex(uint32 TileX, uint32 TileY)
	{
		return (TileX * LevelRows + TileY) & (LevelColumns * LevelRows - 1);
	}

	/** Amplitude times the sine of an angle of 1024 to the circle, rounded down as the original rounds it. */
	int16 Sine(int32 Angle, int32 Amplitude);
	/** The same a quarter further, less one step: the original's table lookup is off by one there. */
	inline int16 Cosine(int32 Angle, int32 Amplitude)
	{
		return Sine(Angle + 0xff, Amplitude);
	}

	inline int16 Magnitude(int16 Value)
	{
		return static_cast<int16>(Value < 0 ? -Value : Value);
	}

	/** The sounds at the player's side go to the ear they turn away from. */
	inline int32 PlaceOfSide(bool bFacesRight)
	{
		return bFacesRight ? 0x14 : 0x3c;
	}
}
