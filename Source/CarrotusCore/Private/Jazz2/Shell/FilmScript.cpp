#include "GameScripts.h"

#include "Jazz2/Formats/ByteReader.h"
#include "Jazz2/Formats/VideoFile.h"
#include "Jazz2/Menus/WholePicture.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FCue
		{
			/** The sound begins with this picture. */
			int32 Picture = 0;
			int32 Sample = 0;
			int32 Volume = 0;
			int32 Pan = 0;
		};

		std::vector<FCue> ReadCues(const FDataLibrary& Data, const std::string& Film)
		{
			std::vector<FCue> Cues;
			if (const TResult<std::vector<uint8>> Bytes = Data.Read("SoundFXList." + Film))
			{
				FByteReader Reader(Bytes.Value());
				for (FCue Cue{Reader.S32()}; Reader.Ok() && Cue.Picture != -1; Cue.Picture = Reader.S32())
				{
					Cue.Sample = Reader.S32();
					Cue.Volume = Reader.S32();
					Cue.Pan = Reader.S32();
					Cues.push_back(Cue);
				}
			}
			return Cues;
		}

		/** Shows one picture after another, each at its time; whether the last one was reached. */
		TScript<bool> ShowPictures(FGameParts& Game, FVideo& Film, std::span<const FCue> Cues, FWholePicture& Picture)
		{
			FMenuStage& Stage = Game.Menus.Stage;
			const int32 Since = Stage.Clock.Milliseconds();
			while (Film.Next())
			{
				for (; !Cues.empty() && Cues.front().Picture < Film.PicturesShown(); Cues = Cues.subspan(1))
				{
					// The original starts each of them twice, which makes them louder.
					Game.Sound.Play(Cues.front().Sample, Cues.front().Volume, Cues.front().Pan);
					Game.Sound.Play(Cues.front().Sample, Cues.front().Volume, Cues.front().Pan);
				}
				const int32 Next = Since + Film.PicturesShown() * Film.MillisecondsPerPicture();
				if (Stage.Clock.Milliseconds() >= Next)
				{
					continue;
				}
				Picture.Set(Film.Width(), Film.Height(), Film.Pixels(), Film.Colours());
				do
				{
					Picture.Begin(Stage);
					Stage.EndPlain();
					co_await FNextStep{};
					if (Game.Menus.Keys.Take() == EMenuKey::Escape)
					{
						co_return false;
					}
				} while (Stage.Clock.Milliseconds() < Next);
			}
			co_return true;
		}
	}

	TScript<bool> PlayFilm(FGameParts& Game, std::string Name)
	{
		constexpr int32 LastStandsFor = FMenuClock::TicksPerSecond;
		const TResult<std::vector<uint8>> Bytes = Game.Files.Folder.Read(Name + ".j2v");
		TResult<FVideo> Film = Bytes ? FVideo::Open(Bytes.Value()) : TResult<FVideo>(Bytes.Error());
		if (!Film)
		{
			co_return true;
		}
		const std::vector<FCue> Cues = ReadCues(Game.Files.Data, Name);
		FWholePicture Picture;
		Game.ShowMenus();
		Game.BeginSound(Name, false);
		const bool bSeen = co_await ShowPictures(Game, Film.Value(), Cues, Picture);
		for (int32 Step = 0; bSeen && Step < LastStandsFor; ++Step)
		{
			Picture.Begin(Game.Menus.Stage);
			Game.Menus.Stage.EndPlain();
			co_await FNextStep{};
		}
		Game.Silence();
		co_return bSeen;
	}
}
