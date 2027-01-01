#include "Foundation/WholeFiles.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

TEST_CASE("A file is read as it was written, whatever is in it", "[Foundation]")
{
	const Tests::FScratchFolder Scratch("WholeFiles");
	const std::filesystem::path Path = Scratch.Path / "deeper" / "file.bin";
	std::vector<uint8> Bytes(100'000);
	for (std::size_t Place = 0; Place < Bytes.size(); ++Place)
	{
		// Every byte there is, among them the ends of lines and of text.
		Bytes[Place] = static_cast<uint8>(Place * 7 + Place / 256);
	}
	for (const std::size_t Size : {Bytes.size(), std::size_t{1}, std::size_t{0}})
	{
		CAPTURE(Size);
		REQUIRE_FALSE(ReplaceWholeFile(Path, std::span(Bytes).first(Size)));
		const TResult<std::optional<std::vector<uint8>>> Read = ReadWholeFile(Path);
		REQUIRE(Read);
		REQUIRE(Read.Value());
		const bool bIsSame = std::ranges::equal(*Read.Value(), std::span(Bytes).first(Size));
		CHECK(bIsSame);
	}
}

TEST_CASE("Where no file is there is none, and a folder is no file", "[Foundation]")
{
	const Tests::FScratchFolder Scratch("WholeFilesMissing");
	const TResult<std::optional<std::vector<uint8>>> Missing = ReadWholeFile(Scratch.Path / "nothing");
	REQUIRE(Missing);
	CHECK_FALSE(Missing.Value());
	CHECK_FALSE(ReadWholeFile(Scratch.Path));
	// Whatever letters its name has, there is a reason to read.
	const std::filesystem::path Foreign = Scratch.Path / u8"\u30b8\u30e3\u30ba \u0416";
	std::filesystem::create_directory(Foreign);
	const TResult<std::optional<std::vector<uint8>>> Folder = ReadWholeFile(Foreign);
	REQUIRE_FALSE(Folder);
	CHECK(Folder.Error().Message.find("\xd0\x96") != std::string::npos);
	CHECK(ReplaceWholeFile(Foreign, {}));
}

TEST_CASE("A new file takes a free name and no other's", "[Foundation]")
{
	const Tests::FScratchFolder Scratch("NewFiles");
	Scratch.Write("prepared", "new");
	Scratch.Write("taken", "old");
	const TResult<bool> Refused = PutNewFile(Scratch.Path / "prepared", Scratch.Path / "taken");
	REQUIRE(Refused);
	CHECK_FALSE(*Refused);
	CHECK(Scratch.Read("taken") == "old");
	CHECK(Scratch.Read("prepared") == "new");

	const TResult<bool> Put = PutNewFile(Scratch.Path / "prepared", Scratch.Path / "free");
	REQUIRE(Put);
	CHECK(*Put);
	CHECK(Scratch.Read("free") == "new");
	CHECK_FALSE(Scratch.Read("prepared"));
	CHECK_FALSE(PutNewFile(Scratch.Path / "prepared", Scratch.Path / "another"));
}
