#include "ThingCarrier.h"

#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/Waking.h"

#include <algorithm>
#include <functional>
#include <span>
#include <utility>

namespace Carrotus::Episodes
{
	namespace
	{
		using Jazz1::FAnimation;
		using Jazz1::FEvent;
		using Jazz1::FLevel;
		using Jazz1::FShotKind;
		using Jazz1::FSprite;
		using Jazz1::FSpriteSet;
		namespace Behaviour = Jazz1::ObjectBehaviour;
		namespace Kind = Jazz1::ObjectKind;

		constexpr uint8 AnimationMask = 0x7f;

		bool IsNone(const FEvent& Event) { return Event.Kind == Kind::Enemy && Event.Behaviour == 0 && Event.AnimationLeft == 0 && Event.AnimationRight == 0; }

		/** Its left death is only where it was last. */
		bool IsOnArm(const FEvent& Event)
		{
			return Event.Behaviour == Behaviour::Circles || Event.Behaviour == Behaviour::SwingsOnArc || Event.Behaviour == Behaviour::TurnsOnChain
				|| Event.Behaviour == Behaviour::SwingsOnChain;
		}

		bool IsOnChain(const FEvent& Event) { return Event.Behaviour == Behaviour::TurnsOnChain || Event.Behaviour == Behaviour::SwingsOnChain; }

		/** Which of its numbers is a way through the air; none for most. */
		uint8 FEvent::*PathOf(const FEvent& Event)
		{
			switch (Event.Behaviour)
			{
			case Behaviour::OnPath:
			case Behaviour::Segmented:
				return &FEvent::A;
			case Behaviour::OnPathUnderWater:
				return &FEvent::C;
			default:
				return nullptr;
			}
		}

		/** Which of its six numbers are animations. */
		std::span<uint8 FEvent::* const> AnimationsOf(const FEvent& Event)
		{
			static constexpr std::array<uint8 FEvent::*, 2> First{&FEvent::A, &FEvent::B};
			static constexpr std::array<uint8 FEvent::*, 2> Last{&FEvent::C, &FEvent::D};
			if (Event.Kind == Kind::Blast)
			{
				return std::span(First).first(1);
			}
			switch (Event.Behaviour)
			{
			case Behaviour::HangingSpring:
				return std::span(First).first(1);
			case Behaviour::PatrolsUnderWater:
			case Behaviour::OnPathUnderWater:
				return First;
			case Behaviour::Segmented:
				return Last;
			default:
				return {};
			}
		}

		bool AreSame(const FSprite& One, const FSprite& Other)
		{
			const auto IsAsLarge = [](const FBox& A, const FBox& B) { return A.X == B.X && A.Y == B.Y && A.Width == B.Width && A.Height == B.Height; };
			return One.Columns == Other.Columns && One.Rows == Other.Rows && One.bPlanes == Other.bPlanes && One.Pixels == Other.Pixels
				&& IsAsLarge(One.ShownBox(), Other.ShownBox()) && One.ShownPixels() == Other.ShownPixels();
		}

		bool AreSame(const FShotKind& One, const FShotKind& Other)
		{
			return One.Sprites == Other.Sprites && One.SpeedsX == Other.SpeedsX && One.SpeedsY == Other.SpeedsY && One.Flags == Other.Flags
				&& One.HitAnimation == Other.HitAnimation && One.HitSound == Other.HitSound && One.Spread == Other.Spread && One.Sound == Other.Sound;
		}

		std::size_t FramesOf(const FAnimation& Animation) { return std::min<std::size_t>(Animation.FrameCount, FAnimation::MaxFrames); }

		/** The first number from From on that is free; nothing where none is. */
		template <std::size_t Count>
		std::optional<uint8> FirstFree(const std::array<bool, Count>& Used, std::size_t From, std::size_t End = Count)
		{
			const auto Found = std::find(Used.begin() + static_cast<std::ptrdiff_t>(From), Used.begin() + static_cast<std::ptrdiff_t>(End), false);
			const auto Number = static_cast<std::size_t>(Found - Used.begin());
			return Number < End ? std::optional(static_cast<uint8>(Number)) : std::nullopt;
		}
	}

