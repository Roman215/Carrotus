#include "Jazz1/Formats/Scene.h"

#include "Jazz1/Formats/SceneAnimation.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		using namespace SceneOrder;

		/** The byte each thing a page says begins with. */
		namespace Mark
		{
			constexpr uint8 End = 0x45;
			constexpr uint8 Colours = 0x50;
			constexpr uint8 Picture = 0x4c;
			constexpr uint8 Window = 0x57;
			constexpr uint8 Darken = 0xb1;
			constexpr uint8 GoTo = 0x47;
			constexpr uint8 LoadFont = 0x58;
			constexpr uint8 Font = 0x46;
			constexpr uint8 Tint = 0x41;
			constexpr uint8 Shadow = 0xdb;
			constexpr uint8 Spacing = 0x5f;
			constexpr uint8 Alignment = 0x4a;
			constexpr uint8 Text = 0x40;
			constexpr uint8 TextWithNumbers = 0x5e;
			constexpr uint8 Animation = 0xa6;
			constexpr uint8 StartAnimation = 0xa7;
			constexpr uint8 Change = 0x3f;
			constexpr uint8 Music = 0x2a;
			constexpr uint8 EndMusic = 0x2d;
			constexpr uint8 Time = 0x5d;
			constexpr uint8 Ask = 0x23;
			constexpr uint8 LastPage = 0x51;
			/** Means nothing to the program. */
			constexpr uint8 Unused = 0x3e;
		}

		uint32 U32(FPackedFile& File)
		{
			const uint32 Low = File.U16();
			return Low | static_cast<uint32>(File.U16()) << 16;
		}

		std::vector<uint8> Letters(FPackedFile& File)
		{
			std::vector<uint8> Read(File.U8());
			File.Raw(Read);
			return Read;
		}

		std::string Name(FPackedFile& File)
		{
			const std::vector<uint8> Read = Letters(File);
			return std::string(Read.begin(), Read.end());
		}

		class FSceneReader
		{
		public:
			explicit FSceneReader(std::vector<uint8> Bytes) { Scene.Bytes = std::move(Bytes); }

			TResult<FScene> Read()
			{
				constexpr std::size_t SignatureSize = 0x13;

				FPackedFile Head(Scene.Bytes, SignatureSize);
				const uint32 Table = U32(Head);
				const std::size_t PageCount = Head.U16();
				FPackedFile Places(Scene.Bytes, Table);
				// The count leaves out the first one.
				for (std::size_t Left = std::size_t{Places.U16()} + 1; Left > 0 && !Places.HasFailed(); --Left)
				{
					Parts.push_back(U32(Places));
				}
				Scene.Pictures.resize(Parts.size());
				Scene.Animations.resize(Parts.size());
				bIsDamaged = Places.HasFailed() || PageCount == 0;
				for (std::size_t Number = 0; Number < PageCount && !bIsDamaged; ++Number)
				{
					FPackedFile File(Scene.Bytes, U32(Head));
					ReadPage(File);
				}
				if (bIsDamaged || Head.HasFailed())
				{
					return MakeError("the scene is damaged");
				}
				return std::move(Scene);
			}

		private:
			void ReadPage(FPackedFile& File)
			{
				FScenePage& Page = Scene.Pages.emplace_back();
				for (uint8 Mark = File.U8(); Mark != Mark::End && !bIsDamaged; Mark = File.U8())
				{
					if (!ReadDrawing(Mark, File, Page) && !ReadText(Mark, File, Page) && !ReadCourse(Mark, File, Page))
					{
						bIsDamaged = true;
					}
					bIsDamaged = bIsDamaged || File.HasFailed();
				}
			}

			/** The place in the file of a part that pages share; the file's end where there is none. */
			std::size_t Part(std::size_t Number) const { return Number < Parts.size() ? Parts[Number] : Scene.Bytes.size(); }

			bool ReadDrawing(uint8 Mark, FPackedFile& File, FScenePage& Page)
			{
				switch (Mark)
				{
				case Mark::Colours:
				{
					// The page's own number stands before that of the colours.
					File.Skip(sizeof(uint16));
					FPackedFile Colours(Scene.Bytes, Part(File.U16()));
					std::array<uint8, sizeof(FColourSet)> Shades{};
					Colours.Packed(Shades);
					bIsDamaged = Colours.HasFailed();
					for (std::size_t Index = 0; Index < Shades.size(); ++Index)
					{
						Page.Colours[Index / 3][Index % 3] = Shades[Index];
					}
					return true;
				}
				case Mark::Picture:
				{
					FDrawPicture Order;
					Order.X = File.S16();
					Order.Y = File.S16();
					Order.Picture = File.U16();
					Page.Orders.push_back(Order);
					return NeedPicture(Order.Picture);
				}
				case Mark::Darken:
					Page.Orders.push_back(FDarken{File.U16()});
					return true;
				case Mark::Animation:
				{
					// First which of eight it is, and where it stands: there is only one, and it fills the screen.
					constexpr std::size_t BeforeSpeed = 5;
					File.Skip(BeforeSpeed);
					const uint8 FramesASecond = File.U8();
					const uint16 Number = File.U16();
					Page.Orders.push_back(FDrawFirstFrame{Number});
					Page.Animation = Number;
					Page.FrameWait = static_cast<uint16>(FramesASecond > 0 ? 70 / FramesASecond : 0);
					return FramesASecond > 0 && NeedAnimation(Number);
				}
				default:
					return false;
				}
			}

			bool ReadText(uint8 Mark, FPackedFile& File, FScenePage& Page)
			{
				switch (Mark)
				{
				case Mark::Window:
				{
					FSetWindow Order;
					Order.Left = File.S16();
					Order.Top = File.S16();
					Order.Right = File.S16();
					Order.Bottom = File.S16();
					Page.Orders.push_back(Order);
					return true;
				}
				case Mark::GoTo:
				{
					FGoTo Order;
					Order.X = File.S16();
					Order.Y = File.S16();
					Page.Orders.push_back(Order);
					return true;
				}
				case Mark::LoadFont:
					return NameFont(File);
				case Mark::Font:
				{
					const uint16 Font = File.U16();
					Page.Orders.push_back(FSetFont{Font});
					return Font < FScene::FontCount;
				}
				case Mark::Tint:
					Page.Orders.push_back(FSetTint{File.U16()});
					return true;
				case Mark::Shadow:
				{
					const bool bIsOn = File.U8() != 0;
					Page.Orders.push_back(FSetShadow{bIsOn, File.U8()});
					return true;
				}
				case Mark::Spacing:
					Page.Orders.push_back(FSetSpacing{File.S16()});
					return true;
				case Mark::Alignment:
				{
					const uint8 Alignment = File.U8();
					Page.Orders.push_back(FAlign{static_cast<EAlignment>(Alignment)});
					return Alignment <= static_cast<uint8>(EAlignment::Centre);
				}
				case Mark::Text:
				case Mark::TextWithNumbers:
					Page.Orders.push_back(FWrite{Letters(File)});
					return true;
				default:
					return false;
				}
			}

			/** How the page goes on, and what is heard with it. */
			bool ReadCourse(uint8 Mark, FPackedFile& File, FScenePage& Page)
			{
				switch (Mark)
				{
				case Mark::Change:
					return ReadChange(File.U8(), Page);
				case Mark::Music:
					Page.Music = Name(File);
					return true;
				case Mark::EndMusic:
					Page.bEndsMusic = true;
					return true;
				case Mark::Time:
					Page.Seconds = File.U8();
					Page.bKeysTurn = File.U8() != 0;
					return true;
				case Mark::StartAnimation:
					File.Skip(1);
					return Page.Animation != FScenePage::None;
				case Mark::Ask:
					Page.bAsks = true;
					return true;
				case Mark::LastPage:
					Page.bIsLast = true;
					return true;
				case Mark::Unused:
					return true;
				default:
					return false;
				}
			}

			static bool ReadChange(uint8 Number, FScenePage& Page)
			{
				switch (Number)
				{
				case 0:
					Page.Change = EScenePageChange::Fade;
					return true;
				case 2:
					Page.Change = EScenePageChange::Circle;
					return true;
				case 4:
					Page.Change = EScenePageChange::Cut;
					return true;
				default:
					return false;
				}
			}

			bool NameFont(FPackedFile& File)
			{
				const std::size_t Number = File.U16();
				std::string Named = Name(File);
				if (Number >= FScene::FontCount)
				{
					return false;
				}
				// A place that has its font keeps it: some of the scenes name a second one in vain.
				if (Scene.Fonts[Number].empty())
				{
					Scene.Fonts[Number] = std::move(Named);
				}
				return true;
			}

			bool NeedPicture(std::size_t Number)
			{
				if (Number >= Parts.size())
				{
					return false;
				}
				if (Scene.Pictures[Number].IsEmpty())
				{
					FPackedFile File(Scene.Bytes, Part(Number));
					Scene.Pictures[Number] = ReadPackedPicture(File);
				}
				return !Scene.Pictures[Number].IsEmpty();
			}

			bool NeedAnimation(std::size_t Number)
			{
				if (Number >= Parts.size())
				{
					return false;
				}
				if (Scene.Animations[Number].Frames.empty())
				{
					Scene.Animations[Number] = ReadSceneAnimation(Scene.Bytes, Part(Number));
				}
				return !Scene.Animations[Number].Frames.empty();
			}

			FScene Scene;
			/** Where the pictures, animations and colours lie. */
			std::vector<uint32> Parts;
			bool bIsDamaged = false;
		};
	}

	std::string SceneFileName(std::string_view Name)
	{
		std::string File(Name);
		if (Name.find('.') == std::string_view::npos)
		{
			File += ".0SC";
		}
		return File;
	}

	TResult<FScene> ReadScene(std::vector<uint8> Bytes)
	{
		return FSceneReader(std::move(Bytes)).Read();
	}
}
