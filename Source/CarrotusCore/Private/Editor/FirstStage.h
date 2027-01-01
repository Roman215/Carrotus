#pragma once

#include "Editor/Kit.h"
#include "Jazz1/Play/Play.h"

#include <memory>

namespace Carrotus::Jazz1
{
	class FPlayPicture;
	struct FPlayArt;
}

namespace Carrotus::Editor
{
	/** An empty level of the first game in which one thing after another stands before a player, to be looked at. */
	class FFirstStage
	{
	public:
		/** The world is emptied, and outlives the stage as the tables do. */
		FFirstStage(const Jazz1::FProgramTables& InTables, Jazz1::FPlayWorld& InWorld, const Jazz1::FPlayArt& Art);
		~FFirstStage();
		FFirstStage(const FFirstStage&) = delete;
		FFirstStage& operator=(const FFirstStage&) = delete;

		FKitPicture Look(uint32 Thing);
		/** What the pictures' numbers stand for. */
		const FColourSet& Colours() const;

	private:
		const Jazz1::FProgramTables& Tables;
		Jazz1::FPlayWorld& World;
		std::unique_ptr<Jazz1::FPlayPicture> Picture;
		std::unique_ptr<Jazz1::FPlayState> State = std::make_unique<Jazz1::FPlayState>();
		std::unique_ptr<Jazz1::FPlayOutput> Output = std::make_unique<Jazz1::FPlayOutput>();
	};
}
