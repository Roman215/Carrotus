#pragma once

#include "Foundation/Colour.h"
#include "Mods/Characters.h"
#include "Support/Jazz1Game.h"
#include "Support/Jazz2Game.h"
#include "Support/ScratchFolder.h"

#include <span>
#include <string>
#include <vector>

namespace Carrotus::Tests
{
	/** Far from any of a game's colours. */
	inline constexpr FColour Pink{252, 36, 224};
	/** Also where the first game shows it, whose screen knows fewer shades and is some short of them after a fade. */
	bool IsPink(const FColour& Colour);
	bool HasPink(const FColourSet& Colours);

	std::string TextOf(const std::vector<uint8>& Bytes);

	/** Somebody of the player's own, whose name is that of their folder. */
	void WriteCharacter(const FScratchFolder& Files, const std::string& Key, Mods::EPlaysLike Base);
	/** All that they have of a set's pictures in the second game, or some of its animations, every pixel pink. */
	void WritePink(const FScratchFolder& Files, const FJazz2Game& Game, const std::string& Key, int32 Set, std::span<const int32> Only = {});
	/** The same of the first game: every sprite that its worlds share, the panel with the face, and himself in the bonus stages. */
	void WritePink(const FScratchFolder& Files, const FJazz1Game& Game, const std::string& Key);
	/** Nothing is heard where Jazz makes this sound of the first game's. */
	void WriteSilence(const FScratchFolder& Files, const std::string& Key, std::string_view Sound);
}
