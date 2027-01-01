#include "Mods/PartsWork.h"

#include "Foundation/AtOnce.h"

namespace Carrotus::Mods
{
	FPartsWork::FPartsWork(FTasks InTasks) : Tasks(std::move(InTasks)), Leader([this] { Run(); }) {}

	FPartsWork::~FPartsWork()
	{
		bStop = true;
		Finish();
	}

	void FPartsWork::Finish()
	{
		if (Leader.joinable())
		{
			Leader.join();
		}
	}

	void FPartsWork::Run()
	{
		const std::vector<FContentPart> Parts = Tasks.Begin();
		Count = Parts.size();
		ForEachAtOnce(Parts.size(), [&](std::size_t Index) {
			if (!bStop)
			{
				Tasks.Do(Parts[Index]());
				++Done;
			}
		});
		if (!bStop)
		{
			Tasks.End();
		}
		bOver = true;
	}
}
