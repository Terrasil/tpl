#pragma once
#include <tpl/platform.hpp>
namespace tpl::detail {
struct NativeOps {
    static void*& data(Platform& p) noexcept{return p.native_;}
    static Config config(Platform& p) noexcept{return p.config_;}
    static void bind(Platform& p,Window id,std::uintptr_t n) noexcept {if(auto* r=p.find(id))r->native=n;}
    static Window lookup(Platform& p,std::uintptr_t n) noexcept {for(auto& r:p.windows_.view())if(r.native==n)return r.state.id;return 0;}
    static void event(Platform& p,Event e) noexcept {auto s=p.emit(e);if(!s)p.sticky_=s;}
    static Status init(Platform&) noexcept;
    static void shutdown(Platform&) noexcept;
    static Result<std::uintptr_t> create(Platform&,Window,const WindowDesc&) noexcept;
    static Status destroy(Platform&,std::uintptr_t) noexcept;
    static Status resize(Platform&,std::uintptr_t,std::uint32_t,std::uint32_t) noexcept;
    static Status show(Platform&,std::uintptr_t,bool) noexcept;
    static Status title(Platform&,std::uintptr_t,std::string_view) noexcept;
    static Status poll(Platform&) noexcept;
    static void* connection(Platform&) noexcept;
};
}
