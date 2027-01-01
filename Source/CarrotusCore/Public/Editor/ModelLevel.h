#pragma once

#include "Editor/Drawing.h"
#include "Foundation/Result.h"
#include "Jazz1/Formats/Level.h"
#include "Jazz2/Formats/LevelFile.h"

#include <memory>
#include <variant>

namespace Carrotus
{
	class FGameFolder;
}

namespace Carrotus::Editor
{
	/** The level of a game that another takes after: what that begins with, and is written as the difference to. */
	class FModelLevel
	{
	public:
		using FFirst = std::shared_ptr<const Jazz1::FLevel>;
		using FSecond = std::shared_ptr<const Jazz2::FLevelFile>;

		/** Folder is that of the game Head names a level of. */
		CARROTUSCORE_API static TResult<FModelLevel> Read(const FGameFolder& Folder, const Episodes::FLevelHead& Head);

		/** The level a text tells of. */
		CARROTUSCORE_API FDrawing Draw(const Episodes::FLevelText& Text) const;
		/** The other way: lines of the text that say nothing of a level stay as they are. */
		CARROTUSCORE_API void Write(const FDrawing& Drawing, Episodes::FLevelText& Text) const;

		/** The game's own level. */
		const Episodes::FGameLevel& Model() const { return Head.Model; }
		/** The one of the two that belongs to its game. */
		const std::variant<FFirst, FSecond>& Beginning() const { return Level; }

	private:
		FModelLevel(Episodes::FLevelHead InHead, std::variant<FFirst, FSecond> InLevel) : Head(std::move(InHead)), Level(std::move(InLevel)) {}

		Episodes::FLevelHead Head;
		std::variant<FFirst, FSecond> Level;
	};
}
