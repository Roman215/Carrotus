#include "PlayerFiles.h"

#include "Shell/KeptLines.h"

#include <algorithm>
#include <sstream>
#include <tuple>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::string_view SecretMark = "secret";

		auto PlaceOf(const FSeenLevel& Level)
		{
			return std::tuple(Level.Episode, Level.World, Level.Level);
		}

		std::vector<FSeenLevel> ReadSeen(const std::optional<std::vector<uint8>>& Bytes)
		{
			std::vector<FSeenLevel> Seen;
			for (const std::string& Line : ReadKeptLines(Bytes))
			{
				std::istringstream Words(Line);
				FSeenLevel Level;
				std::string Mark;
				if (Words >> Level.Episode >> Level.World >> Level.Level)
				{
					Words >> Mark;
					Level.bIsSecret = Mark == SecretMark;
					Seen.push_back(Level);
				}
			}
			std::ranges::sort(Seen, {}, PlaceOf);
			return Seen;
		}
	}

	FPlayerFiles::FPlayerFiles(const FGameFolder& InFolder, IShellHost& InHost, const std::array<std::string, FHighScores::Count>& FirstNames)
		: Scores(FirstHighScores(FirstNames)), Slots(InHost, SaveFile), Folder(InFolder), Host(InHost), Seen(ReadSeen(InHost.Kept(StagesFile)))
	{
		Latest = Seen.empty() ? 0 : Seen.size() - 1;
		if (const std::optional<std::vector<uint8>> File = Read(FHighScores::FileName))
		{
			if (const TResult<FHighScores> Kept = ReadHighScores(*File))
			{
				Scores = Kept.Value();
			}
		}
	}

	std::optional<std::vector<uint8>> FPlayerFiles::Read(std::string_view File) const
	{
		if (std::optional<std::vector<uint8>> Kept = Host.Kept(File))
		{
			return Kept;
		}
		TResult<std::vector<uint8>> Original = Folder.Read(File);
		return Original ? std::optional(std::move(Original.Value())) : std::nullopt;
	}

	bool FPlayerFiles::KeepScores()
	{
		return Host.Keep(FHighScores::FileName, WriteHighScores(Scores));
	}

	std::optional<FSavedName> FPlayerFiles::NameOf(int32 Slot) const
	{
		const std::optional<std::vector<uint8>> File = Read(SaveFile(Slot));
		const TResult<FSavedName> Name = File ? ReadSavedName(*File) : TResult<FSavedName>(FError{});
		return Name ? std::optional(Name.Value()) : std::nullopt;
	}

	std::optional<FSavedGame> FPlayerFiles::Load(int32 Slot) const
	{
		const std::optional<std::vector<uint8>> File = Read(SaveFile(Slot));
		const TResult<FSavedGame> Game = File ? ReadSavedGame(*File) : TResult<FSavedGame>(FError{});
		return Game ? std::optional(Game.Value()) : std::nullopt;
	}

	void FPlayerFiles::KeepSeen(const FSeenLevel& Level)
	{
		const auto Place = std::ranges::lower_bound(Seen, PlaceOf(Level), {}, PlaceOf);
		Latest = static_cast<std::size_t>(Place - Seen.begin());
		if (Place == Seen.end() || PlaceOf(*Place) != PlaceOf(Level))
		{
			Seen.insert(Place, Level);
		}
		else if (Level.bIsSecret && !Place->bIsSecret)
		{
			Place->bIsSecret = true;
		}
		else
		{
			return;
		}
		std::vector<std::string> Lines;
		for (const FSeenLevel& Each : Seen)
		{
			Lines.push_back(std::to_string(Each.Episode) + ' ' + std::to_string(Each.World) + ' ' + std::to_string(Each.Level) + (Each.bIsSecret ? ' ' + std::string(SecretMark) : ""));
		}
		Host.Keep(StagesFile, WriteKeptLines(Lines));
	}

	bool FPlayerFiles::Save(int32 Slot, const FSavedGame& Game)
	{
		return Host.Keep(SaveFile(Slot), WriteSavedGame(Game, Host.Seed()));
	}
}
