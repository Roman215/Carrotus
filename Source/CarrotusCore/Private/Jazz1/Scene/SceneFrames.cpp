#include "Jazz1/Scene/SceneFrames.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::size_t RowSize = 320;

		/** A frame's code, read from front to back; past its end there are only zeros. */
		class FCode
		{
		public:
			explicit FCode(std::span<const uint8> InBytes) : Bytes(InBytes) {}

			bool IsOver() const { return Place >= Bytes.size(); }
			uint8 U8() { return IsOver() ? uint8{0} : Bytes[Place++]; }
			std::size_t U16()
			{
				const std::size_t Low = U8();
				return Low | static_cast<std::size_t>(U8()) << 8;
			}

		private:
			std::span<const uint8> Bytes;
			std::size_t Place = 0;
		};

		/** Where on the screen the next pixel goes. */
		class FPen
		{
		public:
			explicit FPen(std::span<uint8> InScreen) : Screen(InScreen) {}

			bool IsOut() const { return Place >= Screen.size(); }
			void Skip(std::size_t Count) { Place += Count; }
			void Put(uint8 Pixel)
			{
				if (!IsOut())
				{
					Screen[Place] = Pixel;
				}
				++Place;
			}
			void Copy(FCode& Code, std::size_t Count)
			{
				for (; Count > 0; --Count)
				{
					Put(Code.U8());
				}
			}
			void Fill(uint8 Pixel, std::size_t Count)
			{
				for (; Count > 0; --Count)
				{
					Put(Pixel);
				}
			}
			/** Repeats what the row above has at the same place. */
			void Repeat(std::size_t Count)
			{
				for (; Count > 0; --Count)
				{
					Put(Place >= RowSize && !IsOut() ? Screen[Place - RowSize] : uint8{0});
				}
			}

		private:
			std::span<uint8> Screen;
			std::size_t Place = 0;
		};

		void DrawPacked(FCode& Code, FPen& Pen)
		{
			constexpr uint8 Repeats = 0x80;
			for (uint8 Order = Code.U8(); Order != 0; Order = Code.U8())
			{
				if (Order >= Repeats)
				{
					Pen.Fill(Code.U8(), Order - std::size_t{Repeats});
				}
				else
				{
					Pen.Copy(Code, Order);
				}
			}
			Pen.Put(Code.U8());
		}

		/** Orders of 80h and more repeat the row above, those of 40h and more a pixel; the greatest of each has its count behind it. */
		void DrawRows(FCode& Code, FPen& Pen)
		{
			constexpr uint8 FromAbove = 0x80;
			constexpr uint8 Same = 0x40;
			constexpr uint8 PixelFromAbove = 0xff;
			while (!Pen.IsOut() && !Code.IsOver())
			{
				const uint8 Order = Code.U8();
				if (Order >= FromAbove)
				{
					Pen.Repeat(Order == 0xff ? Code.U16() : Order - std::size_t{FromAbove} + 1);
				}
				else if (Order >= Same)
				{
					const std::size_t Count = Order == FromAbove - 1 ? Code.U16() : Order - std::size_t{Same} + 1;
					Pen.Fill(Code.U8(), Count);
				}
				else
				{
					for (std::size_t Left = std::size_t{Order} + 1; Left > 0; --Left)
					{
						const uint8 Pixel = Code.U8();
						if (Pixel == PixelFromAbove)
						{
							Pen.Repeat(1);
						}
						else
						{
							Pen.Put(Pixel);
						}
					}
				}
			}
		}

		/** One order after a skip: new pixels, pixels from the row above or one pixel many times. False ends the frame. */
		bool Change(uint8 Order, FCode& Code, FPen& Pen)
		{
			constexpr uint8 FromAbove = 0x20;
			constexpr uint8 Same = 0x40;
			constexpr std::size_t CountFollows = 0x3f;
			if (Order >= Same)
			{
				std::size_t Count = Order - std::size_t{Same};
				Count = Count >= CountFollows ? Code.U16() : Count;
				Pen.Fill(Code.U8(), Count);
				return Count != 0;
			}
			if (Order >= FromAbove)
			{
				Pen.Repeat(Order - std::size_t{FromAbove});
				return Order != FromAbove;
			}
			Pen.Copy(Code, Order);
			return Order != 0;
		}

		void DrawChanges(FCode& Code, FPen& Pen)
		{
			constexpr uint8 LongSkip = 0xff;
			constexpr uint8 AnotherFollows = 0x80;
			while (!Code.IsOver())
			{
				const uint8 Skip = Code.U8();
				Pen.Skip(Skip == LongSkip ? LongSkip + Code.U16() : Skip);
				for (bool bGoesOn = true; bGoesOn;)
				{
					const uint8 Order = Code.U8();
					if (!Change(Order & (AnotherFollows - 1), Code, Pen) || Pen.IsOut())
					{
						return;
					}
					bGoesOn = Order >= AnotherFollows;
				}
			}
		}
	}

	void DrawSceneFrame(ESceneFrameCoding Coding, std::span<const uint8> Bytes, std::span<uint8> Screen)
	{
		FCode Code(Bytes);
		FPen Pen(Screen);
		switch (Coding)
		{
		case ESceneFrameCoding::Same:
			break;
		case ESceneFrameCoding::Packed:
			DrawPacked(Code, Pen);
			break;
		case ESceneFrameCoding::Rows:
			DrawRows(Code, Pen);
			break;
		case ESceneFrameCoding::Changes:
			DrawChanges(Code, Pen);
			break;
		}
	}
}
