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
