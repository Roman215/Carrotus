#pragma once

#include <cstddef>
#include <string>

namespace Carrotus::Jazz1
{
	/** The name on files of a sprite that all worlds share: "sprites/shared/001-walks-right". */
	std::string NameOfShared(std::size_t Number);
	/** Whether one shows Jazz, or what every level has of him: his board, his face. */
	bool ShowsJazz(std::size_t Shared);

	/** Of a picture in the bonus stages: "bonus/sprites/000-runs". Jazz's come first. */
	std::string NameOfStagePicture(std::size_t Number);
	inline constexpr std::size_t StagePicturesOfJazz = 0x2e;
}
