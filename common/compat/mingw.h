// Included first in every file of the drawing library when building with MinGW: what Microsoft's own headers would have brought along.
#pragma once
#include <codecvt>
#include <locale>
#include <memory>
#include <sal.h>
#ifndef __out
#define __out
#endif
#ifndef __maybenull
#define __maybenull
#endif
#ifdef _WIN32
#include <windows.h>
#include <d2d1.h>
#include <dcomp.h>
// MinGW does not know this interface. It is only used to fade whole layers, which this plug-in never does. The number is made up on purpose:
// asking Windows for it fails cleanly, and the library then leaves the layer as it is.
MIDL_INTERFACE("5B0C3D52-9A7E-4C1F-8E64-2D7F31A6C908") IDCompositionVisual3 : public IUnknown {
	virtual HRESULT STDMETHODCALLTYPE SetOpacity(float) = 0;
	virtual HRESULT STDMETHODCALLTYPE SetOpacity(IDCompositionAnimation*) = 0;
};
__CRT_UUID_DECL(IDCompositionVisual3, 0x5b0c3d52, 0x9a7e, 0x4c1f, 0x8e, 0x64, 0x2d, 0x7f, 0x31, 0xa6, 0xc9, 0x08)
#endif
