#include "GuestPictures.h"

#include "Jazz1/Play/Guest.h"
#include "Jazz2/Picture/Shining.h"

#include <algorithm>

namespace Carrotus::Guests
{
	namespace
	{
		/** Tells the guest's things from the first game's own. With it the keys of a rabbit's own pictures begin at 0x60000000. */
		constexpr uint32 GuestKey = Jazz1::IGuest::FirstKey;
		constexpr uint32 FirstSparkKey = 0xa0000000;

		constexpr int32 Whole(int32 Place)
		{
			return Place >> 16;
		}

		/** A dot and the next ones on the way it has come. */
		void ShowSpark(const Jazz2::FParticle& Spark, uint32 Key, std::vector<FFrameItem>& Items)
		{
			constexpr int32 Dots = 4;
			constexpr int32 Apart = 2;
			for (int32 Dot = 0; Dot < Dots; ++Dot)
			{
				FFrameItem& Item = Items.emplace_back();
				Item.Kind = EFrameItem::Fill;
				Item.Ink = FInk::Solid(Spark.Data[0]);
				Item.Ink.Own = 3;
				Item.Ink.Below = 1;
				Item.Ink.Colours = Jazz1::IGuest::OwnColours;
				Item.X = Whole(Spark.X - Spark.SpeedX * Apart * Dot);
				Item.Y = Whole(Spark.Y - Spark.SpeedY * Apart * Dot);
				Item.Source = {0, 0, 1, 1};
				Item.Key = Key + static_cast<uint32>(Dot);
			}
		}

		/** Half of one pixel's colour, and of another beside it that changes from step to step. */
		void ShowDrip(const Jazz2::FParticle& Drip, uint32 Key, int32 Step, std::vector<FFrameItem>& Items)
		{
			for (int32 Dot = 0; Dot < 2; ++Dot)
			{
				FFrameItem& Item = Items.emplace_back();
				Item.Kind = EFrameItem::Fill;
				Item.Ink = FInk::Solid(Drip.Data[0]);
				Item.Ink.Own = 2;
				Item.Ink.Below = 2;
				Item.Ink.Colours = Jazz1::IGuest::OwnColours;
				Item.X = Whole(Drip.X);
				Item.Y = Whole(Drip.Y);
				Item.OffsetX = Dot * (Step & 1);
				Item.OffsetY = Dot * (Step >> 1 & 1);
				Item.Source = {0, 0, 1, 1};
				Item.Key = Key + static_cast<uint32>(Dot);
			}
		}
	}

	void FGuestPictures::PutOn(FImageSheet& Sheet, const Jazz2::FAnimationBank& Bank, bool bWithArms)
	{
		constexpr int32 Tnt = 0x3b;
		constexpr int32 AsItIs = 0x20;
		Sprites = Jazz2::PutSprites(Sheet, Bank, White);
		Hisses = {};
		if (!bWithArms)
		{
			return;
		}
		const int32 Number = Bank.Animation(Bank.First(Jazz2::AnimationSet::Ammo) + Tnt).FirstFrame;
		const Jazz2::FLoadedFrame& Frame = Bank.Drawn(Number);
		const Jazz2::FSheetPicture& Picture = Sprites[static_cast<std::size_t>(Number)];
		for (std::size_t Step = 1; Step < Hisses.size(); ++Step)
		{
			const auto Size = static_cast<uint8>(Jazz2::Blast::SizeOfHiss(static_cast<int32>(Step)));
			const Jazz2::FStretch Stretch{Size, AsItIs};
			if (const Jazz2::FStretchedPixels Made = Jazz2::StretchPixels(Sheet, Picture, Frame, Stretch, Stretch); !Made.Pixels.empty())
			{
				Hisses[Step] = {Size, Made.Width, Made.Height, {{Sheet.Add(Made.Width, Made.Height, Made.Pixels), Picture.Ink}, Stretch(Frame.Hot.X), Stretch(Frame.Hot.Y)}};
			}
		}
	}

	bool FGuestPictures::ShowScaled(const Jazz2::FPicture& Picture, FFrameItem& Item) const
	{
		const auto Found = std::ranges::find_if(Hisses, [&Picture](const FSized& Each) { return Each.Size == Picture.Param && Each.Made.IsThere(); });
		if (Found == Hisses.end())
		{
			return false;
		}
		Item.Image = Found->Made.Picture.Image;
		Item.Ink = Found->Made.Picture.Ink;
		Item.OffsetX = Found->Made.X;
		Item.OffsetY = Found->Made.Y;
		Item.Source = {0, 0, Found->Width, Found->Height};
		return true;
	}

	void FGuestPictures::Show(const FGuestGround& Ground, std::vector<FFrameItem>& Items) const
	{
		for (const Jazz2::FPicture& Picture : Ground.Output.Pictures)
		{
			const auto Number = static_cast<std::size_t>(Picture.Frame);
			if (Number >= Sprites.size() || Sprites[Number].Image == FFrameItem::None)
			{
				continue;
			}
			const Jazz2::FLoadedFrame& Frame = Ground.World.Bank.Drawn(Picture.Frame);
			FFrameItem Item;
			Item.Image = Sprites[Number].Image;
			Item.Ink = Sprites[Number].Ink;
			Item.bMirrored = Picture.Direction < 0;
			Item.OffsetX = Item.bMirrored ? -Frame.Hot.X - Frame.Width + 1 : Frame.Hot.X;
			Item.OffsetY = Frame.Hot.Y;
			Item.Source = {0, 0, Frame.Width, Frame.Height};
			uint8 Colours = Jazz1::IGuest::OwnColours;
			switch (Picture.Mode)
			{
			case Jazz2::EDrawMode::Plain:
				break;
			case Jazz2::EDrawMode::PlayerColours:
				// Of all guests this is the first game's Jazz alone, who has the level's colours and those of who plays in his stead.
				Colours = Jazz1::IGuest::HeroColours;
				break;
			case Jazz2::EDrawMode::Translucent:
				Item.Ink.Own = 2;
				Item.Ink.Below = 2;
				break;
			case Jazz2::EDrawMode::Flat:
				Item.Ink.Keep = 0;
				Item.Ink.Set = White;
				break;
			case Jazz2::EDrawMode::Scaled:
				if (!ShowScaled(Picture, Item))
				{
					continue;
				}
				break;
			default:
				// The other ways to draw belong to things a guest never meets.
				continue;
			}
			Item.Ink.Colours = Colours;
			Item.Ink.Shines = Jazz2::Shines(Ground.State, Picture) ? FInk::AllQuarters : 0;
			Item.X = Whole(Picture.X);
			Item.Y = Whole(Picture.Y);
			Item.Key = Picture.Key == 0 ? 0 : Picture.Key | GuestKey;
			Items.push_back(Item);
		}
		for (std::size_t Index = 0; Index < Ground.State.Particles.size(); ++Index)
		{
			// Of all the kinds a guest makes but two: sparks by winding up for a dash and by electricity, and what drips from ice.
			const Jazz2::FParticle& Particle = Ground.State.Particles[Index];
			const uint32 Key = FirstSparkKey + static_cast<uint32>(Index) * 4;
			if (Particle.Kind == Jazz2::ParticleKind::Spark)
			{
				ShowSpark(Particle, Key, Items);
			}
			else if (Particle.Kind == Jazz2::ParticleKind::Drip)
			{
				ShowDrip(Particle, Key, Ground.State.Steps + static_cast<int32>(Index), Items);
			}
		}
	}
}
