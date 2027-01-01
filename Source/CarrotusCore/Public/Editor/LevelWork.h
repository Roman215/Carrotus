#pragma once

#include "Editor/Drawing.h"

#include <variant>
#include <vector>

namespace Carrotus::Editor
{
	/** A level being worked on, with the way back through all that was done to it. */
	class FLevelWork
	{
	public:
		CARROTUSCORE_API explicit FLevelWork(FDrawing InDrawing);

		const FDrawing& Drawing() const { return Now; }

		/** What is done from here to Close is one step, such as all that a brush paints until it is lifted. Steps within a step are part of it. */
		void Open() { ++Opened; }
		CARROTUSCORE_API void Close();

		/** Places outside a layer change nothing. */
		CARROTUSCORE_API void SetTile(std::size_t Layer, FCell At, uint32 Tile);
		CARROTUSCORE_API void SetThing(FCell At, uint32 Thing);
		CARROTUSCORE_API void SetSettings(FLevelSettings Settings);
		CARROTUSCORE_API void Resize(std::size_t Layer, int32 Width, int32 Height);
		/** Says where a thing is from that the level has not had so far. It is no step: nothing is changed by it. */
		CARROTUSCORE_API void SetSource(uint32 Thing, const Episodes::FThingSource& Source);
		/** Whether a thing of the kind is somewhere in the level, or was, so that a way back or forth can lead to it. */
		CARROTUSCORE_API bool HasHad(uint32 Thing) const;

		bool CanUndo() const { return Done > 0; }
		bool CanRedo() const { return Done < Steps.size(); }
		CARROTUSCORE_API void Undo();
		CARROTUSCORE_API void Redo();

		/** Whether it is otherwise than when it was kept last. */
		bool IsChanged() const { return Kept != Done; }
		void SetKept() { Kept = Done; }
		/** Another number whenever anything is otherwise. */
		uint32 Version() const { return Versions; }

	private:
		struct FCellChange
		{
			static constexpr int32 Things = -1;

			int32 Layer = Things;
			std::size_t Place = 0;
			uint32 Was = 0;
			uint32 Is = 0;
		};
		struct FSettingsChange
		{
			FLevelSettings Was;
			FLevelSettings Is;
		};
		/** A layer that became larger or smaller, with the things in it where it is the one of play. */
		struct FLayerChange
		{
			std::size_t Layer = 0;
			FTileLayer Was;
			FTileLayer Is;
			std::vector<uint32> ThingsWere;
			std::vector<uint32> ThingsAre;
		};
		/** In the order they were made. */
		using FChange = std::variant<FCellChange, FSettingsChange, FLayerChange>;
		using FStep = std::vector<FChange>;

		void Add(FChange Change);
		void Apply(const FChange& Change, bool bBack);

		FDrawing Now;
		std::vector<FStep> Steps;
		/** The step that is being made. */
		FStep Current;
		int32 Opened = 0;
		std::size_t Done = 0;
		static constexpr std::size_t Never = static_cast<std::size_t>(-1);
		std::size_t Kept = 0;
		uint32 Versions = 1;
	};
}
