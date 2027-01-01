#include "Support/SoundStages.h"

#include <catch_amalgamated.hpp>

#include <array>
#include <vector>

namespace Carrotus::Tests
{
	std::shared_ptr<const Jazz2::FModule> LoadModule(std::span<const uint8> Bytes, const Jazz2::FAmigaTuning& Tuning)
	{
		TResult<Jazz2::FModule> Module = Jazz2::ReadModule(Bytes, Tuning);
		REQUIRE(Module);
		return std::make_shared<const Jazz2::FModule>(std::move(Module.Value()));
	}

	std::shared_ptr<const Jazz2::FModule> LoadSong(const FGameFolder& Folder, std::string_view Name, const Jazz2::FAmigaTuning& Tuning)
	{
		CAPTURE(Name);
		const TResult<std::vector<uint8>> Bytes = Folder.Read(std::string(Name));
		REQUIRE(Bytes);
		return LoadModule(Bytes.Value(), Tuning);
	}

	std::unique_ptr<Jazz2::FSoundStage> BeginStage(std::shared_ptr<const Jazz2::FModule> Song, const Jazz2::FSoundMixing& Mixing)
	{
		std::unique_ptr<Jazz2::FSoundStage> Stage = std::make_unique<Jazz2::FSoundStage>(Mixing);
		Stage->SetSong(std::move(Song));
		Stage->BeginScene();
		return Stage;
	}

	void AddBlocks(FOracleDigest& Digest, Jazz2::FSoundStage& Stage, std::size_t Count)
	{
		std::array<int16, 882> Samples{};
		std::array<uint8, Samples.size() * 2> Bytes{};
		for (std::size_t Block = 0; Block < Count; ++Block)
		{
			Stage.Render(Samples);
			for (std::size_t Index = 0; Index < Samples.size(); ++Index)
			{
				Bytes[Index * 2] = static_cast<uint8>(Samples[Index]);
				Bytes[Index * 2 + 1] = static_cast<uint8>(Samples[Index] >> 8);
			}
			Digest.AddBytes(Bytes);
		}
	}

	std::string SongDigest(std::shared_ptr<const Jazz2::FModule> Song, std::size_t Blocks)
	{
		const std::unique_ptr<Jazz2::FSoundStage> Stage = BeginStage(std::move(Song), AsOriginal);
		FOracleDigest Digest;
		AddBlocks(Digest, *Stage, Blocks);
		return Digest.Hex();
	}
}
