#include "Jazz2/Mods/Card.h"

#include "Jazz2/Mods/Look.h"
#include "Jazz2/Picture/PictureColours.h"
#include "Jazz2/Play/Players.h"
#include "Mods/Characters.h"
#include "Repainting.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** One of the figure's pictures, so many times as large. */
		struct FPose
		{
			int32 Animation;
			std::size_t Frame;
			int32 Times;
		};
		/** The rabbits are small in the easiest game and huge in the hardest. */
		constexpr std::array<FPose, FCard::DifficultyCount> ForDifficulties{{{Pose::LooksUp, 1, 2}, {Pose::Stands, 0, 3}, {Pose::Shoots, 0, 4}}};
		constexpr FPose InChoice{Pose::Stands, 0, 4};
		constexpr std::array AllPoses{int32{Pose::LooksUp}, int32{Pose::Stands}, int32{Pose::Shoots}};

		std::vector<FPlainPicture> PicturesOf(const FAnimationSet& Set, int32 Animation, bool bRunsBack)
		{
			std::vector<FPlainPicture> Pictures;
			for (std::size_t Frame = 0; Frame < Set.Animations[static_cast<std::size_t>(Animation)].Count; ++Frame)
			{
				Pictures.push_back(PlainPictureOf(Set, Animation, Frame));
			}
			if (bRunsBack)
			{
				std::ranges::reverse(Pictures);
			}
			return Pictures;
		}

		FPlainPicture Enlarged(const FPlainPicture& Picture, int32 Times)
		{
			FPlainPicture Large{Picture.Width * Times, Picture.Height * Times, Picture.HotX * Times, Picture.HotY * Times, {}};
			Large.Pixels.reserve(static_cast<std::size_t>(Large.Width) * static_cast<std::size_t>(Large.Height));
			for (int32 Place = 0; Place < Large.Width * Large.Height; ++Place)
			{
				Large.Pixels.push_back(Picture.Pixels[static_cast<std::size_t>(Place / Large.Width / Times * Picture.Width + Place % Large.Width / Times)]);
			}
			return Large;
		}

		/** It stands where the other does, its middle under that one's. */
		FPlainPicture InPlaceOf(const FPlainPicture& Other, FPlainPicture Picture)
		{
			Picture.HotX = Other.HotX + (Other.Width - Picture.Width) / 2;
			Picture.HotY = Other.HotY + Other.Height - Picture.Height;
			return Picture;
		}
	}

	FColourSet FCard::AsWorn(uint32 Worn) const
	{
		return Own.In(FirstJazz != nullptr ? DressedFirstJazz(InPlay, *FirstJazz, Worn, true) : Worn != 0 ? Dressed(InPlay, Worn) : InPlay);
	}

	TResult<FCard> ReadCard(const FSetsColours& Colours, const FAnimationLibrary& Library, const Mods::FCharacter& Who)
	{
		constexpr std::size_t FirstFreeInPlay = 0x61;
		constexpr std::size_t FirstFreeInMenus = 1;
		FCard Card;
		Card.Character = RabbitOf(Who);
		Card.Name = Who.Name;
		// A rabbit has the number of its set.
		const TResult<std::shared_ptr<FAnimationSet>> Figure = CopySet(Library, Card.Character);
		const TResult<std::shared_ptr<FAnimationSet>> Menus = CopySet(Library, AnimationSet::MenuPictures);
		if (!Figure || !Menus)
		{
			return !Figure ? Figure.Error() : Menus.Error();
		}
		const FMenuPictures Its = MenuPicturesOf(Card.Character).value_or(FMenuPictures{});
		const FPlainPicture InPlace = PlainPictureOf(*Menus.Value(), Its.Turning, 0);
		const std::vector<FPlainPicture> Difficulties = PicturesOf(*Menus.Value(), Its.Difficulties, false);
		bool bTurns = false;
		bool bHasName = false;
		bool bHasDifficulties = false;
		Card.InPlay = Colours.Of(Card.Character).Now;
		Card.InMenus = Colours.Of(AnimationSet::MenuPictures).Now;
		if (Who.Files != nullptr)
		{
			FRepainting OfFigure(*Who.Files);
			OfFigure.Add(*Figure.Value(), Card.Character, Colours.Of(Card.Character), AllPoses);
			Card.Own = OfFigure.Paint(FirstFreeInPlay);
			FRepainting ForMenus(*Who.Files);
			ForMenus.Add(*Menus.Value(), AnimationSet::MenuPictures, Colours.Of(AnimationSet::MenuPictures), std::array{Its.Turning, Its.Name, Its.Difficulties});
			Card.InMenus = ForMenus.Paint(FirstFreeInMenus).In(Card.InMenus);
			bTurns = ForMenus.Has(AnimationSet::MenuPictures, Its.Turning);
			bHasName = ForMenus.Has(AnimationSet::MenuPictures, Its.Name);
			bHasDifficulties = ForMenus.Has(AnimationSet::MenuPictures, Its.Difficulties);
		}
		const auto Posed = [&](const FPose& Posed, const FPlainPicture& For) { return InPlaceOf(For, Enlarged(PlainPictureOf(*Figure.Value(), Posed.Animation, Posed.Frame), Posed.Times)); };
		Card.Figure = PlainPictureOf(*Figure.Value(), Pose::Stands, 0);
		Card.Turning = bTurns ? FCard::FShown{PicturesOf(*Menus.Value(), Its.Turning, Its.bTurnsBack), true} : FCard::FShown{{Posed(InChoice, InPlace)}, false};
		if (bHasName)
		{
			Card.NamePictures = {PicturesOf(*Menus.Value(), Its.Name, Its.bNameRunsBack), true};
		}
		if (bHasDifficulties)
		{
			Card.Difficulties = {PicturesOf(*Menus.Value(), Its.Difficulties, false), true};
		}
		else
		{
			for (std::size_t Number = 0; Number < std::min(Difficulties.size(), ForDifficulties.size()); ++Number)
			{
				Card.Difficulties.Pictures[Number] = Posed(ForDifficulties[Number], Difficulties[Number]);
			}
		}
		return Card;
	}

	FCard CardOf(const FSetsColours& Colours, std::shared_ptr<const FFirstJazz> Jazz, const Mods::FCharacter& Who)
	{
		/** He has one picture that is meant for the choice between them. */
		constexpr std::size_t WithWeapon = 1;
		FCard Card;
		Card.Character = Character::FirstJazz;
		Card.Name = Who.Name;
		Card.Difficulties = {PicturesOf(Jazz->Set, FFirstJazz::Portraits, false), true};
		Card.Turning = {{Card.Difficulties.Pictures[WithWeapon]}, true};
		Card.Figure = PlainPictureOf(Jazz->Set, Pose::Stands, 0);
		Card.InMenus = Jazz->PortraitColours;
		Card.InPlay = Colours.Of(AnimationSet::MenuPictures).Now;
		Card.Own = Jazz->Own;
		Card.FirstJazz = std::move(Jazz);
		return Card;
	}
}
