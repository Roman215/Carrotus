#pragma once

#include "Jazz2/Sound/SoundStage.h"
#include "Library/GameFolder.h"
#include "Support/OracleDigest.h"

#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace Carrotus::Tests
{
	inline constexpr Jazz2::FSoundMixing AsOriginal{Jazz2::FSoundMixing::OriginalRate, true};

	std::shared_ptr<const Jazz2::FModule> LoadModule(std::span<const uint8> Bytes, const Jazz2::FAmigaTuning& Tuning = {});
	std::shared_ptr<const Jazz2::FModule> LoadSong(const FGameFolder& Folder, std::string_view Name, const Jazz2::FAmigaTuning& Tuning = {});

	/** A stage that plays a song. It is large, with room for its blocks. */
	std::unique_ptr<Jazz2::FSoundStage> BeginStage(std::shared_ptr<const Jazz2::FModule> Song, const Jazz2::FSoundMixing& Mixing);

	/** So many of the blocks that the original hands to the card in one go: a fiftieth of a second at 22050 frames, left and right in turn. */
	void AddBlocks(FOracleDigest& Digest, Jazz2::FSoundStage& Stage, std::size_t Count);

	/** The digest of a song's first blocks, mixed as the original does. */
	std::string SongDigest(std::shared_ptr<const Jazz2::FModule> Song, std::size_t Blocks);
}
