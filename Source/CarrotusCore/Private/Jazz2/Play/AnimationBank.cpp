#include "Jazz2/Play/PlayWorld.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t WordBits = 64;
	}

	// What stands for none is an animation too: one empty picture, which is what a player shows as a level begins.
	FAnimationBank::FAnimationBank() : Animations{{.FirstFrame = 0, .Count = 1, .Rate = 1, .EndOfSet = 1}}, Frames(1)
	{
	}

	TResult<bool> FAnimationBank::Load(const FAnimationLibrary& Library, int32 Number)
	{
		if (Number < 0 || Number >= std::min(MostSets, Library.SetCount()))
		{
			return MakeError("animations: a level needs a set that is not there");
		}
		if (IsLoaded(Number))
		{
			return false;
		}
		TResult<std::shared_ptr<const FAnimationSet>> Read = Library.ReadSet(Number);
		if (!Read)
		{
			return Read.Error();
		}
		Add(Number, std::move(Read.Value()));
		return true;
	}

	void FAnimationBank::Add(int32 Number, std::shared_ptr<const FAnimationSet> NewSet)
	{
		const std::shared_ptr<const FAnimationSet> Own = NewSet->Own != nullptr ? NewSet->Own : NewSet;
		const FAnimationSet& Set = *Own;
		const std::size_t FirstFrame = Frames.size();
		FirstOfSet[static_cast<std::size_t>(Number)] = AnimationCount();
		CountOfSet[static_cast<std::size_t>(Number)] = static_cast<int32>(Set.Animations.size());
		for (const FAnimation& Animation : Set.Animations)
		{
			Animations.push_back({static_cast<uint16>(FirstFrame + Animation.First), Animation.Count, Animation.Rate, static_cast<uint16>(FirstFrame + Set.Sprites.size())});
		}
		if (NewSet != Own)
		{
			if (DrawnFrames.empty())
			{
				DrawnFrames = Frames;
			}
			AddFrames(std::move(NewSet), DrawnFrames, false);
		}
		AddFrames(Own, Frames, true);
		if (!DrawnFrames.empty() && DrawnFrames.size() < Frames.size())
		{
			DrawnFrames.insert(DrawnFrames.end(), Frames.begin() + static_cast<std::ptrdiff_t>(FirstFrame), Frames.end());
		}
	}

	void FAnimationBank::AddLook(int32 Look, int32 Number, std::shared_ptr<const FAnimationSet> Shown)
	{
		if (!IsLoaded(Number))
		{
			return;
		}
		const FLoadedAnimation& First = Animation(FirstOfSet[static_cast<std::size_t>(Number)]);
		const std::size_t Begins = Frames.size();
		Worn.push_back({Look, First.FirstFrame, First.EndOfSet, static_cast<int32>(Begins)});
		AddFrames(std::move(Shown), Frames, false);
		if (!DrawnFrames.empty())
		{
			DrawnFrames.insert(DrawnFrames.end(), Frames.begin() + static_cast<std::ptrdiff_t>(Begins), Frames.end());
		}
	}

	int32 FAnimationBank::Seen(int32 Look, int32 Frame) const
	{
		const auto Found = std::ranges::find_if(Worn, [=](const FWorn& Each) { return Each.Look == Look && Frame >= Each.First && Frame < Each.End; });
		return Found != Worn.end() ? Found->Shown + Frame - Found->First : Frame;
	}

	int32 FAnimationBank::LookOf(int32 Frame) const
	{
		const auto Found = std::ranges::find_if(Worn, [=](const FWorn& Each) { return Frame >= Each.Shown && Frame < Each.Shown + Each.End - Each.First; });
		return Found != Worn.end() ? Found->Look : 0;
	}

	void FAnimationBank::AddFrames(std::shared_ptr<const FAnimationSet> NewSet, std::vector<FLoadedFrame>& To, bool bIsTouched)
	{
		const FAnimationSet& Set = *Sets.emplace_back(std::move(NewSet));
		for (std::size_t Index = 0; Index < Set.Sprites.size(); ++Index)
		{
			const FSprite& Sprite = Set.Sprites[Index];
			FLoadedFrame& Frame = To.emplace_back();
			Frame.Width = Sprite.Width;
			Frame.Height = Sprite.Height;
			Frame.Cold = Sprite.Cold;
			Frame.Hot = Sprite.Hot;
			Frame.Gun = Sprite.Gun;
			Frame.LoadedSet = static_cast<uint16>(Sets.size() - 1);
			Frame.Sprite = static_cast<uint16>(Index);
			Frame.bTranslucent = Sprite.bTranslucent;
			Frame.bTouchable = Sprite.bTouchable;
			// What is only drawn touches nothing.
			if (Sprite.bTouchable && bIsTouched)
			{
				Frame.FirstBits = static_cast<uint32>(Bits.size());
				AddBits(Set, Sprite);
			}
		}
	}

	void FAnimationBank::AddBits(const FAnimationSet& Set, const FSprite& Sprite)
	{
		const std::size_t Across = (Sprite.Width + WordBits - 1) / WordBits;
		const std::size_t Plain = Bits.size();
		const std::size_t Mirrored = Plain + Across * Sprite.Height;
		Bits.resize(Mirrored + Across * Sprite.Height);
		const auto SetBits = [this, Across](std::size_t From, std::size_t Row, std::size_t First, std::size_t Last)
		{
			uint64* const Words = Bits.data() + From + Row * Across;
			for (std::size_t Word = First / WordBits; Word <= Last / WordBits; ++Word)
			{
				const uint64 FromFirst = Word == First / WordBits ? ~uint64{0} << First % WordBits : ~uint64{0};
				const uint64 UpToLast = Word == Last / WordBits ? ~uint64{0} >> (WordBits - 1 - Last % WordBits) : ~uint64{0};
				Words[Word] |= FromFirst & UpToLast;
			}
		};
		for (std::size_t Row = 0; Row < Sprite.Height; ++Row)
		{
			Set.EachRun(Sprite, static_cast<int32>(Row), [&](int32 Start, std::span<const uint8> Pixels)
			{
				if (Pixels.empty())
				{
					return;
				}
				const auto First = static_cast<std::size_t>(Start);
				const std::size_t Last = First + Pixels.size() - 1;
				SetBits(Plain, Row, First, Last);
				// The original reads what looks to the left one pixel too far right: a row begins with the first pixel of the one below.
				if (First == 0 && Row > 0)
				{
					SetBits(Mirrored, Row - 1, 0, 0);
				}
				if (Last > 0)
				{
					SetBits(Mirrored, Row, Sprite.Width - Last, Sprite.Width - std::max<std::size_t>(First, 1));
				}
			});
		}
	}

	std::vector<FSampleLength> FAnimationBank::SampleLengths() const
	{
		std::vector<FSampleLength> Lengths;
		for (const std::shared_ptr<const FAnimationSet>& Each : Sets)
		{
			const FAnimationSet* const Set = Each->Own != nullptr ? Each->Own.get() : Each.get();
			Lengths.resize(std::max(Lengths.size(), Set->FirstSample + Set->Samples.size()));
			for (std::size_t Index = 0; Index < Set->Samples.size(); ++Index)
			{
				const FSample& Sample = Set->Samples[Index];
				Lengths[Set->FirstSample + Index] = {Sample.Rate, static_cast<uint32>(Sample.Values.size()), Sample.bLoops};
			}
		}
		return Lengths;
	}

	std::span<const uint64> FAnimationBank::SolidRow(const FLoadedFrame& Frame, bool bLooksLeft, int32 Row) const
	{
		const std::size_t Across = static_cast<std::size_t>(Frame.BitsAcross());
		const std::size_t First = Frame.FirstBits + (static_cast<std::size_t>(Row) + (bLooksLeft ? Frame.Height : 0)) * Across;
		return std::span(Bits).subspan(First, Across);
	}
}