	namespace
	{
		/** Whether a thing is one by itself, without the place it comes from. */
		bool StandsAlone(const FEvent& Event)
		{
			const bool bIsOfBoss = Event.Kind == Kind::Boss || Event.Behaviour == Behaviour::FollowsLeader || Event.Behaviour == Behaviour::Hunts || Event.Behaviour == Behaviour::CirclesBoss;
			const bool bIsGuise = Event.Kind >= Kind::FirstGuise && Event.Kind <= Kind::LastGuise;
			// A mirror has its colours from the world around it.
			const bool bIsMirror = Event.Behaviour == Behaviour::Mirror || Event.Behaviour == Behaviour::OtherMirror;
			return !IsNone(Event) && !bIsOfBoss && !bIsGuise && !bIsMirror && Event.Behaviour != Behaviour::BreakingBlock && Event.Kind != Kind::Warp;
		}
	}

	bool CanGoToSecondGame(const FEvent& Event) { return StandsAlone(Event) && Event.Kind != Kind::WaterLevel && Event.Kind != Kind::BonusStage; }

	bool CanTravel(const FEvent& Event, const FLevel& Goal)
	{
		if (!StandsAlone(Event))
		{
			return false;
		}
		switch (Event.Kind)
		{
		case Kind::WaterLevel:
			return Goal.HasWater();
		case Kind::Board:
		case Kind::LoseBoard:
			return Goal.BoardLeft != 0;
		case Kind::FourthWeapon:
		case Kind::FourthAmmo:
			return Goal.FourthWeaponShotKind != 0;
		default:
			return true;
		}
	}

	FThingCarrier::FThingCarrier(FWorldlyLevel& InGoal, EGame InPlayedIn) : Goal(InGoal), PlayedIn(InPlayedIn)
	{
		const FLevel& Level = Goal.Level;
		std::ranges::for_each(LetGoByNumber, [this](std::size_t Number) { EventsUsed[Number] = true; });
		for (const uint16 Word : Level.Grid)
		{
			EventsUsed[static_cast<std::size_t>(Word & Jazz1::Tile::EventMask) >> 8] = true;
		}
		for (std::size_t Number = 0; Number < Level.Events.size(); ++Number)
		{
			if (!IsNone(Level.Events[Number]))
			{
				EventsUsed[Number] = true;
				NoteUse(Level.Events[Number]);
			}
		}
		for (std::size_t Number = 0; Number < Level.ShotKinds.size(); ++Number)
		{
			const FShotKind& Shots = Level.ShotKinds[Number];
			const bool bIsThere = std::ranges::any_of(Shots.Sprites, [](uint16 Sprite) { return Sprite != 0; });
			ShotKindsUsed[Number] = ShotKindsUsed[Number] || bIsThere || Shots.HitAnimation != 0 || Shots.HitSound != 0;
			for (std::size_t Barrel = 0; Barrel < FShotKind::Barrels; ++Barrel)
			{
				const bool bIsObject = Shots.Flags[Barrel] == FShotKind::LetsObjectGo;
				bIsObject ? EventsUsed[Shots.Sprites[Barrel] & 0x7fu] = true : SpritesUsed[Shots.Sprites[Barrel] & 0xffu] = true;
			}
		}
		ShotKindsUsed[Level.BirdShotKind % ShotKindsUsed.size()] = true;
		ShotKindsUsed[Level.FourthWeaponShotKind % ShotKindsUsed.size()] = true;
		for (const FAnimation& Animation : Level.Animations)
		{
			std::ranges::for_each(std::span(Animation.Sprites).first(FramesOf(Animation)), [this](uint16 Sprite) { SpritesUsed[Sprite & 0xffu] = true; });
		}
		SpritesUsed[Level.MoonSprite] = true;
	}

	void FThingCarrier::NoteUse(const FEvent& Event)
	{
		ShotKindsUsed[Event.ShotKind % ShotKindsUsed.size()] = true;
		BehavioursUsed[Event.Behaviour % BehavioursUsed.size()] = true;
		if (uint8 FEvent::*const Path = PathOf(Event); Path != nullptr)
		{
			PathsUsed[Event.*Path % PathsUsed.size()] = true;
		}
		if (IsOnChain(Event))
		{
			SpritesUsed[Event.A] = true;
			SpritesUsed[Event.B] = true;
		}
	}

