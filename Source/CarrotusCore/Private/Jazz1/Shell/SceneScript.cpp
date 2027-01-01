#include "Scripts.h"

namespace Carrotus::Jazz1
{
	TScript<bool> ShowScene(FShellParts& Shell, std::string Name)
	{
		if (!FScenePlayer::IsThere(Shell.Folder, Name))
		{
			co_return false;
		}
		TResult<FScenePlayer> Opened = FScenePlayer::Open(Shell.Folder, Name, Shell.bMusicPlays);
		if (!Opened)
		{
			co_await Shell.Fail(Opened.Error());
		}
		Shell.Scene.emplace(std::move(Opened.Value()));
		Shell.Shown = EShown::Scene;
		// The key that led here is none of the scene's.
		FSceneInput Input;
		do
		{
			Shell.Scene->Step(Input);
			for (const std::string_view Tune : Shell.Scene->Music())
			{
				Tune.empty() ? Shell.EndMusic() : Shell.StartSong(Tune);
			}
			co_await FNextStep{};
			Input = Shell.Input.ForScenes();
		} while (!Shell.Scene->IsOver());
		Shell.bMusicPlays = Shell.Scene->DoesMusicPlay();
		co_return Shell.Scene->HasSaidYes();
	}
}
