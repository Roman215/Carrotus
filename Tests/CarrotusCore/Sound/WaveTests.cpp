#include "Mods/WordFile.h"
#include "Sound/OtherSong.h"
#include "Sound/Wave.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>

using namespace Carrotus;

namespace
{
	std::string Text(std::span<const uint8> Bytes) { return {Bytes.begin(), Bytes.end()}; }
	std::vector<uint8> BytesOf(std::string_view Text) { return {Text.begin(), Text.end()}; }

	void Add(std::vector<uint8>& To, uint32 Value, std::size_t Size)
	{
		for (std::size_t Byte = 0; Byte < Size; ++Byte)
		{
			To.push_back(static_cast<uint8>(Value >> (8 * Byte)));
		}
	}

	/** A WAV file of a kind of samples, with a chunk nobody knows before them. */
	std::vector<uint8> WaveFile(uint32 Kind, uint32 Sides, uint32 Bits, const std::vector<uint8>& Samples)
	{
		std::vector<uint8> File = BytesOf("RIFF");
		Add(File, static_cast<uint32>(4 + 8 + 16 + 8 + 4 + 8 + Samples.size()), 4);
		std::ranges::copy(std::string_view("WAVEfmt "), std::back_inserter(File));
		Add(File, 16, 4);
		Add(File, Kind, 2);
		Add(File, Sides, 2);
		Add(File, 8000, 4);
		Add(File, 8000 * Sides * Bits / 8, 4);
		Add(File, Sides * Bits / 8, 2);
		Add(File, Bits, 2);
		std::ranges::copy(std::string_view("odd "), std::back_inserter(File));
		Add(File, 3, 4);
		// Chunks begin at even places.
		Add(File, 0, 4);
		std::ranges::copy(std::string_view("data"), std::back_inserter(File));
		Add(File, static_cast<uint32>(Samples.size()), 4);
		std::ranges::copy(Samples, std::back_inserter(File));
		return File;
	}

	std::vector<uint8> Floats(std::initializer_list<float> Values)
	{
		std::vector<uint8> Bytes(Values.size() * sizeof(float));
		std::memcpy(Bytes.data(), Values.begin(), Bytes.size());
		return Bytes;
	}
}

TEST_CASE("A sound is the same after it was a WAV file, its loop too", "[Mods][Sound]")
{
	Sound::FWave Wave;
	Wave.Rate = 11025;
	Wave.Sides = 2;
	Wave.Values = {1, -1, 300, -300, 32767, -32768, 0, 5};
	const TResult<Sound::FWave> Plain = Sound::ReadWave(Sound::WriteWave(Wave));
	REQUIRE(Plain);
	CHECK(Plain->Rate == 11025);
	CHECK(Plain->Sides == 2);
	CHECK(Plain->Values == Wave.Values);
	CHECK_FALSE(Plain->Loop);

	Wave.Loop = {1, 3};
	const TResult<Sound::FWave> Looped = Sound::ReadWave(Sound::WriteWave(Wave));
	REQUIRE(Looped);
	REQUIRE(Looped->Loop);
	CHECK(Looped->Loop->Start == 1);
	CHECK(Looped->Loop->End == 3);
	CHECK(Sound::InOneSide(Looped.Value()).Values == std::vector<int16>{0, 0, 0, 2});
}

TEST_CASE("WAV files of other kinds of samples are read, and what is none is told", "[Mods][Sound]")
{
	const auto ValuesOf = [](const std::vector<uint8>& File) {
		const TResult<Sound::FWave> Wave = Sound::ReadWave(File);
		REQUIRE(Wave);
		CHECK(Wave->Rate == 8000);
		return Wave->Values;
	};
	CHECK(ValuesOf(WaveFile(1, 1, 8, {0x80, 0xff, 0x00, 0x81})) == std::vector<int16>{0, 0x7f00, -0x8000, 0x100});
	CHECK(ValuesOf(WaveFile(1, 1, 24, {0x00, 0x34, 0x12, 0xff, 0x00, 0x80})) == std::vector<int16>{0x1234, -0x8000});
	CHECK(ValuesOf(WaveFile(1, 1, 32, {0, 0, 0x34, 0x12})) == std::vector<int16>{0x1234});
	const std::vector<int16> Whole = ValuesOf(WaveFile(3, 1, 32, Floats({0.0f, 0.5f, -1.0f, 3.0f})));
	REQUIRE(Whole.size() == 4);
	CHECK(Whole[0] == 0);
	CHECK(std::abs(Whole[1] - 16384) <= 1);
	CHECK(Whole[2] <= -32767);
	CHECK(Whole[3] == 32767);

	CHECK_FALSE(Sound::ReadWave({}));
	CHECK_FALSE(Sound::ReadWave(BytesOf("RIFF")));
	CHECK_FALSE(Sound::ReadWave(WaveFile(0x55, 1, 16, {1, 2, 3, 4})));
	std::vector<uint8> Short = WaveFile(1, 1, 16, {1, 2, 3, 4});
	for (std::size_t Size = 0; Size < Short.size(); ++Size)
	{
		// A file cut off anywhere is read as far as it goes, or not at all.
		(void)Sound::ReadWave(std::span(Short).first(Size));
	}
}

