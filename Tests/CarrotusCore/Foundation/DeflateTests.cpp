#include "Foundation/Deflate.h"
#include "Foundation/Inflate.h"

#include "Support/XorShift32.h"

#include <catch_amalgamated.hpp>

#include <vector>

using namespace Carrotus;

namespace
{
	void CheckComesBack(const std::vector<uint8>& Bytes)
	{
		const std::vector<uint8> Packed = Deflate(Bytes);
		const TResult<std::vector<uint8>> Unpacked = Inflate(Packed, Bytes.size());
		REQUIRE(Unpacked);
		CHECK(Unpacked.Value() == Bytes);
	}
}

TEST_CASE("What is packed comes back the same", "[Foundation]")
{
	CheckComesBack({});
	CheckComesBack({7});
	CheckComesBack({1, 1});
	std::vector<uint8> All;
	for (int32 Value = 0; Value < 256; ++Value)
	{
		All.push_back(static_cast<uint8>(Value));
	}
	CheckComesBack(All);
	CheckComesBack(std::vector<uint8>(100000, 3));

	// Pieces of what stood before, near and far, between bytes by chance.
	Tests::FXorShift32 Dice{12345};
	std::vector<uint8> Mixed;
	while (Mixed.size() < 200000)
	{
		if (Mixed.size() > 10 && Dice.Next() % 2 == 0)
		{
			const std::size_t Back = 1 + Dice.Next() % std::min<std::size_t>(Mixed.size(), 40000);
			for (std::size_t Left = 1 + Dice.Next() % 400; Left > 0; --Left)
			{
				Mixed.push_back(Mixed[Mixed.size() - Back]);
			}
		}
		else
		{
			Mixed.push_back(static_cast<uint8>(Dice.Next()));
		}
	}
	CheckComesBack(Mixed);
}

TEST_CASE("Packing makes what repeats itself small", "[Foundation]")
{
	std::vector<uint8> Rows;
	for (int32 At = 0; At < 65536; ++At)
	{
		Rows.push_back(static_cast<uint8>(At / 8 % 32));
	}
	CHECK(Deflate(Rows).size() < Rows.size() / 50);
}
