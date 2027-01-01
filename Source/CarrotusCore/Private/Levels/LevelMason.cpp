#include "Levels/LevelMason.h"

#include <algorithm>
#include <tuple>

namespace Carrotus
{
	FLevelMason::FLevelMason(const FLevelLook& Look) : Uses(Look.Blocks.size()), UnderFloor(Look.Blocks.size()), IsStone(Look.Blocks.size())
	{
		for (std::size_t Side = 0; Side < NoGround.size(); ++Side)
		{
			NoGround[Side].resize(Look.Blocks.size());
			Met[Side].resize(Look.Blocks.size());
		}
		for (std::size_t Place = 0; Place < Look.BlockAt.size(); ++Place)
		{
			if (Look.Empty.Has(Place))
			{
				continue;
			}
			const std::size_t Block = Look.BlockAt[Place];
			++Uses[Block];
			const std::array<std::size_t, 4> Sides = Look.Grid.SidesOf(Place);
			for (std::size_t Side = 0; Side < Sides.size(); ++Side)
			{
				if (Sides[Side] == FTileGrid::NoPlace)
				{
					continue;
				}
				const FBlockLook& Next = Look.At(Sides[Side]);
				NoGround[Side][Block] += Next.bIsGround ? 0 : 1;
				UnderFloor[Block] += Side == ESide::Above && !(Next.bIsWhole && Next.bIsFilled) ? 1 : 0;
				if (!Look.Empty.Has(Sides[Side]))
				{
					std::vector<FMet>& There = Met[Side][Block];
					const auto Found = std::ranges::find(There, Look.BlockAt[Sides[Side]], &FMet::Block);
					if (Found != There.end())
					{
						++Found->Times;
					}
					else
					{
						There.push_back({Look.BlockAt[Sides[Side]], 1});
					}
				}
			}
		}
		PickStones(Look);
	}

	void FLevelMason::PickStones(const FLevelLook& Look)
	{
		constexpr uint32 FewestUses = 4;
		std::vector<std::size_t> Stones;
		std::vector<std::size_t> Inner;
		uint32 AllUses = 0;
		uint32 InnerUses = 0;
		for (std::size_t Block = 0; Block < Look.Blocks.size(); ++Block)
		{
			const FBlockLook& Its = Look.Blocks[Block];
			if (!Its.bCanBuild || !Its.bIsWhole || !Its.bIsFilled || Uses[Block] < FewestUses)
			{
				continue;
			}
			Stones.push_back(Block);
			AllUses += Uses[Block];
			if (!GoesUnderFloor(Block) && !IsFace(Block, ESide::Left) && !IsFace(Block, ESide::Right) && !IsFace(Block, ESide::Above) && !IsFace(Block, ESide::Below))
			{
				Inner.push_back(Block);
				InnerUses += Uses[Block];
			}
		}
		// Faces and what goes with them are for where a wall ends, unless a level's walls are too thin to have much else.
		const std::vector<std::size_t>& Chosen = InnerUses * 2 > AllUses ? Inner : Stones;
		bHasStones = !Chosen.empty();
		for (const std::size_t Stone : Chosen)
		{
			IsStone[Stone] = true;
		}
		if (bHasStones)
		{
			CommonestStone = static_cast<int32>(*std::ranges::max_element(Chosen, {}, [this](std::size_t Stone) { return Uses[Stone]; }));
		}
	}

	int32 FLevelMason::Choose(const FBlocksBeside& Beside) const
	{
		struct FFit
		{
			uint16 Block = 0;
			int32 Sides = 0;
			/** How often the rarest of the pairs is met. */
			uint32 Rarest = 0;
		};
		std::vector<FFit> Fits;
		for (std::size_t Side = 0; Side < Beside.size(); ++Side)
		{
			if (Beside[Side] == UnknownBlock)
			{
				continue;
			}
			for (const FMet& Known : Met[OtherSideOf(Side)][static_cast<std::size_t>(Beside[Side])])
			{
				if (!IsStone[Known.Block])
				{
					continue;
				}
				if (const auto Found = std::ranges::find(Fits, Known.Block, &FFit::Block); Found != Fits.end())
				{
					++Found->Sides;
					Found->Rarest = std::min(Found->Rarest, Known.Times);
				}
				else
				{
					Fits.push_back({Known.Block, 1, Known.Times});
				}
			}
		}
		// The most sides that fit, then the pair met most often, then the commonest block.
		const auto Rank = [this](const FFit& Fit) { return std::tuple(Fit.Sides, Fit.Rarest, Uses[Fit.Block], -int32{Fit.Block}); };
		const auto Best = std::ranges::max_element(Fits, {}, Rank);
		return Best == Fits.end() ? CommonestStone : Best->Block;
	}

	int32 FLevelMason::Fitting(int32 Block, const FBlocksBeside& Beside) const
	{
		int32 Sides = 0;
		for (std::size_t Side = 0; Side < Beside.size(); ++Side)
		{
			if (Beside[Side] != UnknownBlock)
			{
				const std::vector<FMet>& There = Met[OtherSideOf(Side)][static_cast<std::size_t>(Beside[Side])];
				Sides += std::ranges::find(There, static_cast<uint16>(Block), &FMet::Block) == There.end() ? 0 : 1;
			}
		}
		return Sides;
	}
}
