#include "GameScripts.h"

#include "Jazz2/Menus/BallScene.h"
#include "Jazz2/Menus/WholePicture.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FCue
		{
			/** After this time of the scene. */
			int32 Time;
			int32 Sample;
			int32 Volume;
			int32 Pan;
		};

		constexpr int32 Left = 0;
		constexpr int32 Right = 0x40;
		constexpr int32 FarRight = 0x80;
		constexpr FCue Cues[] = {{-1, 320, 255, Left}, {-1, 321, 255, Right}, {-1, 320, 30, Left}, {-1, 321, 30, Right}, {-1, 321, 63, FarRight}, {50, 329, 255, Left}, {50, 330, 255, Right},
			{70, 324, 40, Left}, {70, 325, 40, Right}, {261, 331, 255, Left}, {261, 332, 255, Right}, {502, 333, 255, Left}, {502, 334, 255, Right}, {640, 326, 50, Left}, {640, 327, 50, Right},
			{740, 322, 16, Left}, {740, 323, 16, Right}, {833, 328, 255, Left}, {833, 328, 255, Right}};
	}

	TScript<bool> ShowMakersLogo(FGameParts& Game)
	{
		FMenuStage& Stage = Game.Menus.Stage;
		TResult<FBallScene> Scene = FBallScene::Read(Game.Files.Data, Game.Files.Tables);
		if (!Scene)
		{
			co_return true;
		}
		Game.ShowMenus();
		std::optional<FPictureColours> Colours;
		std::span<const FCue> Coming = Cues;
		const int32 Since = Stage.Clock.Milliseconds();
		bool bEscaped = false;
		while (!bEscaped && !Scene.Value().IsOver())
		{
			const int32 Now = (Stage.Clock.Milliseconds() - Since) / FBallScene::MillisecondsPerStep;
			for (; !Coming.empty() && Coming.front().Time < Now; Coming = Coming.subspan(1))
			{
				Game.Sound.Play(Coming.front().Sample, Coming.front().Volume, Coming.front().Pan);
			}
			const FScreenPicture& Picture = Scene.Value().Show(Now, Game.Width, Game.Height, Stage.Luck);
			if (!Colours || Colours->All().front() != Picture.Colours)
			{
				Colours.emplace(Picture.Colours);
			}
			Stage.BeginPlain(*Colours);
			PutPicture(Stage.OnScreen(), Picture);
			Stage.EndPlain();
			co_await FNextStep{};
			bEscaped = Game.Menus.Keys.Take() == EMenuKey::Escape;
		}
		Game.Silence();
		co_return !bEscaped;
	}
}
