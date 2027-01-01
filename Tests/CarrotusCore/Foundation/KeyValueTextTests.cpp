#include "Foundation/KeyValueText.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	enum class EShape : uint8
	{
		Round,
		Square,
	};
}

TEST_CASE("A key-value text writes each kind of value as its line and reads it back", "[Foundation]")
{
	FKeyValueWriter Writer("# a header\n");
	Writer.Flag("flag", true);
	Writer.Level("level", 42, 0, 100);
	Writer.Choice("shape", EShape::Square, {"round", "square"});
	Writer.Choice("answer", false, {"no", "yes"});
	Writer.Words("words", {"one", "two", "three"});
	Writer.Words("none", {});
	CHECK(Writer.Text() == "# a header\nflag = true\nlevel = 42\nshape = square\nanswer = no\nwords = one two three\nnone =\n");

	const FKeyValueReader Reader(Writer.Text());
	bool bFlag = false;
	int32 Level = 0;
	EShape Shape = EShape::Round;
	bool bAnswer = true;
	Reader.Flag("flag", bFlag);
	Reader.Level("level", Level, 0, 100);
	Reader.Choice("shape", Shape, {"round", "square"});
	Reader.Choice("answer", bAnswer, {"no", "yes"});
	CHECK(bFlag);
	CHECK(Level == 42);
	CHECK(Shape == EShape::Square);
	CHECK_FALSE(bAnswer);
	CHECK(Reader.Words("words") == std::vector<std::string>{"one", "two", "three"});
	CHECK(Reader.Words("none") == std::vector<std::string>{});
	CHECK_FALSE(Reader.Words("missing").has_value());
}

TEST_CASE("A key-value text passes over what it cannot read and keeps a key's last value", "[Foundation]")
{
	const FKeyValueReader Reader("not a line\n"
		"# flag = true\n"
		"flag = yes\n"
		"  level   =  250  \r\n"
		"shape = triangle\n"
		"number = 12abc\n"
		"twice = first\n"
		"twice = second\n"
		"empty =\n");
	bool bFlag = false;
	int32 Level = 0;
	int32 Number = 7;
	EShape Shape = EShape::Round;
	Reader.Flag("flag", bFlag);
	Reader.Level("level", Level, 0, 100);
	Reader.Level("number", Number, 0, 100);
	Reader.Choice("shape", Shape, {"round", "square"});
	CHECK_FALSE(bFlag);
	CHECK(Level == 100);
	CHECK(Number == 7);
	CHECK(Shape == EShape::Round);
	REQUIRE(Reader.Find("twice") != nullptr);
	CHECK(*Reader.Find("twice") == "second");
	REQUIRE(Reader.Find("empty") != nullptr);
	CHECK(Reader.Find("empty")->empty());
	CHECK(Reader.Find("# flag") == nullptr);
	CHECK(Reader.Find("not a line") == nullptr);
}
