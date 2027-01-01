#include "Jazz1/Scene/ScenePlayer.h"

#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Scene/SceneState.h"

namespace Carrotus::Jazz1
{
	bool FScenePlayer::IsThere(const FGameFolder& Folder, std::string_view Name)
	{
		return Folder.Has(SceneFileName(Name));
	}

	TResult<FScenePlayer> FScenePlayer::Open(const FGameFolder& Folder, std::string_view Name, bool bMusicPlays)
	{
		const std::string FileName = SceneFileName(Name);
		TResult<FScene> Scene = LoadScene(Folder, FileName);
		if (!Scene)
		{
			return Scene.Error();
		}
		auto State = std::make_unique<FState>();
		State->Scene = std::move(Scene.Value());
		State->bMusicPlays = bMusicPlays;
		// At the most a tune ends and another begins in one step.
		State->Music.reserve(2);
		for (std::size_t Number = 0; Number < State->Fonts.size(); ++Number)
		{
			if (State->Scene.Fonts[Number].empty())
			{
				continue;
			}
			TResult<FFont> Font = LoadFont(Folder, State->Scene.Fonts[Number] + ".0FN");
			if (!Font)
			{
				return Font.Error();
			}
			State->Fonts[Number] = std::move(Font.Value());
		}
		return FScenePlayer(std::move(State));
	}

	FScenePlayer::FScenePlayer(std::unique_ptr<FState> InState) : State(std::move(InState)) {}
	FScenePlayer::FScenePlayer(FScenePlayer&&) noexcept = default;
	FScenePlayer& FScenePlayer::operator=(FScenePlayer&&) noexcept = default;
	FScenePlayer::~FScenePlayer() = default;

	void FScenePlayer::Step(const FSceneInput& Input) { State->Step(Input); }
	std::span<const uint8> FScenePlayer::Pixels() const { return State->Screen; }
	bool FScenePlayer::HavePixelsChanged() const { return State->bScreenChanged; }
	std::span<const std::string_view> FScenePlayer::Music() const { return State->Music; }
	bool FScenePlayer::IsOver() const { return State->Phase == FState::EPhase::Over; }
	bool FScenePlayer::HasSaidYes() const { return State->bSaidYes; }
	bool FScenePlayer::DoesMusicPlay() const { return State->bMusicPlays; }

	FColourSet FScenePlayer::Colours() const
	{
		FColourSet Shades = State->Shown;
		for (FColour& Colour : Shades)
		{
			for (uint8& Part : Colour)
			{
				Part = static_cast<uint8>(Part << 2 | Part >> 4);
			}
		}
		return Shades;
	}
}
