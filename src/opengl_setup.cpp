#include "opengl_setup.h"
bool OpenGLContext::Initialize(HWND window) {
    window_=window;dc_=GetDC(window);if(!dc_) return false;
    PIXELFORMATDESCRIPTOR d{};d.nSize=sizeof(d);d.nVersion=1;
    d.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;d.iPixelType=PFD_TYPE_RGBA;d.cColorBits=32;d.cDepthBits=24;
    int format=ChoosePixelFormat(dc_,&d);
    if(!format||!SetPixelFormat(dc_,format,&d)) { Cleanup();return false; }
    context_=wglCreateContext(dc_);
    if(!context_||!wglMakeCurrent(dc_,context_)) { Cleanup();return false; }
    using SwapInterval=BOOL(WINAPI*)(int);
    const PROC swapInterval=wglGetProcAddress("wglSwapIntervalEXT");
    if(swapInterval&&swapInterval!=reinterpret_cast<PROC>(1)&&swapInterval!=reinterpret_cast<PROC>(2)
        &&swapInterval!=reinterpret_cast<PROC>(3)&&swapInterval!=reinterpret_cast<PROC>(-1))
        vsync_=reinterpret_cast<SwapInterval>(swapInterval)(1)!=FALSE;
    return true;
}
void OpenGLContext::Swap() const { if(dc_) SwapBuffers(dc_); }
void OpenGLContext::Cleanup() {
    vsync_=false;
    if(context_) { wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context_);context_=nullptr; }
    if(dc_) { ReleaseDC(window_,dc_);dc_=nullptr; }window_=nullptr;
}
