#include "MenuPages.h"
#include "WholePicture.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Falls apart in blocks that trickle down like sand and go dark on their way. */
		class FFallingPicture
		{
		public:
			FFallingPicture(const FColourParts& InPicture, FRandomNumbers& Luck)
				: Picture(InPicture), Seen(InPicture), Across(Picture.Width / Side), Down(Picture.Height / Side)
			{
				Blocks.reserve(static_cast<std::size_t>(Across * Down));
				for (int32 Index = 0; Index < Across * Down; ++Index)
				{
					Blocks.push_back({Index, FullLight + static_cast<int32>(Luck.Next() % FullLight)});
				}
				for (std::vector<uint8>& Plane : Seen.Planes)
				{
					std::ranges::fill(Plane, uint8{0});
				}
			}

			const FColourParts& Step()
			{
				for (int32 Index = 0; Index < Across * Down; ++Index)
				{
					FBlock& Block = Blocks[static_cast<std::size_t>(Index)];
					Block.Wait -= Block.Wait != 0 ? 1 : 0;
					Block.Wait -= Block.Wait > 1 && Block.Wait < FullLight ? 2 : 0;
					if (Index + Across < Across * Down)
					{
						FBlock& Below = Blocks[static_cast<std::size_t>(Index + Across)];
						if (Below.Wait == 0)
						{
							Below = {Block.Shows, Block.Wait + 1};
							Block = {Nothing, 0};
						}
					}
					Draw(Index, Block);
				}
				return Seen;
			}

		private:
			static constexpr int32 Side = 8;
			static constexpr int32 FullLight = 0x20;
			static constexpr int32 Nothing = -1;

			struct FBlock
			{
				/** Which of the picture's blocks has got here. */
				int32 Shows = Nothing;
				/** It falls once this is 0, and is the darker the less is left. */
				int32 Wait = 0;
			};

			std::size_t CornerOf(int32 Index) const { return static_cast<std::size_t>(Index / Across * Side * Picture.Width + Index % Across * Side); }

			void Draw(int32 Index, const FBlock& Block)
			{
				const int32 Light = Block.Shows == Nothing ? 0 : std::min(Block.Wait, FullLight);
				const std::size_t From = Light == 0 ? 0 : CornerOf(Block.Shows);
				const std::size_t To = CornerOf(Index);
				for (std::size_t Part = 0; Part < Seen.Planes.size(); ++Part)
				{
					for (int32 Row = 0; Row < Side; ++Row)
					{
						const std::size_t Line = static_cast<std::size_t>(Row * Picture.Width);
						for (std::size_t Column = 0; Column < static_cast<std::size_t>(Side); ++Column)
						{
							Seen.Planes[Part][To + Line + Column] = static_cast<uint8>(Picture.Planes[Part][From + Line + Column] * Light / FullLight);
						}
					}
				}
			}

			const FColourParts& Picture;
			FColourParts Seen;
			int32 Across;
			int32 Down;
			std::vector<FBlock> Blocks;
		};

		TScript<> LetFall(FMenus& Menus, const FColourParts& Picture, const FColourSet& Own)
		{
			constexpr int32 PictureCount = 64;
			FPictureColours Colours(Own);
			FFallingPicture Falling(Picture, Menus.Stage.Luck);
			for (int32 Shown = 0; Shown < PictureCount; ++Shown)
			{
				Menus.Stage.BeginPlain(Colours);
				PutParts(Menus.Stage.OnPage(), Falling.Step(), (Menus.Stage.Width() - Picture.Width) / 2, 0);
				Menus.Stage.EndPlain();
				co_await FNextStep{};
			}
		}
	}

	TScript<> ShowTitle(FMenus& Menus, bool bOutOfWhite)
	{
		constexpr int32 RisesFor = 31;
		constexpr int32 LightOfShade = 2;
		constexpr int32 StandsFor = 700;
		FMenuStage& Stage = Menus.Stage;
		const TResult<FScreenPicture> Title = ReadPicture(Menus.Files.Data, Menus.Files.Tables.TitlePicture);
		if (!Title)
		{
			co_return;
		}
		FWholePicture Picture(Title.Value());
		for (int32 Shown = 0; Shown < RisesFor; ++Shown)
		{
			Picture.Begin(Stage, bOutOfWhite ? FFrameLight::Most - LightOfShade * Shown : LightOfShade * Shown);
			Stage.EndPlain();
			co_await FNextStep{};
		}
		EMenuKey Key = EMenuKey::None;
		for (int32 Shown = 0; Shown <= StandsFor && Key != EMenuKey::Enter && Key != EMenuKey::Escape; ++Shown)
		{
			Key = Menus.TakeKey();
			Picture.Begin(Stage);
			Stage.EndPlain();
			co_await FNextStep{};
		}
		const FColourParts Last = Picture.FitTo(Stage);
		co_await LetFall(Menus, Last, Title.Value().Colours);
	}
}