	std::optional<uint8> FThingCarrier::Bring(const FWorldlyLevel& Home, int32 Number)
	{
		const FEvent& Event = Home.Level.Events[static_cast<std::size_t>(std::clamp(Number, 0, Jazz1::LastWakingEvent))];
		const bool bFits = PlayedIn == EGame::Jazz1 ? CanTravel(Event, Goal.Level) : CanGoToSecondGame(Event);
		if (Number <= 0 || Number > Jazz1::LastWakingEvent || !bFits)
		{
			return std::nullopt;
		}
		bHasRoom = true;
		const uint8 There = BringEvent(Home, Number);
		return bHasRoom ? std::optional(There) : std::nullopt;
	}

	void FThingCarrier::Finish()
	{
		if (!Art.Pictures.empty())
		{
			Goal.Level.Brought = std::make_shared<const Jazz1::FBroughtArt>(std::move(Art));
			Art = {};
		}
	}

	uint8 FThingCarrier::BringEvent(const FWorldlyLevel& Home, int32 Number)
	{
		if (const auto Known = Events.find({&Home, Number}); Known != Events.end())
		{
			return static_cast<uint8>(Known->second);
		}
		const std::optional<uint8> Free = FirstFree(EventsUsed, 1, Jazz1::LastWakingEvent + 1);
		if (!Free)
		{
			return Lack();
		}
		EventsUsed[*Free] = true;
		// What it shoots may be more of its own.
		Events[{&Home, Number}] = *Free;
		FEvent Event = Home.Level.Events[static_cast<std::size_t>(Number)];
		for (uint8 FEvent::*const Each : {&FEvent::RisingAnimation, &FEvent::DeathLeft, &FEvent::DeathRight})
		{
			if (Each != &FEvent::DeathLeft || !IsOnArm(Event))
			{
				Event.*Each = BringEffect(Home, Event.*Each);
			}
		}
		for (uint8 FEvent::*const Each : {&FEvent::AnimationLeft, &FEvent::AnimationRight, &FEvent::ShootingLeft, &FEvent::ShootingRight})
		{
			Event.*Each = BringAnimation(Home, Event.*Each);
		}
		for (uint8 FEvent::*const Each : AnimationsOf(Event))
		{
			Event.*Each = BringAnimation(Home, Event.*Each);
		}
		if (uint8 FEvent::*const Path = PathOf(Event); Path != nullptr)
		{
			Event.*Path = BringPath(Home, Event.*Path);
		}
		if (IsOnChain(Event))
		{
			Event.A = BringSmallSprite(Home, Event.A);
			Event.B = BringSmallSprite(Home, Event.B);
		}
		Event.ShotKind = BringShotKind(Home, Event.ShotKind);
		Event.Sound = BringSound(Home, Event.Sound);
		NoteUse(Event);
		Goal.Level.Events[*Free] = Event;
		if (!bHasRoom)
		{
			Events.erase({&Home, Number});
		}
		return *Free;
	}

	bool FThingCarrier::HasSameSprite(const FWorldlyLevel& Home, std::size_t Number) const
	{
		const FSpriteSet& Here = Goal.Sprites;
		const FSpriteSet& There = Home.Sprites;
		return (!Jazz1::IsOfWorld(Number) || Goal.Colours == Home.Colours) && Here.EdgeColumns[Number] == There.EdgeColumns[Number] && Here.EdgeRows[Number] == There.EdgeRows[Number]
			&& AreSame(Here.Sprites[Number], There.Sprites[Number]);
	}

