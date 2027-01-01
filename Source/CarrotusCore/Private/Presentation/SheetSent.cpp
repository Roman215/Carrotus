#include "Presentation/SheetSent.h"

namespace Carrotus
{
	FSheetSent::FNews FSheetSent::Take(const FImageSheet& Sheet, uint32 Number)
	{
		FNews News;
		if (Latest != Number || Rows != Sheet.Height())
		{
			News.bIsAnother = true;
		}
		else
		{
			if (const FImageSheet::FPlace Aside = Sheet.UsedAside(); Asides != Sheet.AsideCount() && Aside.Height > 0)
			{
				News.Places.push_back(Aside);
			}
			for (const FImageSheet::FReplaced& Each : Sheet.AllReplaced())
			{
				if (Each.Latest > Replaced)
				{
					News.Places.push_back(Sheet.Place(Each.Image));
				}
			}
			for (int32 Added = Images; Added < Sheet.ImageCount(); ++Added)
			{
				News.Places.push_back(Sheet.Place(Added));
			}
		}
		Latest = Number;
		Rows = Sheet.Height();
		Images = Sheet.ImageCount();
		Replaced = Sheet.ReplacedCount();
		Asides = Sheet.AsideCount();
		return News;
	}
}
