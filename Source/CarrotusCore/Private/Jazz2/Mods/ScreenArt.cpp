#include "Jazz2/Mods/ScreenArt.h"

#include "Mods/PictureSheet.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FNamed
		{
			std::string_view Name;
			std::string_view Entry;
		};

		constexpr std::string_view Credits = "credits";
		constexpr std::string_view Cloth = "cloth";
		constexpr std::array<FNamed, 7> ScreenNames{{{"title", "Picture.Title"}, {"title-easter", "Picture.EasterTit"}, {"title-christmas", "Picture.Title-XMas"},
			{"loading", "Picture.Loading"}, {"continue", "Picture.Continue"}, {Credits, "Picture.CreditsEaster"}, {Cloth, "Picture.OrderTexture128x128"}}};

		struct FNamedPattern
		{
			FNamed Named;
			uint8 FirstOwn;
		};
		constexpr std::array<FNamedPattern, 3> PatternNames{{{{"small", "Menu.Texture.16x16"}, 0}, {{"middle", "Menu.Texture.32x32"}, 0xd0}, {{"large", "Menu.Texture.128x128"}, 0xe0}}};

		constexpr std::string_view MenuName = "menu";
		constexpr std::array<FNamed, 2> PaletteNames{{{MenuName, "Menu.Palette"}, {Credits, "Credits.Palette"}}};

		/** These two are shown in other colours than their own, by what their numbers say of light. */
		bool HasOthersColours(const FScreenArt::FScreen& Screen) { return Screen.Name == Credits || Screen.Name == Cloth; }

		void Append(std::vector<uint8>& Bytes, const FColourSet& Colours)
		{
			for (const FColour& Colour : Colours)
			{
				Bytes.insert(Bytes.end(), {Colour[0], Colour[1], Colour[2], uint8{0}});
			}
		}

		void Append(std::vector<uint8>& Bytes, uint32 Number)
		{
			for (int32 Part = 0; Part < 4; ++Part)
			{
				Bytes.push_back(static_cast<uint8>(Number >> 8 * Part));
			}
		}

		/** As the library has pictures. */
		std::vector<uint8> BytesOf(const FScreenPicture& Picture)
		{
			constexpr uint32 BitsOfPixel = 8;
			std::vector<uint8> Bytes;
			Append(Bytes, static_cast<uint32>(Picture.Width));
			Append(Bytes, static_cast<uint32>(Picture.Height));
			Append(Bytes, BitsOfPixel);
			Append(Bytes, Picture.Colours);
			Bytes.insert(Bytes.end(), Picture.Pixels.begin(), Picture.Pixels.end());
			return Bytes;
		}

		std::string ScreenName(std::string_view Name) { return "screens/" + std::string(Name); }
	}

	FScreenArt FScreenArt::Read(const FDataLibrary& Data)
	{
		FScreenArt Art;
		for (const FNamed& Named : ScreenNames)
		{
			if (TResult<FScreenPicture> Picture = ReadPicture(Data, Named.Entry))
			{
				const FColourSet Own = Picture->Colours;
				Art.Screens.push_back({Named.Name, Named.Entry, std::move(Picture.Value()), Own});
			}
		}
		for (const FNamedPattern& Pattern : PatternNames)
		{
			if (TResult<std::vector<uint8>> Pixels = Data.Read(Pattern.Named.Entry))
			{
				Art.Patterns.push_back({Pattern.Named.Name, Pattern.Named.Entry, Pattern.FirstOwn, std::move(Pixels.Value())});
			}
		}
		for (const FNamed& Named : PaletteNames)
		{
			if (const TResult<FColourSet> Colours = ReadColours(Data, Named.Entry))
			{
				Art.Palettes.push_back({Named.Name, Named.Entry, Colours.Value(), Colours.Value()});
			}
		}
		return Art;
	}

	void FScreenArt::PutInto(FDataLibrary& Data) const
	{
		for (const FScreen& Screen : Screens)
		{
			Data.Replace(Screen.Entry, BytesOf(Screen.Picture));
		}
		for (const FPattern& Pattern : Patterns)
		{
			Data.Replace(Pattern.Entry, Pattern.Pixels);
		}
		for (const FPalette& Palette : Palettes)
		{
			std::vector<uint8> Bytes;
			Append(Bytes, Palette.Colours);
			Data.Replace(Palette.Entry, std::move(Bytes));
		}
	}

	FPictureList PicturesOf(FScreenArt& Art)
	{
		FPictureList Pictures;
		for (FScreenArt::FScreen& Screen : Art.Screens)
		{
			Mods::FGamePicture& Picture = Pictures.emplace_back(Mods::SheetOf(ScreenName(Screen.Name), {Screen.Picture.Width, Screen.Picture.Height}, Screen.Picture.Pixels));
			Picture.Colours = Screen.Picture.Colours;
			Picture.OwnColours = Screen.Own;
			if (HasOthersColours(Screen))
			{
				Picture.Steady = Mods::NumbersIn(Picture.Pixels);
			}
		}
		const auto Menu = std::ranges::find(Art.Palettes, MenuName, &FScreenArt::FPalette::Name);
		for (FScreenArt::FPattern& Pattern : Art.Patterns)
		{
			const auto Side = static_cast<int32>(std::lround(std::sqrt(Pattern.Pixels.size())));
			Mods::FGamePicture Picture = Mods::SheetOf("menu/background-" + std::string(Pattern.Name), {Side, Side}, Pattern.Pixels);
			if (static_cast<std::size_t>(Side) * static_cast<std::size_t>(Side) != Pattern.Pixels.size() || Menu == Art.Palettes.end())
			{
				continue;
			}
			Picture.Colours = Menu->Colours;
			Picture.OwnColours = Menu->Own;
			if (Pattern.FirstOwn > 0)
			{
				Picture.bCanBeClear = true;
				Picture.Steady = ~Mods::NumbersBelow(Pattern.FirstOwn);
				std::ranges::replace_if(Picture.Pixels, [&Pattern](int16 Pixel) { return Pixel < Pattern.FirstOwn; }, Mods::FGamePicture::Clear);
				Picture.Put = [&Pattern](const Mods::FGamePicture& Changed) {
					std::ranges::transform(Changed.Pixels, Pattern.Pixels.begin(), [](int16 Pixel) { return Pixel == Mods::FGamePicture::Clear ? uint8{0} : static_cast<uint8>(Pixel); });
				};
			}
			Pictures.push_back(std::move(Picture));
		}
		return Pictures;
	}

	std::vector<Mods::FGamePalette> PalettesOf(FScreenArt& Art)
	{
		std::vector<Mods::FGamePalette> Palettes;
		for (FScreenArt::FPalette& Palette : Art.Palettes)
		{
			Palettes.push_back({std::string(Palette.Name), &Palette.Colours});
		}
		for (FScreenArt::FScreen& Screen : Art.Screens)
		{
			if (!HasOthersColours(Screen))
			{
				Palettes.push_back({ScreenName(Screen.Name), &Screen.Picture.Colours});
			}
		}
		return Palettes;
	}
}
