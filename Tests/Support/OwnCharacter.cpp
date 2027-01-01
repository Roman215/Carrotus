#include "Support/OwnCharacter.h"

#include "Jazz1/Mods/GameArt.h"
#include "Jazz2/Mods/GameArt.h"
#include "Mods/OtherSounds.h"

#include <algorithm>

namespace Carrotus::Tests
{
	namespace
	{
		/** Of the numbers that all pictures of either game keep. */
		constexpr int16 Any = 0xf0;

		void WritePink(const FScratchFolder& Files, const std::string& Key, Mods::FGamePicture& Picture)
		{
			Picture.OwnColours[Any] = Pink;
			std::ranges::replace_if(Picture.Pixels, [](int16 Pixel) { return Pixel != Mods::FGamePicture::Clear; }, Any);
			Files.Write("Characters/" + Key + "/pictures/" + Picture.Name + ".png", TextOf(Mods::WriteFile(Picture)));
		}
	}

	bool IsPink(const FColour& Colour)
	{
		constexpr int32 ThreeShades = 12;
		return std::ranges::equal(Colour, Pink, [](int32 One, int32 Other) { return std::abs(One - Other) <= ThreeShades; });
	}

	bool HasPink(const FColourSet& Colours) { return std::ranges::any_of(Colours, IsPink); }

	std::string TextOf(const std::vector<uint8>& Bytes) { return {Bytes.begin(), Bytes.end()}; }

	void WriteCharacter(const FScratchFolder& Files, const std::string& Key, Mods::EPlaysLike Base)
	{
		Files.Write("Characters/" + Key + "/character.txt", TextOf(Mods::WriteCharacter(Key, Base)));
	}

	void WritePink(const FScratchFolder& Files, const FJazz2Game& Game, const std::string& Key, int32 Set, std::span<const int32> Only)
	{
		Jazz2::FAnimationSet Shown = *Game.Animations.ReadSet(Set).Value();
		const Jazz2::FSetsColours Colours = Jazz2::FSetsColours::Read(Game.Folder).Value();
		for (Mods::FGamePicture& Picture : PicturesOf(Shown, Set, Colours.Of(Set), Only))
		{
			WritePink(Files, Key, Picture);
		}
	}

	void WritePink(const FScratchFolder& Files, const FJazz1Game& Game, const std::string& Key)
	{
		constexpr std::size_t PicturesOfHim = 0x2e;
		const FColourSet Colours = Jazz1::ColoursOfAllWorlds(Game.Folder);
		// None of the worlds has them all.
		for (const int32 World : {0, 21, 40, 50})
		{
			TResult<Jazz1::FSpriteSet> Set = Jazz1::LoadSprites(Game.Folder, World);
			for (Mods::FGamePicture& Picture : Set ? PicturesOfAll(Set.Value(), Colours, Colours) : Jazz1::FPictureList())
			{
				if (Picture.Name.starts_with("sprites/shared/"))
				{
					WritePink(Files, Key, Picture);
				}
			}
		}
		Jazz1::FPanelPictures Panel = Jazz1::LoadPanelPictures(Game.Folder).Value();
		for (Mods::FGamePicture& Picture : PicturesOf(Panel, Colours, Colours))
		{
			if (Picture.Name == "panel/panel")
			{
				WritePink(Files, Key, Picture);
			}
		}
		TResult<Jazz1::FBonusSprites> Stage = Jazz1::LoadBonusSprites(Game.Folder);
		Jazz1::FPictureList Seen = Stage ? PicturesOf(Stage.Value(), Jazz1::ColoursOfBonusStages(Game.Folder)) : Jazz1::FPictureList();
		for (std::size_t Number = 0; Number < std::min(PicturesOfHim, Seen.size()); ++Number)
		{
			WritePink(Files, Key, Seen[Number]);
		}
	}

	void WriteSilence(const FScratchFolder& Files, const std::string& Key, std::string_view Sound)
	{
		Sound::FWave Wave;
		Wave.Rate = 11025;
		Wave.Values.resize(4000);
		Files.Write("Characters/" + Key + "/sounds/" + Mods::SoundFileName(Sound) + ".wav", TextOf(Sound::WriteWave(Wave)));
	}
}
