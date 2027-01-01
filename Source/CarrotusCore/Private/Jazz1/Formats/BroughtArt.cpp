#include "Jazz1/Formats/BroughtArt.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	void FBroughtArt::PutInto(FSpriteSet& Set) const
	{
		for (const FPicture& Picture : Pictures)
		{
			if (Picture.Number >= Set.Sprites.size())
			{
				Set.Resize(Picture.Number + 1);
			}
			Set.Sprites[Picture.Number] = Picture.Sprite;
			Set.EdgeColumns[Picture.Number] = Picture.EdgeColumns;
			Set.EdgeRows[Picture.Number] = Picture.EdgeRows;
		}
	}
}
