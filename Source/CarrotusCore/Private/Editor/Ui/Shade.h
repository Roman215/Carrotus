#pragma once

#include "Foundation/Types.h"

namespace Carrotus::Editor
{
	/** The numbers of the editor's own colours, as the palette of its pictures has them. */
	namespace Shade
	{
		inline constexpr uint8 Clear = 0;
		inline constexpr uint8 Black = 1;
		inline constexpr uint8 White = 2;
		inline constexpr uint8 Light = 3;
		inline constexpr uint8 Middle = 4;
		inline constexpr uint8 Dark = 5;
		inline constexpr uint8 Panel = 6;
		inline constexpr uint8 PanelLight = 7;
		inline constexpr uint8 PanelDark = 8;
		inline constexpr uint8 Field = 9;
		inline constexpr uint8 Button = 10;
		inline constexpr uint8 ButtonLight = 11;
		inline constexpr uint8 ButtonDark = 12;
		inline constexpr uint8 ButtonOver = 13;
		inline constexpr uint8 Orange = 14;
		inline constexpr uint8 OrangeLight = 15;
		inline constexpr uint8 OrangeDark = 16;
		inline constexpr uint8 Green = 17;
		inline constexpr uint8 GreenLight = 18;
		inline constexpr uint8 GreenDark = 19;
		inline constexpr uint8 Red = 20;
		inline constexpr uint8 RedLight = 21;
		inline constexpr uint8 RedDark = 22;
		inline constexpr uint8 Blue = 23;
		inline constexpr uint8 BlueLight = 24;
		inline constexpr uint8 BlueDark = 25;
		inline constexpr uint8 Yellow = 26;
		inline constexpr uint8 YellowDark = 27;
		inline constexpr uint8 Purple = 28;
		inline constexpr uint8 Ground = 32;
		inline constexpr uint8 GroundLight = 33;
		inline constexpr uint8 Cream = 34;
		inline constexpr uint8 Line = 35;
	}

	/** Its icons, in the order they stand in their picture. */
	enum class EIcon : uint8
	{
		Back,
		Play,
		Undo,
		Redo,
		Brush,
		Eraser,
		Fill,
		Box,
		Pick,
		Select,
		Tiles,
		Things,
		Eye,
		EyeOff,
		Grid,
		Solid,
		Plus,
		Minus,
		Settings,
		Trash,
		Up,
		Down,
		Copy,
		Flip,
		Pencil,
		Start,
		Secret,
		Next,
		End,
		Planet,
		Folder,
		Map,
		Water,
		Music,
		Light,
		Layers,
		Help,
		Pointer,
		Close,
		None,
	};
	inline constexpr int32 IconSize = 16;
}
