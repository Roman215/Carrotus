#include "Jazz1/Formats/SavedGame.h"

#include "Foundation/Crc32.h"
#include "Foundation/LittleEndian.h"
#include "Jazz1/Dice.h"
#include "Jazz1/Formats/PackedFile.h"

#include <algorithm>
#include <charconv>
#include <iterator>
#include <string_view>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 EndOfName = 0x1a;
		constexpr uint16 MostFillerBefore = 2000;
		constexpr uint16 MostFillerBehind = 1000;

		/** The last bytes of a file whose game a guest plays, before the one that tells which. */
		constexpr std::string_view GuestMark = "Carrotus hero";
		/** Those of one that several play, before the number of them and a byte for everybody there could be. */
		constexpr std::string_view PartyMark = "Carrotus party";
		/** What stands between the moment that was kept and its size and checksum, before those marks. */
		constexpr std::string_view MomentMark = "Carrotus moment";
		/** What stands between a name the port has made up and the number of its letters, before all of those. */
		constexpr std::string_view NameMark = "Carrotus name";
		/** What stands between the folders' names of the player's own characters, a line for everybody there could be, and the number of their letters: before that name. */
		constexpr std::string_view OwnMark = "Carrotus own";
		/** The same for the lines that tell the level of an own episode, before those. */
		constexpr std::string_view PlaceMark = "Carrotus episode";
		constexpr std::size_t WordSize = 4;

		/** What stands behind a mark at the end of a file; nothing where the mark is not there. */
		std::span<const uint8> Behind(std::span<const uint8> Bytes, std::string_view Mark, std::size_t Count)
		{
			const bool bHasRoom = Bytes.size() >= Mark.size() + Count;
			const std::span<const uint8> End = bHasRoom ? Bytes.last(Mark.size() + Count) : std::span<const uint8>();
			const bool bIsThere = bHasRoom && std::ranges::equal(End.first(Mark.size()), Mark, {}, {}, [](char Letter) { return static_cast<uint8>(Letter); });
			return bIsThere ? End.last(Count) : std::span<const uint8>();
		}

		EHero HeroOf(uint8 Kept)
		{
			return Kept <= static_cast<uint8>(EHero::SecondJazz) ? static_cast<EHero>(Kept) : EHero::Jazz;
		}

		FParty PartyOf(std::span<const uint8> Bytes)
		{
			FParty Party;
			if (const std::span<const uint8> Guest = Behind(Bytes, GuestMark, 1); !Guest.empty())
			{
				Party.Of(0) = HeroOf(Guest.front());
			}
			else if (const std::span<const uint8> All = Behind(Bytes, PartyMark, 1 + FParty::Most); !All.empty())
			{
				Party.Count = std::clamp<int32>(All.front(), 1, FParty::Most);
				std::ranges::transform(All.subspan(1), Party.Heroes.begin(), HeroOf);
			}
			return Party;
		}

		std::size_t SizeOfParty(std::span<const uint8> Bytes)
		{
			return !Behind(Bytes, GuestMark, 1).empty() ? GuestMark.size() + 1 : !Behind(Bytes, PartyMark, 1 + FParty::Most).empty() ? PartyMark.size() + 1 + FParty::Most : 0;
		}

		/** The moment as it was written, its checksum, and what stands before it. */
		struct FMomentPlace
		{
			std::span<const uint8> Before;
			std::span<const uint8> Bytes;
			uint32 Checksum = 0;
		};

		FMomentPlace PlaceOfMoment(std::span<const uint8> Bytes)
		{
			const std::span<const uint8> BeforeParty = Bytes.first(Bytes.size() - SizeOfParty(Bytes));
			const std::span<const uint8> Words = Behind(BeforeParty, MomentMark, 2 * WordSize);
			const std::span<const uint8> BeforeMark = Words.empty() ? BeforeParty : BeforeParty.first(BeforeParty.size() - MomentMark.size() - Words.size());
			const std::size_t Size = Words.empty() ? 0 : LittleEndian::ReadU32(Words, 0);
			if (Size == 0 || Size > BeforeMark.size())
			{
				return {BeforeMark, {}, 0};
			}
			return {BeforeMark.first(BeforeMark.size() - Size), BeforeMark.last(Size), LittleEndian::ReadU32(Words, WordSize)};
		}

		std::shared_ptr<const FSavedMoment> MomentOf(std::span<const uint8> Bytes)
		{
			const FMomentPlace Place = PlaceOfMoment(Bytes);
			if (Place.Bytes.empty() || Crc32(Place.Bytes) != Place.Checksum)
			{
				return nullptr;
			}
			std::optional<FSavedMoment> Moment = ReadMoment(Place.Bytes);
			return Moment ? std::make_shared<FSavedMoment>(std::move(*Moment)) : nullptr;
		}

		void AppendParty(std::vector<uint8>& Bytes, const FParty& Party)
		{
			if (Party.Count > 1)
			{
				Bytes.insert(Bytes.end(), PartyMark.begin(), PartyMark.end());
				Bytes.push_back(static_cast<uint8>(Party.Count));
				std::ranges::transform(Party.Heroes, std::back_inserter(Bytes), [](EHero Hero) { return static_cast<uint8>(Hero); });
			}
			else if (Party.Of(0) != EHero::Jazz)
			{
				Bytes.insert(Bytes.end(), GuestMark.begin(), GuestMark.end());
				Bytes.push_back(static_cast<uint8>(Party.Of(0)));
			}
		}

		bool IsLetter(char Letter)
		{
			return Letter == ' ' || (Letter >= '0' && Letter <= '9') || (Letter >= 'A' && Letter <= 'Z');
		}

		uint32 ReadSeed(FPackedFile& File)
		{
			std::array<uint8, 4> Bytes{};
			File.Raw(Bytes);
			return LittleEndian::ReadU32(Bytes, 0);
		}

		void Append(std::vector<uint8>& Bytes, uint16 Value)
		{
			Bytes.push_back(static_cast<uint8>(Value));
			Bytes.push_back(static_cast<uint8>(Value >> 8));
		}

		void AppendWord(std::vector<uint8>& Bytes, uint32 Value)
		{
			Append(Bytes, static_cast<uint16>(Value));
			Append(Bytes, static_cast<uint16>(Value >> 16));
		}

		void AppendMoment(std::vector<uint8>& Bytes, const FSavedMoment& Moment)
		{
			const std::vector<uint8> Kept = WriteMoment(Moment);
			Bytes.insert(Bytes.end(), Kept.begin(), Kept.end());
			Bytes.insert(Bytes.end(), MomentMark.begin(), MomentMark.end());
			AppendWord(Bytes, static_cast<uint32>(Kept.size()));
			AppendWord(Bytes, Crc32(Kept));
		}

		void AppendMadeUpName(std::vector<uint8>& Bytes, std::string_view Name)
		{
			const std::string_view Kept = Name.substr(0, 0xff);
			Bytes.insert(Bytes.end(), Kept.begin(), Kept.end());
			Bytes.insert(Bytes.end(), NameMark.begin(), NameMark.end());
			Bytes.push_back(static_cast<uint8>(Kept.size()));
		}

		std::optional<std::string> MadeUpNameOf(std::span<const uint8> Bytes)
		{
			const std::span<const uint8> Before = PlaceOfMoment(Bytes).Before;
			const std::span<const uint8> Size = Behind(Before, NameMark, 1);
			if (Size.empty() || Before.size() < NameMark.size() + 1 + Size.front())
			{
				return std::nullopt;
			}
			const std::span<const uint8> Letters = Before.first(Before.size() - NameMark.size() - 1).last(Size.front());
			std::string Name(Letters.begin(), Letters.end());
			return std::ranges::all_of(Name, IsLetter) ? std::optional(std::move(Name)) : std::nullopt;
		}

		/** What stands before the made-up name, or all where there is none. */
		std::span<const uint8> BeforeName(std::span<const uint8> Before)
		{
			const std::span<const uint8> Size = Behind(Before, NameMark, 1);
			const std::size_t All = Size.empty() ? 0 : NameMark.size() + 1 + Size.front();
			return Before.size() >= All ? Before.first(Before.size() - All) : Before;
		}

		void AppendLines(std::vector<uint8>& Bytes, std::string_view Lines, std::string_view Mark)
		{
			Bytes.insert(Bytes.end(), Lines.begin(), Lines.end());
			Bytes.insert(Bytes.end(), Mark.begin(), Mark.end());
			Append(Bytes, static_cast<uint16>(Lines.size()));
		}

		/** Lines at the end of what is left of a file, which goes with them; none where they are not there. */
		std::vector<std::string> TakeLines(std::span<const uint8>& Left, std::string_view Mark)
		{
			constexpr std::size_t SizeOfSize = 2;
			const std::span<const uint8> Size = Behind(Left, Mark, SizeOfSize);
			const std::size_t Letters = Size.empty() ? 0 : std::size_t{Size[0]} + Size[1] * std::size_t{0x100};
			if (Size.empty() || Left.size() < Mark.size() + SizeOfSize + Letters)
			{
				return {};
			}
			Left = Left.first(Left.size() - Mark.size() - SizeOfSize);
			std::vector<std::string> Lines(1);
			for (const uint8 Letter : Left.last(Letters))
			{
				if (Letter == '\n')
				{
					Lines.emplace_back();
				}
				else
				{
					Lines.back() += static_cast<char>(Letter);
				}
			}
			Left = Left.first(Left.size() - Letters);
			return Lines;
		}

		void AppendPlace(std::vector<uint8>& Bytes, const FSavedPlace& Place)
		{
			if (!Place.Episode.empty())
			{
				AppendLines(Bytes, Place.Episode + '\n' + Place.Level + '\n' + std::to_string(Place.Sum), PlaceMark);
			}
		}

		void AppendOwn(std::vector<uint8>& Bytes, const FParty& Party)
		{
			if (std::ranges::all_of(Party.Own, &std::string::empty))
			{
				return;
			}
			std::string Lines;
			for (const std::string& Each : Party.Own)
			{
				Lines += Each + '\n';
			}
			AppendLines(Bytes, Lines, OwnMark);
		}

		void ReadOwn(std::span<const uint8> Bytes, FSavedGame& Game)
		{
			constexpr std::size_t LinesOfPlace = 3;
			std::span<const uint8> Left = BeforeName(PlaceOfMoment(Bytes).Before);
			const std::vector<std::string> Own = TakeLines(Left, OwnMark);
			std::copy_n(Own.begin(), std::min(Own.size(), Game.Party.Own.size()), Game.Party.Own.begin());
			if (const std::vector<std::string> Place = TakeLines(Left, PlaceMark); Place.size() == LinesOfPlace)
			{
				Game.Place = {Place[0], Place[1], 0};
				std::from_chars(Place[2].data(), Place[2].data() + Place[2].size(), Game.Place.Sum);
			}
		}

		void AppendFiller(std::vector<uint8>& Bytes, FDice& Dice, uint16 Most)
		{
			for (int32 Left = Dice.Roll(Most); Left > 0; --Left)
			{
				Bytes.push_back(static_cast<uint8>(Dice.Roll(0x100)));
			}
		}
	}

	std::string SaveFile(int32 Slot) { return "SAVE." + std::to_string(Slot); }

	TResult<FSavedName> ReadSavedName(std::span<const uint8> Bytes)
	{
		if (Bytes.size() <= FSavedGame::MostLetters || Bytes[FSavedGame::MostLetters] != EndOfName)
		{
			return MakeError("this is no saved game");
		}
		std::string Name(Bytes.begin(), Bytes.begin() + FSavedGame::MostLetters);
		if (!std::ranges::all_of(Name, IsLetter))
		{
			return MakeError("the saved game's name is damaged");
		}
		Name.resize(Name.find_last_not_of(' ') + 1);
		std::optional<std::string> MadeUp = MadeUpNameOf(Bytes);
		return MadeUp ? FSavedName{std::move(*MadeUp), true} : FSavedName{std::move(Name), false};
	}

	TResult<FSavedGame> ReadSavedGame(std::span<const uint8> Bytes)
	{
		TResult<FSavedName> Name = ReadSavedName(Bytes);
		if (!Name)
		{
			return Name.Error();
		}
		FSavedGame Game;
		Game.Name = std::move(Name.Value().Text);
		Game.bNameIsMadeUp = Name.Value().bIsMadeUp;
		FPackedFile File(Bytes, FSavedGame::MostLetters + 1);
		File.Skip(FDice(ReadSeed(File)).Roll(MostFillerBefore));
		FDice Dice(ReadSeed(File));
		const auto Hidden = [&] { return static_cast<int16>(File.U16() ^ Dice.Roll(0x100)); };
		Game.Level = Hidden();
		Game.World = Hidden();
		const int16 Difficulty = Hidden();
		Game.StartColumn = Hidden();
		Game.StartY = Hidden();
		Game.Episode = Hidden();
		Game.Worlds = Hidden();
		Game.BonusStage = Hidden();
		Game.bCheated = File.U16() != 0;
		if (File.HasFailed() || Difficulty < 0 || Difficulty > static_cast<int16>(EDifficulty::Turbo) || Game.World < 0 || Game.Level < 0)
		{
			return MakeError("the saved game is damaged");
		}
		Game.Difficulty = static_cast<EDifficulty>(Difficulty);
		Game.Party = PartyOf(Bytes);
		ReadOwn(Bytes, Game);
		Game.Moment = MomentOf(Bytes);
		return Game;
	}

	std::vector<uint8> WriteSavedGame(const FSavedGame& Game, uint32 Seed)
	{
		std::vector<uint8> Bytes(Game.Name.begin(), Game.Name.end());
		Bytes.resize(FSavedGame::MostLetters, ' ');
		Bytes.push_back(EndOfName);
		FDice Dice(Seed);
		AppendWord(Bytes, Dice.Now());
		AppendFiller(Bytes, Dice, MostFillerBefore);
		AppendWord(Bytes, Dice.Now());
		for (const int16 Value : {Game.Level, Game.World, static_cast<int16>(Game.Difficulty), Game.StartColumn, Game.StartY, Game.Episode,
				 Game.Worlds, Game.BonusStage})
		{
			Append(Bytes, static_cast<uint16>(Value ^ Dice.Roll(0x100)));
		}
		Append(Bytes, Game.bCheated ? 1 : 0);
		AppendFiller(Bytes, Dice, MostFillerBehind);
		AppendPlace(Bytes, Game.Place);
		AppendOwn(Bytes, Game.Party);
		if (Game.bNameIsMadeUp)
		{
			AppendMadeUpName(Bytes, Game.Name);
		}
		if (Game.Moment != nullptr)
		{
			AppendMoment(Bytes, *Game.Moment);
		}
		AppendParty(Bytes, Game.Party);
		return Bytes;
	}
}