	bool FThingCarrier::HasSameAnimation(const FWorldlyLevel& Home, uint8 Number, int32 Links) const
	{
		constexpr int32 LongestChain = 10;
		const FAnimation& Here = Goal.Level.Animations[Number];
		const FAnimation& There = Home.Level.Animations[Number];
		const std::size_t Frames = FramesOf(There);
		if (Frames == 0 || Here.FrameCount == 0)
		{
			// Nothing is seen of it, whatever else is said of it.
			return Frames == Here.FrameCount;
		}
		if (Links > LongestChain || Here.MuzzleColumn != There.MuzzleColumn || Here.MuzzleRow != There.MuzzleRow || Here.Next != There.Next || Here.NextColumn != There.NextColumn
			|| Here.NextRow != There.NextRow || Here.Height != There.Height || Here.FrameCount != There.FrameCount || Here.Columns != There.Columns || Here.Rows != There.Rows || Here.Sprites != There.Sprites)
		{
			return false;
		}
		const auto IsShownAlike = [&](uint16 Sprite)
		{
			const bool bIsHere = Sprite <= Goal.Sprites.WorldCount;
			return bIsHere == (Sprite <= Home.Sprites.WorldCount) && (!bIsHere || HasSameSprite(Home, Sprite));
		};
		return std::ranges::all_of(std::span(There.Sprites).first(Frames), IsShownAlike)
			&& (There.Next == 0 || There.Next >= Jazz1::AnimationCount || HasSameAnimation(Home, There.Next, Links + 1));
	}

	uint8 FThingCarrier::BringAnimation(const FWorldlyLevel& Home, uint8 Number)
	{
		const uint8 Plain = Number & AnimationMask;
		if (HasSameAnimation(Home, Plain))
		{
			return Number;
		}
		if (const auto Known = Animations.find({&Home, Number}); Known != Animations.end())
		{
			return static_cast<uint8>(Known->second);
		}
		const std::size_t Free = static_cast<std::size_t>(Jazz1::WholeBlockAnimation) + 1 + Animations.size();
		if (Free >= Jazz1::MostAnimations)
		{
			return Lack();
		}
		const auto There = static_cast<uint8>(Free);
		Animations[{&Home, Number}] = There;
		FAnimation Animation = Home.Level.Animations[Plain];
		Animation.bShatters = Plain != Number;
		Animation.FrameCount = static_cast<uint8>(FramesOf(Animation));
		for (uint16& Sprite : std::span(Animation.Sprites).first(FramesOf(Animation)))
		{
			Sprite = Sprite > Home.Sprites.WorldCount ? Jazz1::NoSprite : BringSprite(Home, Sprite);
		}
		if (Animation.FrameCount == 0)
		{
			// Its frames tell it from a place that is free: it has one, of which nothing is seen.
			Animation = {};
			Animation.FrameCount = 1;
			Animation.Sprites[0] = Jazz1::NoSprite;
		}
		Animation.Next = Animation.Next < Jazz1::AnimationCount ? BringEffect(Home, Animation.Next) : uint8{0};
		Goal.Level.Animations[Free] = Animation;
		return There;
	}

	void FThingCarrier::AddPicture(const FWorldlyLevel& Home, std::size_t From, std::size_t Number)
	{
		const auto Colours = std::ranges::find(Art.Colours, Home.Colours);
		const auto World = static_cast<std::size_t>(Colours - Art.Colours.begin());
		if (Colours == Art.Colours.end())
		{
			if (Art.Colours.size() == Jazz1::FBroughtArt::MostWorlds)
			{
				Lack();
				return;
			}
			Art.Colours.push_back(Home.Colours);
		}
		Art.Pictures.push_back({Number, Home.Sprites.Sprites[From], Home.Sprites.EdgeColumns[From], Home.Sprites.EdgeRows[From], World});
	}

	uint16 FThingCarrier::BringSprite(const FWorldlyLevel& Home, uint16 Number)
	{
		if (HasSameSprite(Home, Number))
		{
			return Number;
		}
		if (const auto Known = Sprites.find({&Home, Number}); Known != Sprites.end())
		{
			return Known->second;
		}
		const auto There = static_cast<uint16>(Jazz1::SpriteCount + Sprites.size());
		Sprites[{&Home, Number}] = There;
		AddPicture(Home, Number, There);
		return There;
	}

	uint8 FThingCarrier::BringSmallSprite(const FWorldlyLevel& Home, uint8 Number)
	{
		if (HasSameSprite(Home, Number))
		{
			return Number;
		}
		if (const auto Known = SmallSprites.find({&Home, Number}); Known != SmallSprites.end())
		{
			return static_cast<uint8>(Known->second);
		}
		constexpr std::size_t FirstOfWorld = 1;
		constexpr std::size_t EndOfWorld = 0xfe;
		for (std::size_t Free = FirstOfWorld; Free < EndOfWorld; ++Free)
		{
			if (!SpritesUsed[Free] && Goal.Sprites.Sprites[Free].Pixels.empty())
			{
				SpritesUsed[Free] = true;
				SmallSprites[{&Home, Number}] = static_cast<uint16>(Free);
				AddPicture(Home, Number, Free);
				return static_cast<uint8>(Free);
			}
		}
		return Lack();
	}

