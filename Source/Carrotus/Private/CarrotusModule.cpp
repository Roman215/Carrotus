#include "CarrotusLog.h"
#include "Input/HidGamepadDevice.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ShaderCore.h"

DEFINE_LOG_CATEGORY(LogCarrotus);

namespace
{
	class FCarrotusModule final : public FDefaultGameModuleImpl
	{
	public:
		virtual void StartupModule() override
		{
			// Before any shader is compiled.
			AddShaderSourceDirectoryMapping(TEXT("/Carrotus"), FPaths::Combine(FPaths::ProjectDir(), TEXT("Shaders")));
			HidGamepads::Register();
		}

		virtual void ShutdownModule() override { HidGamepads::Unregister(); }
	};
}

IMPLEMENT_PRIMARY_GAME_MODULE(FCarrotusModule, Carrotus, "Carrotus");
