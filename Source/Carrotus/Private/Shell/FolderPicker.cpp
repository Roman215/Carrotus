#include "Shell/FolderPicker.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <shobjidl.h>
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

bool CanPickFolder() { return PLATFORM_WINDOWS != 0; }

TOptional<FString> PickFolder(const FText& Title)
{
	TOptional<FString> Picked;
#if PLATFORM_WINDOWS
	HWND Parent = nullptr;
	if (GEngine != nullptr && GEngine->GameViewport != nullptr && GEngine->GameViewport->GetWindow().IsValid()
		&& GEngine->GameViewport->GetWindow()->GetNativeWindow().IsValid())
	{
		Parent = static_cast<HWND>(GEngine->GameViewport->GetWindow()->GetNativeWindow()->GetOSWindowHandle());
	}
	const HRESULT Initialized = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	IFileOpenDialog* Dialog = nullptr;
	if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&Dialog))))
	{
		DWORD Options = 0;
		Dialog->GetOptions(&Options);
		Dialog->SetOptions(Options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
		Dialog->SetTitle(*Title.ToString());
		IShellItem* Item = nullptr;
		if (SUCCEEDED(Dialog->Show(Parent)) && SUCCEEDED(Dialog->GetResult(&Item)))
		{
			PWSTR Path = nullptr;
			if (SUCCEEDED(Item->GetDisplayName(SIGDN_FILESYSPATH, &Path)))
			{
				Picked = FString(Path);
				CoTaskMemFree(Path);
			}
			Item->Release();
		}
		Dialog->Release();
	}
	if (SUCCEEDED(Initialized))
	{
		CoUninitialize();
	}
#endif
	return Picked;
}
