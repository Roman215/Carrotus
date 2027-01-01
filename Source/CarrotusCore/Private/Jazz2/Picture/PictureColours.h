#pragma once

#include "Foundation/Colour.h"
#include "Jazz2/Play/PlayWorld.h"

#include <memory>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The ways in which the numbers of a picture are turned into colours. */
	enum class EColours : uint8
	{
		Level,
		/** Half of a colour that turns to white, for what has just been hit. */
		Flash,
		/** Blue ice; the numbers are how bright the thing in it is. */
		Ice,
		/** The same for numbers of the level's colours. */
		IceByColour,
		/** The colours of a gem, by its kind; what is behind it shines through. */
		Gem,
		/** As many numbers further on, for letters. */
		Further,
		/** As dark as a step of the light, of 32. */
		Lit,
		/** Every number as bright as it is, without a colour. */
		Grey,
		/** The number is how much there is of one part of a colour: of red, green or blue. */
		Part,
		/** What water glints in, from the brightest to the darkest. */
		Glint,
		/** What the lights around a shining player add, by how many of them there are. */
		Shine,
		/** Two thirds of a colour and one of a dark grey. */
		Smoke,
		/** What a fire shield adds. */
		Fire,
		/** A player's own, by the numbers its ranges begin at (FPlayer::OwnColours). */
		Player,
		/** The same in the colours of the menus. */
		PlayerInMenus,
		/** The first game's Jazz: his own, but for the ranges that a player has chosen others for. */
		FirstJazz,
		FirstJazzInMenus,
		/** His pictures of the difficulties, as dark as a step of the light. */
		FirstJazzPortrait,
		/** A look with its own among them. */
		Look,
		/** What the pane behind a level's menu adds, of 31. */
		Pane,
		/** One of the worlds that the first game's things in a level are from. */
		FirstThings,
		/** Those of another game's pictures, by how many others came before. */
		OtherGame,
	};

	/** Of 255. */
	int32 Brightness(const FColour& Colour);
	/** Colours as they look in blue ice, by how bright each is. */
	FColourSet InIce(const FColourSet& Colours);
	/** A level's as somebody wears them, by FPlayer::OwnColours. */
	FColourSet Dressed(const FColourSet& Level, uint32 Worn);
	/** The same with the first game's Jazz in it, whose colours lie at their own numbers. */
	FColourSet DressedFirstJazz(const FColourSet& Level, const FFirstJazz& Jazz, uint32 Worn, bool bInMenus);
	/** Which of the nine kinds of colours one of a player's four ranges has. */
	int32 PlayerColourKind(uint32 OwnColours, int32 Range);

	/** The colour sets of a level's pictures. Each is made when something first asks for it. */
	class FPictureColours
	{
	public:
		/** Gems are the runs of numbers that gems have their colours from; none where there are no gems. */
		explicit FPictureColours(const FColourSet& InLevel, std::span<const FGemColours> InGems = {}, std::shared_ptr<const FFirstJazz> InFirstJazz = nullptr,
			std::vector<std::shared_ptr<const FLook>> InLooks = {}, std::shared_ptr<const Guests::FFirstThings> InThings = nullptr);

		/** The number of a set; Look says whose it is, for those of looks, from 1 on. */
		uint8 Find(EColours Kind, int32 Which = 0, int32 Look = 0);
		/** That for a player's picture, whoever they are in it. */
		uint8 FindPlayer(const FAnimationBank& Bank, int32 Frame, uint32 OwnColours);
		/** Another game's, or such as are nobody else's. They stay among the sets, so there can only be a few. */
		uint8 FindOther(const FColourSet& Colours);
		/** Lets go of all of those, before the next picture. */
		void ForgetOthers();
		const std::vector<FColourSet>& All() const { return Sets; }
		/** What a set would be if the level had other colours. */
		FColourSet With(uint8 Set, const FColourSet& Others) const { return FPictureColours(Others, Gems, FirstJazz, Looks, Things).Make(Made[Set]); }

	private:
		struct FMade
		{
			EColours Kind = EColours::Level;
			int32 Which = 0;
			int32 Look = 0;

			friend bool operator==(const FMade&, const FMade&) = default;
		};

		FColourSet Make(const FMade& What) const;

		FColourSet Level;
		std::span<const FGemColours> Gems;
		std::shared_ptr<const FFirstJazz> FirstJazz;
		std::vector<std::shared_ptr<const FLook>> Looks;
		std::shared_ptr<const Guests::FFirstThings> Things;
		std::vector<FMade> Made;
		std::vector<FColourSet> Sets;
	};
}
