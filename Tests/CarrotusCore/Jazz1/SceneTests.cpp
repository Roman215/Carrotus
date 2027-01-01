#include "Jazz1/Formats/Font.h"
#include "Jazz1/Formats/Scene.h"
#include "Jazz1/Scene/ScenePlayer.h"
#include "Support/PlayerGames.h"

#include <algorithm>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	FScenePlayer OpenScene(const FGameFolder& Folder, std::string_view Name, bool bMusicPlays = false)
	{
		TResult<FScenePlayer> Scene = FScenePlayer::Open(Folder, Name, bMusicPlays);
		REQUIRE(Scene);
		return std::move(Scene.Value());
	}

	/** Touches a key and lets so many pictures pass; the music asked for in them. */
	std::vector<std::string> Touch(FScenePlayer& Scene, uint16 Key, int32 Pictures)
	{
		std::vector<std::string> Music;
		for (int32 Picture = 0; Picture < Pictures; ++Picture)
		{
			const uint16 Keys = Picture == 0 ? Key : uint16{0};
			Scene.Step({Keys, Keys});
			Music.insert(Music.end(), Scene.Music().begin(), Scene.Music().end());
		}
		return Music;
	}

	void CheckFiles(const FGameFolder& Folder, std::size_t SceneCount)
	{
		const std::vector<std::string> Scenes = Folder.Names(".0sc");
		CHECK(Scenes.size() == SceneCount);
		for (const std::string& Name : Scenes)
		{
			CAPTURE(Name);
			const TResult<FScene> Scene = ReadScene(Folder.Read(Name).Value());
			REQUIRE(Scene);
			for (const std::string& Font : Scene->Fonts)
			{
				CHECK((Font.empty() || Folder.Has(Font + ".0FN")));
			}
		}
		const std::vector<std::string> Fonts = Folder.Names(".0fn");
		CHECK(Fonts.size() == 5);
		for (const std::string& Name : Fonts)
		{
			CAPTURE(Name);
			const TResult<FFont> Font = ReadFont(Folder.Read(Name).Value());
			REQUIRE(Font);
			CHECK(Font->LineHeight >= 10);
			CHECK(std::ranges::count_if(Font->Letters, [](const FPackedPicture& Letter) { return !Letter.IsEmpty(); }) >= 36);
		}
	}
}

TEST_CASE("Every scene and font of Jazz Jackrabbit can be read", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CheckFiles(Folder, 18);
}

TEST_CASE("Every scene and font of Holiday Hare 95 can be read", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
	CheckFiles(Folder, 8);
}

TEST_CASE("A damaged scene or font is refused, wherever it breaks off", "[Jazz1]")
{
	CHECK_FALSE(ReadScene({}));
	CHECK_FALSE(ReadScene(std::vector<uint8>(100, 0)));
	CHECK_FALSE(ReadFont(std::vector<uint8>(5, 0)));

	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const std::vector<uint8> Whole = Folder.Read("ENDLEVEL.0SC").Value();
	for (std::size_t Size = 0; Size < Whole.size(); Size += 97)
	{
		CAPTURE(Size);
		CHECK_FALSE(ReadScene({Whole.begin(), Whole.begin() + static_cast<std::ptrdiff_t>(Size)}));
	}
}

TEST_CASE("A scene is found with and without its ending, and one that never came with the game is not", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CHECK(FScenePlayer::IsThere(Folder, "ENDE1"));
	CHECK(FScenePlayer::IsThere(Folder, "startup.0sc"));
	CHECK_FALSE(FScenePlayer::IsThere(Folder, "DEAD.0SC"));
	CHECK_FALSE(FScenePlayer::IsThere(Folder, ""));
	CHECK_FALSE(FScenePlayer::Open(Folder, "DEAD.0SC", false));
}

TEST_CASE("The scene that asks whether to go on tells what the player said", "[Jazz1]")
{
	constexpr int32 LongEnough = 400;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	for (const uint16 Yes : {SceneKey::Y, SceneKey::Z})
	{
		FScenePlayer Scene = OpenScene(Folder, "CONTINUE.0SC");
		Touch(Scene, SceneKey::Enter, 100);
		CHECK_FALSE(Scene.IsOver());
		Touch(Scene, Yes, LongEnough);
		CHECK(Scene.IsOver());
		CHECK(Scene.HasSaidYes());
	}
	for (const uint16 No : {SceneKey::N, SceneKey::Escape})
	{
		FScenePlayer Scene = OpenScene(Folder, "CONTINUE.0SC");
		Touch(Scene, 0, 100);
		// It goes without a fade, in the very picture the key is touched in.
		Touch(Scene, No, 1);
		CHECK(Scene.IsOver());
		CHECK_FALSE(Scene.HasSaidYes());
	}
}

TEST_CASE("A scene's tune starts where none plays and ends where the scene says so", "[Jazz1]")
{
	constexpr int32 LongEnough = 500;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	FScenePlayer Cleared = OpenScene(Folder, "ENDLEVEL.0SC");
	CHECK(Touch(Cleared, 0, LongEnough) == std::vector<std::string>{"ENDLEVEL.PSM", ""});
	CHECK(Cleared.IsOver());
	CHECK_FALSE(Cleared.DoesMusicPlay());

	FScenePlayer WithMusic = OpenScene(Folder, "ENDLEVEL.0SC", true);
	CHECK(Touch(WithMusic, 0, LongEnough) == std::vector<std::string>{""});

	// The first ending never ends its tune, which goes on in the menu.
	FScenePlayer Ending = OpenScene(Folder, "ENDE1");
	CHECK(Touch(Ending, 0, 100) == std::vector<std::string>{"BONUS.PSM"});
	CHECK(Touch(Ending, SceneKey::Escape, 100).empty());
	CHECK(Ending.IsOver());
	CHECK(Ending.DoesMusicPlay());
}
