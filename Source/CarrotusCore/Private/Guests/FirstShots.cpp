#include "FirstShots.h"

#include "Jazz2/Play/FlyingShots.h"
#include "Jazz2/Play/Objects.h"

#include <cstdlib>

namespace Carrotus::Guests
{
	using Jazz2::EBehaviour;
	using Jazz2::Pixel;
	namespace ObjectClass = Jazz2::ObjectClass;
	namespace ObjectState = Jazz2::ObjectState;

	bool IsStruckByBlasts(const Jazz2::FObject& O)
	{
		const bool bLivesOrBreaks = O.Kind() == ObjectClass::Enemy || O.Kind() == ObjectClass::Target;
		return O.Behaviour != EBehaviour::None && bLivesOrBreaks && (O.Traits & Jazz2::ObjectTrait::Blastproof) == 0
			&& (O.Traits & Jazz2::ObjectTrait::HitsMask) != Jazz2::ObjectTrait::Untouched;
	}

	bool MeetThings(Jazz2::FStepContext& Here, int32 Maker, const Jazz1::FAnnexShot& Shot)
	{
		if (Shot.Reach != 0)
		{
			for (int32 Index = 1; Index < Here.S.ObjectEnd; ++Index)
			{
				const Jazz2::FObject& O = Here.Object(Index);
				if (IsStruckByBlasts(O) && std::abs(O.X / Pixel - Shot.MiddleX) < Shot.Reach && std::abs(O.Y / Pixel - Shot.MiddleY) < Shot.Reach)
				{
					Jazz2::HitObject(Here, Index, {.Maker = Maker, .Strength = 1});
				}
			}
			return false;
		}
		// It is as large as the second game's own of that kind.
		Jazz2::FObject& O = Here.Object(PlaceOfOthers(Here));
		O = Here.World.Templates[Jazz2::Thing::Blaster];
		O.X = Shot.MiddleX * Pixel;
		O.Y = Shot.MiddleY * Pixel;
		O.SpeedX = Shot.SpeedX * Pixel;
		O.SpeedY = Shot.SpeedY * Pixel;
		O.Direction = Shot.SpeedX < 0 ? int8{-1} : int8{1};
		O.State = ObjectState::Walks;
		O.Maker = Maker;
		const int32 SpeedBefore = O.SpeedX;
		Jazz2::StepShotContacts(Here, PlaceOfOthers(Here));
		O.Behaviour = EBehaviour::None;
		// The first game's shots do not come back.
		return O.State == ObjectState::Bursts || O.SpeedX != SpeedBefore;
	}
}
