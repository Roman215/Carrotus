#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <filesystem>
#include <optional>
#include <span>
#include <vector>

namespace Carrotus
{
	/** A file's bytes: none when there is no file, an error when it cannot be read. */
	CARROTUSCORE_API TResult<std::optional<std::vector<uint8>>> ReadWholeFile(const std::filesystem::path& Path);

	/**
	 * Bytes written to a file beside Path, then put in its place (its folder made first): a failed write never loses the
	 * file it replaces. Why not, when it could not be.
	 */
	CARROTUSCORE_API std::optional<FError> ReplaceWholeFile(const std::filesystem::path& Path, std::span<const uint8> Bytes);

	/** Gives the finished file Prepared the name Path, on the same drive, if that is free. False where it is taken: both stay as they are. */
	CARROTUSCORE_API TResult<bool> PutNewFile(const std::filesystem::path& Prepared, const std::filesystem::path& Path);
}