	uint8 FThingCarrier::BringShotKind(const FWorldlyLevel& Home, uint8 Number)
	{
		constexpr std::size_t Count = Jazz1::ShotKindCount;
		const std::size_t From = Number % Count;
		if (const auto Known = ShotKinds.find({&Home, static_cast<int32>(From)}); Known != ShotKinds.end())
		{
			return static_cast<uint8>(Known->second);
		}
		FShotKind Shots = Home.Level.ShotKinds[From];
		for (std::size_t Barrel = 0; Barrel < FShotKind::Barrels; ++Barrel)
		{
			uint16& Sprite = Shots.Sprites[Barrel];
			if (Sprite != 0)
			{
				Sprite = Shots.Flags[Barrel] == FShotKind::LetsObjectGo ? BringEvent(Home, Sprite & 0x7f) : BringSprite(Home, Sprite);
			}
		}
		Shots.HitAnimation = BringEffect(Home, Shots.HitAnimation);
		Shots.HitSound = BringSound(Home, Shots.HitSound);
		Shots.Sound = BringSound(Home, Shots.Sound);
		if (AreSame(Shots, Goal.Level.ShotKinds[From]))
		{
			return static_cast<uint8>(From);
		}
		// Not one that would show what other things are hit by, as long as there are others.
		std::array<bool, Count> Taken = ShotKindsUsed;
		std::transform(Taken.begin(), Taken.end(), BehavioursUsed.begin(), Taken.begin(), std::logical_or<>());
		std::optional<uint8> Free = FirstFree(Taken, 1);
		Free = Free ? Free : FirstFree(ShotKindsUsed, 1);
		if (!Free)
		{
			return Lack();
		}
		ShotKindsUsed[*Free] = true;
		Goal.Level.ShotKinds[*Free] = Shots;
		ShotKinds[{&Home, static_cast<int32>(From)}] = *Free;
		return *Free;
	}

	uint8 FThingCarrier::BringPath(const FWorldlyLevel& Home, uint8 Number)
	{
		constexpr std::size_t Count = Jazz1::PathCount;
		const std::size_t From = Number % Count;
		if (Home.Level.Paths[From] == Goal.Level.Paths[From])
		{
			PathsUsed[From] = true;
			return static_cast<uint8>(From);
		}
		if (const auto Known = Paths.find({&Home, static_cast<int32>(From)}); Known != Paths.end())
		{
			return static_cast<uint8>(Known->second);
		}
		const std::optional<uint8> Free = FirstFree(PathsUsed, 0);
		if (!Free)
		{
			return Lack();
		}
		PathsUsed[*Free] = true;
		Goal.Level.Paths[*Free] = Home.Level.Paths[From];
		Paths[{&Home, static_cast<int32>(From)}] = *Free;
		return *Free;
	}

	/** Sounds are known by their names in all levels. A thing whose sound finds no place is silent. */
	uint8 FThingCarrier::BringSound(const FWorldlyLevel& Home, uint8 Number)
	{
		FLevel& Level = Goal.Level;
		const std::size_t From = Number - std::size_t{1};
		if (Number == 0 || Number > Jazz1::SoundCount || Home.Level.SoundNames[From].empty())
		{
			return 0;
		}
		for (std::size_t Place = 0; Place < Level.SoundNames.size(); ++Place)
		{
			if (Level.SoundNames[Place] == Home.Level.SoundNames[From] && Level.SoundRates[Place] == Home.Level.SoundRates[From])
			{
				return static_cast<uint8>(Place + 1);
			}
		}
		const auto Free = std::ranges::find_if(Level.SoundNames, &std::string::empty);
		if (Free == Level.SoundNames.end())
		{
			return 0;
		}
		const std::ptrdiff_t Place = Free - Level.SoundNames.begin();
		*Free = Home.Level.SoundNames[From];
		Level.SoundRates[static_cast<std::size_t>(Place)] = Home.Level.SoundRates[From];
		return static_cast<uint8>(Place + 1);
	}
}
