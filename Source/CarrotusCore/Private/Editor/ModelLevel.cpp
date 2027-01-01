#include "Editor/ModelLevel.h"

#include "Episodes/FirstLevel.h"
#include "Episodes/LevelBuild.h"
#include "Episodes/SecondLevel.h"

namespace Carrotus::Editor
{
	namespace
	{
		/** Where a level of the first game has something from others, and what. */
		Episodes::FBroughtCells BroughtOf(const FDrawing& Drawing)
		{
			Episodes::FBroughtCells Cells;
			for (std::size_t Place = 0; Place < Drawing.Things.size(); ++Place)
			{
				if (const uint32 Thing = Drawing.Things[Place]; Thing >= Episodes::FirstBroughtThing)
				{
					Cells.emplace(Place, Thing);
				}
			}
			return Cells;
		}

		/** Without those of things that are nowhere in it. */
		Episodes::FThingSources SourcesOf(const FDrawing& Drawing, EGame Game)
		{
			Episodes::FThingSources Used;
			for (const uint32 Thing : Drawing.Things)
			{
				const std::optional<uint32> Number = Episodes::SourceIn(Thing, Game);
				if (const auto Source = Number ? Drawing.Sources.find(*Number) : Drawing.Sources.end(); Source != Drawing.Sources.end())
				{
					Used.insert(*Source);
				}
			}
			return Used;
		}
	}

	TResult<FModelLevel> FModelLevel::Read(const FGameFolder& Folder, const Episodes::FLevelHead& Head)
	{
		if (EditionOf(Head.Model.Edition).Game == EGame::Jazz1)
		{
			TResult<Jazz1::FLevel> First = Episodes::BeginFirst(Folder, Head);
			return First ? TResult<FModelLevel>(FModelLevel(Head, std::make_shared<const Jazz1::FLevel>(std::move(First.Value())))) : TResult<FModelLevel>(First.Error());
		}
		TResult<Jazz2::FLevelFile> Second = Episodes::BeginSecond(Folder, Head);
		return Second ? TResult<FModelLevel>(FModelLevel(Head, std::make_shared<const Jazz2::FLevelFile>(std::move(Second.Value())))) : TResult<FModelLevel>(Second.Error());
	}

	FDrawing FModelLevel::Draw(const Episodes::FLevelText& Text) const
	{
		int32 Unread = 0;
		const Episodes::FLevelHead Says = Episodes::ReadHead(Text).value_or(Head);
		if (const FSecond* const Second = std::get_if<FSecond>(&Level))
		{
			FDrawing Drawing = Editor::Draw(Episodes::LayOver(Text, **Second, Unread), Says);
			Drawing.Sources = Episodes::ReadSources(Text);
			return Drawing;
		}
		Episodes::FBroughtCells Brought;
		FDrawing Drawing = Editor::Draw(Episodes::LayOver(Text, *std::get<FFirst>(Level), Unread, &Brought), Says);
		for (const auto& [Place, Thing] : Brought)
		{
			Drawing.Things[Place] = Thing;
		}
		Drawing.Sources = Episodes::ReadSources(Text);
		return Drawing;
	}

	void FModelLevel::Write(const FDrawing& Drawing, Episodes::FLevelText& Text) const
	{
		Episodes::WriteHead(Drawing.Settings.Head, Text);
		if (const FSecond* const Second = std::get_if<FSecond>(&Level))
		{
			Jazz2::FLevelFile Now = **Second;
			Editor::PutInto(Now, Drawing);
			Episodes::PutInto(Text, Now, **Second);
			Episodes::WriteSources(SourcesOf(Drawing, EGame::Jazz2), Text);
			return;
		}
		const Jazz1::FLevel& Beginning = *std::get<FFirst>(Level);
		Jazz1::FLevel Now = Beginning;
		Editor::PutInto(Now, Drawing);
		Episodes::PutInto(Text, Now, Beginning, BroughtOf(Drawing));
		Episodes::WriteSources(SourcesOf(Drawing, EGame::Jazz1), Text);
	}
}
