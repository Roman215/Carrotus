#include "Editor/PlanetImages.h"

#include "Jazz1/Picture/Shades.h"

namespace Carrotus::Editor
{
	void FPlanetImages::ShowColours(FUiPainter& Painter) const
	{
		for (std::size_t Index = 0; Index < Images.size(); ++Index)
		{
			Painter.UseColours(UiColours::Pictures + 1 + Index, Images[Index].Colours);
		}
	}

	void FPlanetImages::Paint(FUi& Ui, FDesk& Desk, const IShellHost& Host, const std::optional<Episodes::FGameLevel>& Where, int32 X, int32 Y)
	{
		// Sets are told apart by a byte.
		constexpr std::size_t Most = 150;
		if (!Where)
		{
			return;
		}
		const std::string Name = Episodes::WriteGameLevel(*Where);
		auto Found = Known.find(Name);
		if (Found == Known.end())
		{
			if (LatestStep == Ui.Clock() || Images.size() >= Most)
			{
				return;
			}
			LatestStep = Ui.Clock();
			const std::shared_ptr<const Jazz1::FPlanet> Planet = Desk.PlanetAt(Host, *Where);
			Found = Known.emplace(Name, Images.size()).first;
			if (Planet == nullptr || Planet->Pixels.empty())
			{
				Images.emplace_back();
				return;
			}
			const std::span<const uint8> Seen = std::span(Planet->Pixels).first(static_cast<std::size_t>(Width) * Height);
			Images.push_back({Sheet.Add(Width, Height, Seen), Jazz1::InFullShades(Planet->Colours)});
			Ui.Painter().UseColours(UiColours::Pictures + Images.size(), Images.back().Colours);
		}
		const FImage& Image = Images[Found->second];
		FInk Ink = FInk::Clearing(0);
		Ink.Colours = static_cast<uint8>(UiColours::Pictures + 1 + Found->second);
		Ui.Painter().Image(Image.Image, X, Y, Ink);
	}
}
