#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <gl/GL.h>
class OpenGLContext {
public:
    bool Initialize(HWND);
    void Swap() const;
    bool HasVSync() const { return vsync_; }
    void Cleanup();
private:
    HWND window_=nullptr;
    HDC dc_=nullptr;
    HGLRC context_=nullptr;
    bool vsync_=false;
};
