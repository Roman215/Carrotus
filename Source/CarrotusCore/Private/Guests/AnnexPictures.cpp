#include "AnnexPictures.h"

#include "GuestPictures.h"
#include "Jazz2/Picture/ViewContext.h"

#include <algorithm>

namespace Carrotus::Guests
{
	namespace
	{
		constexpr uint8 White = FGuestPictures::White;
		constexpr int32 RowsOfStep = 256;
		/** Where the second game's keys for what flies about begin; those of things lie below. */
		constexpr uint32 FirstParticleKey = 0x60000000;
		/** Beyond those of the guests: things from here on, and particles after them. */
		constexpr uint32 FirstKey = 0xd0000000;
		constexpr uint32 KeyOfParticles = 0xe0000000;

		FColourSet WithWhite(FColourSet Colours)
		{
			Colours[White] = Colours[Jazz2::SpriteWhite];
			return Colours;
		}
	}

	FAnnexPictures::FAnnexPictures(Jazz2::FAnimationBank InBank, const FColourSet& Colours, std::span<const Jazz2::FGemColours> Gems)
		: Bank(std::move(InBank)), OwnColours(WithWhite(Colours)), Images(Bank, RowsOfStep, White), Sets(OwnColours, Gems), Shields({})
	{
	}

	void FAnnexPictures::PutOn(FImageSheet& Sheet)
	{
		FirstOnSheet = Sheet.ImageCount();
		Jazz2::PutSprites(Sheet, Bank, White);
	}

	bool FAnnexPictures::MoveOver(FFrameItem& Item, FImageSheet& Sheet, const Jazz1::FAnnexView& View) const
	{
		const bool bIsParticle = Item.Key >= FirstParticleKey;
		const FImageSheet& From = Images.Sheet();
		if (Item.Kind == EFrameItem::Image)
		{
			if (Item.Image == FFrameItem::None)
			{
				return false;
			}
			if (Item.Source.Width == 0)
			{
				const FImageSheet::FPlace& Whole = From.Place(Item.Image);
				Item.Source = {0, 0, Whole.Width, Whole.Height};
			}
		}
		Item.X = Item.X >> 16;
		Item.Y = Item.Y >> 16;
		Item.bFromCorner = false;
		// It may still be on its way out of the view, or into it.
		constexpr int32 Beyond = 64;
		const int32 X = Item.X + Item.OffsetX - View.Left;
		const int32 Y = Item.Y + Item.OffsetY - View.Top;
		if (X + Item.Source.Width < -Beyond || Y + Item.Source.Height < -Beyond || X > View.Width + Beyond || Y > View.Height + Beyond)
		{
			return false;
		}
		if (Item.Kind == EFrameItem::Image && Item.Image < From.ImageCount())
		{
			Item.Image += FirstOnSheet;
		}
		else if (Item.Kind == EFrameItem::Image)
		{
			std::vector<uint8> Pixels = From.Copy(Item.Image);
			if (bIsParticle)
			{
				std::ranges::replace(Pixels, Jazz2::SpriteWhite, White);
			}
			const FImageSheet::FPlace& Place = From.Place(Item.Image);
			Item.Image = Sheet.AddAside(Place.Width, Place.Height, Pixels);
			if (Item.Image == FFrameItem::None)
			{
				return false;
			}
		}
		if (Item.Ink.Keep == 0 && Item.Ink.Set == Jazz2::SpriteWhite)
		{
			Item.Ink.Set = White;
		}
		if (Item.Key != 0)
		{
			Item.Key = bIsParticle ? Item.Key - FirstParticleKey + KeyOfParticles : Item.Key + FirstKey;
		}
		return true;
	}

	void FAnnexPictures::Show(FImageSheet& Sheet, const FGuestGround& Ground, const Jazz1::FAnnexView& View, std::vector<FFrameItem>& Items)
	{
		Frame.Clear();
		Images.BeginStep();
		// What a picture leaves to luck changes nothing of play.
		Jazz2::FRandomNumbers Luck = Ground.State.Random;
		const Jazz2::FViewContext C{
			{Bank, Images, Sets, Frame, {0, 0, View.Width, View.Height}}, Ground.World, Ground.State, Ground.Output, Shields, nullptr, nullptr, Art, nullptr, View.Player, Luck};
		for (int32 Layer = Jazz2::LayerCount - 1; Layer >= 0; --Layer)
		{
			Jazz2::AddThings(C, Layer);
			if (Layer == Jazz2::PlayLayer)
			{
				Jazz2::AddParticles(C);
			}
		}
		for (FFrameItem& Item : Frame.Items)
		{
			if (MoveOver(Item, Sheet, View))
			{
				Items.push_back(Item);
			}
		}
	}
}
