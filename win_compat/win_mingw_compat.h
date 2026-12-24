#pragma once
#include <string.h>
#ifdef __cplusplus
#include <cstring>
#include <intrin.h>
#include <windows.h>
#include <uiautomation.h>

#ifndef __CaretPosition_FWD_DEFINED__
typedef enum CaretPosition {
    CaretPosition_Unknown = 0,
    CaretPosition_BeginningOfLine = 1,
    CaretPosition_EndOfLine = 2
} CaretPosition;
#endif

namespace juce {
namespace jpeglibNamespace {
    typedef unsigned char boolean;
}
}
#endif

#ifdef __cplusplus
#include <dxgi.h>
extern "C" inline const GUID CLSID_SpVoice = { 0x96749377, 0x3391, 0x11D2, { 0x9E, 0xE3, 0x00, 0xC0, 0x4F, 0x79, 0x73, 0x96 } };
namespace juce { template <class T> class ComSmartPtr; }
template<> inline const GUID& __mingw_uuidof<juce::ComSmartPtr<IDXGISurface>>() { return __uuidof(IDXGISurface); }
template<> inline const GUID& __mingw_uuidof<juce::ComSmartPtr<IDXGIDevice>>()  { return __uuidof(IDXGIDevice); }
#endif


// Fix Error 127: avoid static import of TaskDialogIndirect (ComCtl32 v6 only)
#if defined(_WIN32) && defined(MINGW32)
#include <windows.h>
#include <commctrl.h>
#ifdef __cplusplus
extern "C" {
#endif
static inline HRESULT WINAPI TD3MO_TaskDialogIndirectCompat(const TASKDIALOGCONFIG* pTaskConfig,
                                                            int* pnButton,
                                                            int* pnRadioButton,
                                                            BOOL* pfVerificationFlagChecked) {
    typedef HRESULT (WINAPI *FnTaskDialogIndirect)(const TASKDIALOGCONFIG*, int*, int*, BOOL*);
    HMODULE hMod = LoadLibraryW(L"comctl32.dll");
    if (hMod != nullptr) {
        auto fn = reinterpret_cast<FnTaskDialogIndirect>(GetProcAddress(hMod, "TaskDialogIndirect"));
        if (fn != nullptr)
            return fn(pTaskConfig, pnButton, pnRadioButton, pfVerificationFlagChecked);
    }
    const wchar_t* title = (pTaskConfig && pTaskConfig->pszWindowTitle) ? pTaskConfig->pszWindowTitle : L"Dream ACiD";
    const wchar_t* body  = (pTaskConfig && pTaskConfig->pszMainInstruction) ? pTaskConfig->pszMainInstruction : L"";
    int res = MessageBoxW(pTaskConfig ? pTaskConfig->hwndParent : nullptr, body, title, MB_OK | MB_ICONINFORMATION);
    if (pnButton) *pnButton = res;
    return S_OK;
}
#ifdef __cplusplus
}
#endif
#define TaskDialogIndirect TD3MO_TaskDialogIndirectCompat
#endif
