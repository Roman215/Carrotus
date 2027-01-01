#pragma once

#include "Jazz2/Picture/DrawContext.h"

#include <initializer_list>
#include <string>
#include <string_view>

namespace Carrotus::Jazz2
{
	/** The game's letters, by the number of their animation in its set. */
	enum class EFont : int32
	{
		Large,
		Small,
		Title,
		/** The menus have letters of their own. */
		MenuLarge,
		MenuSmall,
	};

	/** Colours a letter's item as FWrittenLetter says. */
	void InkLetter(const FDrawContext& C, FFrameItem& Item, int32 Colour, int32 Grey);

	/** Where a line of text stands in a view: from its left, about its middle or up to a distance from its right. */
	struct FTextPlace
	{
		enum class EFrom : uint8
		{
			Left,
			Middle,
			Right,
		};

		EFrom From = EFrom::Left;
		int32 X = 0;
		int32 Y = 0;

		static constexpr FTextPlace Left(int32 X, int32 Y) { return {EFrom::Left, X, Y}; }
		static constexpr FTextPlace Middle(int32 Aside, int32 Y) { return {EFrom::Middle, Aside, Y}; }
		static constexpr FTextPlace Right(int32 X, int32 Y) { return {EFrom::Right, X, Y}; }
	};

	/** Writes into a view. Some letters of a text are no letters but say how it is written: how far they stand apart, or that they are coloured. */
	class FLetters
	{
	public:
		/** What moves has a key, which stands for 256 letters. */
		FLetters(const FDrawContext& InC, EFont Font, uint32 InKey = 0);

		void Write(FTextPlace Place, std::string_view Text) const;
		/** What cannot be chosen. */
		void WriteGrey(FTextPlace Place, std::string_view Text) const;
		/** All of it so many numbers further on in the colours. A mark at its start is a letter here. */
		void WriteColoured(FTextPlace Place, int32 Colour, std::string_view Text) const;
		/** In the level, where the place goes by parts of a pixel. */
		void WriteAt(int32 X, int32 Y, std::string_view Text) const;
		/** The last letter stands just before Right; nothing in it is but a letter. */
		void WriteBefore(int32 Right, int32 Y, std::string_view Text) const;
		/** The letters rise and fall, the wilder the smaller Calm is, and stand right against each other. All of them are letters. */
		void WriteWaving(FTextPlace Place, int32 Angle, int32 Calm, std::string_view Text) const;
		/** Every letter circles about its place; an at-sign begins another line. */
		void WriteCircling(FTextPlace Place, int32 Angle, int32 Calm, std::string_view Text) const;
		int32 WidthOf(std::string_view Text) const;

	private:
		struct FOrigin
		{
			int32 Layer = 0;
			int32 X = 0;
			int32 Y = 0;
			bool bFromCorner = false;
			int32 Grey = 0;
			int32 Colour = 0;
			bool bMarkIsLetter = false;
		};

		/** Nothing for a letter without a picture, which leaves as much room as a space. */
		const FLoadedFrame* PictureOf(uint8 Letter) const;
		int32 NumberOf(uint8 Letter) const { return FirstFrame + Letter - ' '; }
		/** The next colour of a text whose letters all have others. */
		int32 NextOnItsOwn(int32 Colour) const;
		int32 WidthOfWaving(std::string_view Text) const;
		int32 WidthOfCircling(std::string_view Text) const;
		int32 StartOf(FTextPlace Place, int32 Width) const;
		void WriteFrom(const FOrigin& Origin, std::string_view Text) const;
		void Put(const FOrigin& Origin, uint8 Letter, int32 X, int32 Y, int32 Colour, std::size_t Index) const;

		const FDrawContext& C;
		bool bOfMenu;
		int32 FirstFrame;
		int32 CirclingSpaceWidth;
		uint32 Key;
	};

	/** Puts numbers where a text of the game has its marks for them. */
	std::string Filled(std::string_view Text, std::initializer_list<int32> Numbers);
}