TEST_CASE("A recorded song is heard as it is, at any rate, and goes on from the start of its loop", "[Mods][Sound]")
{
	Sound::FWave Wave;
	Wave.Rate = 48000;
	Wave.Sides = 2;
	for (int32 Frame = 0; Frame < 4800; ++Frame)
	{
		const double Angle = 2.0 * std::numbers::pi * Frame / 100.0;
		Wave.Values.push_back(static_cast<int16>(std::lround(std::sin(Angle) * 10000.0)));
		Wave.Values.push_back(static_cast<int16>(std::lround(std::cos(Angle) * 5000.0)));
	}
	const std::shared_ptr<const Sound::IOtherSong> Song = Sound::SongOf(Wave);
	std::vector<int16> Out(Wave.Values.size() * 2);
	const std::unique_ptr<Sound::ISongPlay> Play = Song->Play(48000, true);
	Play->Next(Out);
	for (std::size_t At = 0; At < Out.size(); ++At)
	{
		REQUIRE(std::abs(Out[At] - Wave.Values[At % Wave.Values.size()]) <= 1);
	}

	// Half as fast a clock takes every other value of the same sound.
	const std::unique_ptr<Sound::ISongPlay> Slow = Song->Play(24000, true);
	std::vector<int16> Half(400);
	Slow->Next(Half);
	for (std::size_t Frame = 0; Frame < Half.size() / 2; ++Frame)
	{
		CHECK(std::abs(Half[Frame * 2] - Wave.Values[Frame * 4]) <= 2);
	}

	// What is played but once is followed by silence.
	const std::unique_ptr<Sound::ISongPlay> Once = Song->Play(48000, false);
	Once->Next(Out);
	CHECK(std::abs(Out[2] - Wave.Values[2]) <= 1);
	CHECK(std::ranges::all_of(std::span(Out).subspan(Wave.Values.size() + 8), [](int16 Value) { return Value == 0; }));
}

TEST_CASE("Words are the same after they were a file, whatever is in them", "[Mods]")
{
	std::string Odd;
	for (int32 Letter = 0; Letter < 256; ++Letter)
	{
		Odd += static_cast<char>(Letter);
	}
	std::string Plain = "He said \"no\" = 5 # not at all \\ ";
	std::string Empty;
	const std::vector<Mods::FNamedWord> Words{{"odd", &Odd}, {"plain.01", &Plain}, {"empty", &Empty}};
	const std::vector<uint8> File = Mods::WriteWords("# words\n", Words);
	const std::string OddBefore = Odd, PlainBefore = Plain;
	Odd = Plain = Empty = "?";
	Mods::ReadWords(File, Words);
	CHECK(Odd == OddBefore);
	CHECK(Plain == PlainBefore);
	CHECK(Empty.empty());

	// Written by hand: without quotation marks, with a mark before the text, and with letters the games lack.
	Mods::ReadWords(BytesOf("\xef\xbb\xbfplain.01 = Caf\xc3\xa9 \xe2\x82\xac \xe4\xb8\xad\nodd=\"a\\nb\"\n"), Words);
	CHECK(Plain == "Caf\xe9 \x80 ?");
	CHECK(Odd == "a\nb");
	CHECK(Empty.empty());
}

TEST_CASE("Of a file of words only the lines that are otherwise are shared", "[Mods]")
{
	const std::vector<uint8> Game = BytesOf("# words\none = \"One\"\ntwo = \"Two\"\nthree = \"Three\"\n");
	CHECK(Mods::LinesOtherwise(Game, Game).empty());
	CHECK(Text(Mods::LinesOtherwise(Game, BytesOf("# mine\r\ntwo = Two\r\nthree = \"Four\"\r\nfive = \"Five\""))) == "three = \"Four\"\nfive = \"Five\"\n");
}
