#include "opengl_setup.h"
#include "scene.h"
#include "math_preview.h"
#include "graph_worker.h"
#include <array>
#include <memory>
#include <windowsx.h>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <sstream>
#pragma comment(lib,"opengl32.lib")
#pragma comment(lib,"glu32.lib")

namespace {
constexpr int FormulaId=101;
constexpr int ModeId=102;
constexpr COLORREF Background=RGB(26,26,26),Foreground=RGB(230,230,230);
HWND mainWindow=nullptr,view=nullptr,formulaEdit=nullptr,preview=nullptr;
HWND parameterLabel=nullptr,statusLabel=nullptr,modeSelector=nullptr;
HINSTANCE instance=nullptr;
HFONT font=nullptr,smallFont=nullptr;
HBRUSH backgroundBrush=nullptr,editBrush=nullptr;
OpenGLContext context;
Scene scene;
mathpreview::Box previewBox;
std::wstring previewError;
float dpiScale=1;
bool ready=false,renderDirty=true,animating=false,dragging=false;
POINT lastMouse{};
std::array<bool,256> heldKeys{};
std::unique_ptr<GraphWorker> graphWorker;
double targetParameter=-0.2;
std::chrono::steady_clock::time_point lastFrame,lastParameterLabel;
std::wstring lastParameterText;

int px(int n) { return int(n*dpiScale+0.5f); }
std::wstring wide(const std::string& s) {
    int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
    if(n<=0) return L"";
    std::wstring result(n,0);
    MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,result.data(),n);
    result.pop_back();return result;
}
std::string utf8(const std::wstring& s) {
    int n=WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,nullptr,0,nullptr,nullptr);
    if(n<=0) return "";
    std::string result(n,0);
    WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,result.data(),n,nullptr,nullptr);
    result.pop_back();return result;
}
std::string formula() {
    int length=GetWindowTextLengthW(formulaEdit);
    std::wstring text(length+1,0);
    GetWindowTextW(formulaEdit,text.data(),length+1);
    text.resize(length);return utf8(text);
}
void showParameter() {
    std::wostringstream text;
    text<<L"z = "<<std::fixed<<std::setprecision(2)<<scene.parameter;
    if(text.str()!=lastParameterText) { lastParameterText=text.str();SetWindowTextW(parameterLabel,lastParameterText.c_str()); }
}
Scene::Mode selectedMode() {
    return SendMessageW(modeSelector,CB_GETCURSEL,0,0)==0
        ?Scene::Mode::RealSurface:Scene::Mode::ComplexSlice;
}
void updatePreview() {
    HDC dc=GetDC(preview);
    try {
        const std::string input=formula();
        const auto mode=selectedMode();
        for(int size=px(24);size>=px(12);size-=2) {
            if(mode==Scene::Mode::RealSurface) {
                MathExpressionParser parser;
                for(const char* name:{"x","y","z","t"}) parser.setVariable(name,0);
                previewBox=mathpreview::Layout(dc,parser.compile(input).root(),size);
            } else {
                ComplexMathParser parser;
                for(const char* name:{"x","y","z","t"}) parser.setVariableComplex(name,0);
                previewBox=mathpreview::Layout(dc,parser.compileComplex(input).root(),size);
            }
            if(previewBox.width<=px(248)&&previewBox.height<=px(82)) break;
        }
        previewError.clear();
    } catch(const std::exception& e) {
        previewBox={};previewError=wide(e.what());
    }
    ReleaseDC(preview,dc);
    InvalidateRect(preview,nullptr,TRUE);
}
void build() {
    try {
        const std::string input=formula();
        const auto mode=selectedMode();
        std::string error;
        if(!scene.SetFormula(input,mode,10,mode==Scene::Mode::RealSurface?145:513,error)) throw std::runtime_error(error);
        targetParameter=scene.parameter;
        graphWorker->Reset(scene.MakeSampler());
        SetWindowTextW(statusLabel,L"");
        renderDirty=true;
    } catch(const std::exception& e) {
        const std::wstring message=L"Ошибка: "+wide(e.what())+L"\r\nПредыдущий график сохранён.";
        SetWindowTextW(statusLabel,message.c_str());
    }
}
void wheel(int delta) { targetParameter+=delta/480.0; }
void key(WPARAM code,LPARAM flags) {
    if(code<heldKeys.size()) heldKeys[code]=true;
    switch(code) {
    case 'T':if(!(flags&(1LL<<30))) animating=!animating;break;
    case 'R':scene.ResetCamera();break;
    case VK_ESCAPE:PostMessageW(mainWindow,WM_CLOSE,0,0);break;
    }
}
void keyUp(WPARAM code) { if(code<heldKeys.size()) heldKeys[code]=false; }
bool frame() {
    const auto now=std::chrono::steady_clock::now();
    const double seconds=std::min(0.1,std::chrono::duration<double>(now-lastFrame).count());
    lastFrame=now;
    if(!ready||IsIconic(mainWindow)) return false;
    const double horizontal=double(heldKeys['D']||heldKeys[VK_RIGHT])-double(heldKeys['A']||heldKeys[VK_LEFT]);
    const double vertical=double(heldKeys['S']||heldKeys[VK_DOWN])-double(heldKeys['W']||heldKeys[VK_UP]);
    const double zoom=double(heldKeys['X']||heldKeys[VK_ADD])-double(heldKeys['Z']||heldKeys[VK_SUBTRACT]);
    renderDirty=scene.AdvanceCamera(seconds,horizontal,vertical,zoom)||animating||renderDirty;
    const double oldTarget=targetParameter;
    const double speed=animating?0.7:0.0;
    targetParameter+=speed*seconds;
    const double next=targetParameter-speed/20.0+(scene.parameter-oldTarget+speed/20.0)*std::exp(-20.0*seconds);
    if(std::abs(next-scene.parameter)>1e-8) {
        scene.parameter=std::abs(next-targetParameter)<1e-7?targetParameter:next;
        graphWorker->Request(scene.parameter);
    }
    if(auto graph=graphWorker->Poll()) { scene.Publish(std::move(*graph));renderDirty=true; }
    if(std::chrono::duration<double>(now-lastParameterLabel).count()>=0.1) { showParameter();lastParameterLabel=now; }
    if(renderDirty) {
        RECT r;GetClientRect(view,&r);scene.Render(r.right,r.bottom);context.Swap();renderDirty=false;
        return true;
    }
    return false;
}
LRESULT CALLBACK PreviewProc(HWND w,UINT message,WPARAM wp,LPARAM lp) {
    if(message==WM_PAINT) {
        PAINTSTRUCT paint;
        HDC dc=BeginPaint(w,&paint);
        RECT r;GetClientRect(w,&r);FillRect(dc,&r,backgroundBrush);
        if(previewError.empty()) {
            mathpreview::Draw(dc,previewBox,std::max(px(4),(int(r.right)-previewBox.width)/2),std::max(px(4),(int(r.bottom)-previewBox.height)/2),Foreground);
        } else {
            SelectObject(dc,smallFont);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(230,165,165));
            InflateRect(&r,-px(4),-px(4));
            DrawTextW(dc,previewError.c_str(),-1,&r,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
        }
        EndPaint(w,&paint);return 0;
    }
    return DefWindowProcW(w,message,wp,lp);
}
LRESULT CALLBACK ViewProc(HWND w,UINT message,WPARAM wp,LPARAM lp) {
    switch(message) {
    case WM_GETDLGCODE:return DLGC_WANTARROWS|DLGC_WANTCHARS;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT: {
        PAINTSTRUCT paint;BeginPaint(w,&paint);EndPaint(w,&paint);renderDirty=true;return 0;
    }
    case WM_LBUTTONDOWN:
        dragging=true;lastMouse={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        SetCapture(w);SetFocus(w);return 0;
    case WM_LBUTTONUP:dragging=false;ReleaseCapture();return 0;
    case WM_CAPTURECHANGED:dragging=false;return 0;
    case WM_MOUSEMOVE:
        if(dragging) {
            POINT current{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            scene.Rotate(float(current.x-lastMouse.x),float(current.y-lastMouse.y));
            lastMouse=current;renderDirty=true;
        }
        return 0;
    case WM_MOUSEWHEEL:wheel(GET_WHEEL_DELTA_WPARAM(wp));return 0;
    case WM_KEYDOWN:key(wp,lp);return 0;
    case WM_KEYUP:keyUp(wp);return 0;
    case WM_KILLFOCUS:heldKeys.fill(false);return 0;
    }
    return DefWindowProcW(w,message,wp,lp);
}
HWND label(const wchar_t* text,int y,int height,HFONT selectedFont) {
    HWND c=CreateWindowExW(0,L"STATIC",text,WS_CHILD|WS_VISIBLE|SS_LEFT,px(12),px(y),px(256),px(height),mainWindow,nullptr,instance,nullptr);
    SendMessageW(c,WM_SETFONT,WPARAM(selectedFont),TRUE);return c;
}
void layout() {
    RECT r;GetClientRect(mainWindow,&r);
    MoveWindow(view,px(280),0,std::max(1,int(r.right)-px(280)),std::max(1,int(r.bottom)),TRUE);
    renderDirty=true;
}
LRESULT CALLBACK MainProc(HWND w,UINT message,WPARAM wp,LPARAM lp) {
    switch(message) {
    case WM_CREATE:
        mainWindow=w;
        view=CreateWindowExW(0,L"4dgraphCalcView",L"График",WS_CHILD|WS_VISIBLE|WS_TABSTOP|WS_CLIPSIBLINGS,0,0,100,100,w,nullptr,instance,nullptr);
        if(!context.Initialize(view)) {
            MessageBoxW(w,L"Не удалось создать контекст OpenGL.",L"4dgraphCalc",MB_ICONERROR);return -1;
        }
        label(L"Формула (Enter — построить)",14,24,font);
        formulaEdit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,px(12),px(42),px(256),px(30),w,HMENU(INT_PTR(FormulaId)),instance,nullptr);
        SendMessageW(formulaEdit,WM_SETFONT,WPARAM(font),TRUE);
        SendMessageW(formulaEdit,EM_SETLIMITTEXT,2048,0);
        preview=CreateWindowExW(0,L"4dgraphCalcPreview",L"",WS_CHILD|WS_VISIBLE,px(12),px(82),px(256),px(90),w,nullptr,instance,nullptr);
        modeSelector=CreateWindowExW(0,L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST,
            px(12),px(184),px(256),px(120),w,HMENU(INT_PTR(ModeId)),instance,nullptr);
        SendMessageW(modeSelector,WM_SETFONT,WPARAM(font),TRUE);
        SendMessageW(modeSelector,CB_ADDSTRING,0,LPARAM(L"Обычный"));
        SendMessageW(modeSelector,CB_ADDSTRING,0,LPARAM(L"Комплексный"));
        SendMessageW(modeSelector,CB_SETCURSEL,1,0);
        parameterLabel=label(L"",230,24,font);
        statusLabel=label(L"",266,110,smallFont);
        SetWindowTextW(formulaEdit,L"Z(G(z))");
        // The original startup slice used Im(z) = -0.2.
        scene.parameter=-0.2;
        updatePreview();build();showParameter();ready=true;
        lastFrame=lastParameterLabel=std::chrono::steady_clock::now();return 0;
    case WM_GETMINMAXINFO: {
        auto limits=reinterpret_cast<MINMAXINFO*>(lp);
        limits->ptMinTrackSize={px(740),px(540)};return 0;
    }
    case WM_SIZE:if(ready)layout();return 0;
    case WM_CTLCOLORSTATIC:
        SetBkColor(HDC(wp),Background);SetTextColor(HDC(wp),HWND(lp)==statusLabel?RGB(230,165,165):Foreground);
        return LRESULT(backgroundBrush);
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetBkColor(HDC(wp),RGB(38,38,38));SetTextColor(HDC(wp),Foreground);return LRESULT(editBrush);
    case WM_MOUSEWHEEL:wheel(GET_WHEEL_DELTA_WPARAM(wp));return 0;
    case WM_KEYDOWN:key(wp,lp);return 0;
    case WM_KEYUP:keyUp(wp);return 0;
    case WM_ACTIVATEAPP:if(!wp) heldKeys.fill(false);return 0;
    case WM_COMMAND:
        if(ready&&LOWORD(wp)==ModeId&&HIWORD(wp)==CBN_SELCHANGE) {
            updatePreview();build();
        }
        if(ready&&LOWORD(wp)==FormulaId&&HIWORD(wp)==EN_CHANGE) {
            updatePreview();SetWindowTextW(statusLabel,L"");
        }
        return 0;
    case WM_CLOSE:
        graphWorker->Reset({});scene.ReleaseGL();context.Cleanup();ready=false;DestroyWindow(w);return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,message,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int show) {
    instance=h;SetProcessDPIAware();
    HDC screen=GetDC(nullptr);dpiScale=GetDeviceCaps(screen,LOGPIXELSX)/96.f;ReleaseDC(nullptr,screen);
    font=CreateFontW(-px(15),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    smallFont=CreateFontW(-px(12),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    backgroundBrush=CreateSolidBrush(Background);editBrush=CreateSolidBrush(RGB(38,38,38));
    WNDCLASSW cls{};
    cls.hInstance=h;cls.hCursor=LoadCursor(nullptr,IDC_ARROW);cls.hIcon=LoadIcon(nullptr,IDI_APPLICATION);
    cls.hbrBackground=backgroundBrush;cls.lpfnWndProc=MainProc;cls.lpszClassName=L"4dgraphCalc";RegisterClassW(&cls);
    cls.hbrBackground=nullptr;cls.lpfnWndProc=ViewProc;cls.lpszClassName=L"4dgraphCalcView";cls.style=CS_OWNDC;RegisterClassW(&cls);
    cls.lpfnWndProc=PreviewProc;cls.lpszClassName=L"4dgraphCalcPreview";cls.style=0;RegisterClassW(&cls);
    graphWorker=std::make_unique<GraphWorker>();
    HWND w=CreateWindowExW(0,L"4dgraphCalc",L"4dgraphCalc",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,px(1100),px(720),nullptr,nullptr,h,nullptr);
    if(!w) { context.Cleanup();return 1; }
    layout();ShowWindow(w,show);UpdateWindow(w);SetFocus(view);
    // A one-shot high resolution wait replaces the coarse WM_TIMER animation loop.
    HANDLE frameTimer=CreateWaitableTimerExW(nullptr,nullptr,0x00000002,TIMER_ALL_ACCESS);
    if(!frameTimer) frameTimer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
    HDC display=GetDC(w);int refresh=GetDeviceCaps(display,VREFRESH);ReleaseDC(w,display);
    if(refresh<30||refresh>360) refresh=60;
    const auto interval=std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(1.0/refresh));
    auto nextFrame=std::chrono::steady_clock::now();
    MSG message{};bool running=true;
    while(running) {
        while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {
            if(message.message==WM_QUIT) { running=false;break; }
            if(message.message==WM_MOUSEWHEEL) { wheel(GET_WHEEL_DELTA_WPARAM(message.wParam));continue; }
            if(message.message==WM_KEYDOWN&&message.wParam==VK_RETURN&&(message.hwnd==formulaEdit||(GetKeyState(VK_CONTROL)&0x8000))) { build();continue; }
            if(!IsDialogMessageW(w,&message)) { TranslateMessage(&message);DispatchMessageW(&message); }
        }
        if(!running) break;
        auto now=std::chrono::steady_clock::now();
        if(now>=nextFrame) {
            const bool swapped=frame();
            // With VSync, let SwapBuffers pace active frames. The half-period
            // guard also prevents spinning if a driver overrides VSync off.
            nextFrame=now+((swapped&&context.HasVSync())?interval/2:interval);
        }
        now=std::chrono::steady_clock::now();
        if(now<nextFrame) {
            if(frameTimer) {
                LARGE_INTEGER due{};
                due.QuadPart=-std::max<LONGLONG>(1,std::chrono::duration_cast<std::chrono::nanoseconds>(nextFrame-now).count()/100);
                SetWaitableTimer(frameTimer,&due,0,nullptr,nullptr,FALSE);
                MsgWaitForMultipleObjectsEx(1,&frameTimer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            } else MsgWaitForMultipleObjectsEx(0,nullptr,DWORD(std::max(1.0,std::chrono::duration<double,std::milli>(nextFrame-now).count())),QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
    }
    if(frameTimer) CloseHandle(frameTimer);
    graphWorker.reset();
    DeleteObject(font);DeleteObject(smallFont);DeleteObject(backgroundBrush);DeleteObject(editBrush);
    return int(message.wParam);
}
