#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include "native.hpp"
namespace tpl::detail {
namespace {
constexpr wchar_t cls[]=L"tpl.Window.v01";
struct CreateArgs {Platform* p;Window id;};
struct Win {HINSTANCE instance{}; bool registered{};};
Win& win(Platform& p){return *static_cast<Win*>(NativeOps::data(p));}
Status last(){return {Error::native_failure,GetLastError()};}
struct Wide {wchar_t stack[256]{};wchar_t* p=stack;~Wide(){if(p!=stack)delete[] p;} Status convert(std::string_view v){if(v.empty()){p[0]=0;return {};}if(v.size()>INT_MAX)return {Error::invalid_argument};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,v.data(),static_cast<int>(v.size()),nullptr,0);if(!n)return last();if(n>=256){p=new(std::nothrow) wchar_t[static_cast<std::size_t>(n)+1];if(!p){p=stack;return {Error::out_of_memory};}}if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,v.data(),static_cast<int>(v.size()),p,n))return last();p[n]=0;return {};}};
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){auto* p=reinterpret_cast<Platform*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){auto* c=reinterpret_cast<CREATESTRUCTW*>(l);auto* args=static_cast<CreateArgs*>(c->lpCreateParams);p=args->p;NativeOps::bind(*p,args->id,reinterpret_cast<std::uintptr_t>(h));SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(p));}if(!p)return DefWindowProcW(h,m,w,l);auto id=NativeOps::lookup(*p,reinterpret_cast<std::uintptr_t>(h));if(!id)return DefWindowProcW(h,m,w,l);Event e{};e.window=id;switch(m){
case WM_CLOSE:e.type=EventType::close_requested;NativeOps::event(*p,e);return 0;
case WM_SIZE:e.type=EventType::resized;e.a=LOWORD(l);e.b=HIWORD(l);break;
case WM_MOVE:e.type=EventType::moved;e.a=GET_X_LPARAM(l);e.b=GET_Y_LPARAM(l);break;
case WM_SETFOCUS:case WM_KILLFOCUS:e.type=m==WM_SETFOCUS?EventType::focus_gained:EventType::focus_lost;break;
case WM_KEYDOWN:case WM_SYSKEYDOWN:case WM_KEYUP:case WM_SYSKEYUP:e.type=(m==WM_KEYDOWN||m==WM_SYSKEYDOWN)?EventType::key_down:EventType::key_up;e.code=(static_cast<unsigned long long>(l)>>16)&0x1ff;break;
case WM_CHAR:e.type=EventType::text;e.code=static_cast<uint32_t>(w);break;
case WM_MOUSEMOVE:e.type=EventType::mouse_move;e.a=GET_X_LPARAM(l);e.b=GET_Y_LPARAM(l);break;
case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_XBUTTONDOWN:case WM_XBUTTONUP:e.type=(m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN||m==WM_MBUTTONDOWN||m==WM_XBUTTONDOWN)?EventType::mouse_down:EventType::mouse_up;e.code=(m==WM_LBUTTONDOWN||m==WM_LBUTTONUP)?0:(m==WM_RBUTTONDOWN||m==WM_RBUTTONUP)?2:(m==WM_MBUTTONDOWN||m==WM_MBUTTONUP)?1:GET_XBUTTON_WPARAM(w)==XBUTTON1?3:4;break;
case WM_MOUSEWHEEL:case WM_MOUSEHWHEEL:e.type=EventType::scroll;if(m==WM_MOUSEWHEEL)e.b=GET_WHEEL_DELTA_WPARAM(w);else e.a=GET_WHEEL_DELTA_WPARAM(w);break;
case WM_INPUT:{RAWINPUT raw{};UINT size=sizeof(raw);if(GetRawInputData(reinterpret_cast<HRAWINPUT>(l),RID_INPUT,&raw,&size,sizeof(RAWINPUTHEADER))!=UINT(-1)&&raw.header.dwType==RIM_TYPEMOUSE&&!(raw.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)){e.type=EventType::raw_mouse;e.a=raw.data.mouse.lLastX;e.b=raw.data.mouse.lLastY;NativeOps::event(*p,e);}return DefWindowProcW(h,m,w,l);}
default:return DefWindowProcW(h,m,w,l);}
NativeOps::event(*p,e);return DefWindowProcW(h,m,w,l);}
}
Status NativeOps::init(Platform& p) noexcept {auto* d=new(std::nothrow) Win;if(!d)return {Error::out_of_memory};d->instance=GetModuleHandleW(nullptr);WNDCLASSEXW c{};c.cbSize=sizeof(c);c.hInstance=d->instance;c.lpfnWndProc=proc;c.lpszClassName=cls;c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));if(!RegisterClassExW(&c)){auto s=last();delete d;return s;}d->registered=true;data(p)=d;if(config(p).raw_mouse){RAWINPUTDEVICE r{1,2,0,nullptr};if(!RegisterRawInputDevices(&r,1,sizeof(r))){auto s=last();shutdown(p);return s;}}return {};}
void NativeOps::shutdown(Platform& p) noexcept {auto* d=static_cast<Win*>(data(p));if(config(p).raw_mouse){RAWINPUTDEVICE r{1,2,RIDEV_REMOVE,nullptr};RegisterRawInputDevices(&r,1,sizeof(r));}if(d->registered)UnregisterClassW(cls,d->instance);delete d;data(p)=nullptr;}
Result<std::uintptr_t> NativeOps::create(Platform& p,Window id,const WindowDesc& d) noexcept {Wide t;if(auto s=t.convert(d.title);!s)return std::unexpected(s);DWORD style=WS_OVERLAPPEDWINDOW;if(!d.resizable)style&=~(WS_THICKFRAME|WS_MAXIMIZEBOX);RECT r{0,0,static_cast<LONG>(d.width),static_cast<LONG>(d.height)};if(!AdjustWindowRectEx(&r,style,FALSE,0))return std::unexpected(last());CreateArgs args{&p,id};auto h=CreateWindowExW(0,cls,t.p,style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,win(p).instance,&args);if(!h)return std::unexpected(last());if(d.visible)ShowWindow(h,SW_SHOW);return reinterpret_cast<std::uintptr_t>(h);}
Status NativeOps::destroy(Platform&,std::uintptr_t w) noexcept{return DestroyWindow(reinterpret_cast<HWND>(w))?Status{}:last();}
Status NativeOps::resize(Platform&,std::uintptr_t w,std::uint32_t a,std::uint32_t b) noexcept {auto h=reinterpret_cast<HWND>(w);RECT r{0,0,static_cast<LONG>(a),static_cast<LONG>(b)};if(!AdjustWindowRectEx(&r,static_cast<DWORD>(GetWindowLongPtrW(h,GWL_STYLE)),FALSE,static_cast<DWORD>(GetWindowLongPtrW(h,GWL_EXSTYLE))))return last();return SetWindowPos(h,nullptr,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE)?Status{}:last();}
Status NativeOps::show(Platform&,std::uintptr_t w,bool b) noexcept{ShowWindow(reinterpret_cast<HWND>(w),b?SW_SHOW:SW_HIDE);return {};}
Status NativeOps::title(Platform&,std::uintptr_t w,std::string_view v) noexcept{Wide t;if(auto s=t.convert(v);!s)return s;return SetWindowTextW(reinterpret_cast<HWND>(w),t.p)?Status{}:last();}
Status NativeOps::poll(Platform&) noexcept {MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT){PostQuitMessage(static_cast<int>(m.wParam));break;}TranslateMessage(&m);DispatchMessageW(&m);}return {};}
void* NativeOps::connection(Platform& p) noexcept{return win(p).instance;}
}
