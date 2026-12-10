#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <mutex>
#include <new>
#include <span>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <algorithm>

namespace tpl {
enum class Backend : std::uint8_t { automatic, headless, win32, xcb, wayland, cocoa };
enum class Error : std::uint8_t { none, not_initialized, already_initialized, unsupported, wrong_thread, invalid_argument, invalid_window, out_of_memory, native_failure, id_exhausted };
struct Status { Error code{}; std::int64_t native{}; constexpr explicit operator bool() const noexcept { return code == Error::none; } };
template<class T> using Result = std::expected<T, Status>;
using Window = std::uint64_t;
enum class EventType : std::uint8_t { close_requested, resized, moved, focus_gained, focus_lost, key_down, key_up, mouse_move, mouse_down, mouse_up, scroll, raw_mouse, text, command_failed };
struct Event { EventType type{}; Window window{}; std::uint64_t time_ns{}; std::int32_t a{},b{}; std::uint32_t code{}; std::int64_t native{}; };
static_assert(std::is_trivially_copyable_v<Event>);
enum class EventMode : std::uint8_t { state, events, hybrid };
struct Input { std::array<std::uint64_t,8> keys{}; std::uint32_t buttons{}; std::int32_t x{},y{}; std::int64_t dx{},dy{},wheel_x{},wheel_y{}; bool focused{};
    [[nodiscard]] constexpr bool key(std::uint32_t k) const noexcept { return k<512 && (keys[k/64] & (std::uint64_t{1}<<(k%64))); }
};
struct WindowDesc { std::string_view title="tpl"; std::uint32_t width=1280,height=720; bool visible=true,resizable=true; };
struct WindowState { Window id{}; std::uint32_t width{},height{}; bool close_requested{},visible{}; Input input{}; };
struct NativeHandle { Backend backend{}; void* connection{}; std::uintptr_t window{}; };
struct Config { Backend backend=Backend::automatic; EventMode event_mode=EventMode::hybrid; std::size_t event_reserve=256,window_reserve=4,command_reserve=64; bool raw_mouse=false; };
enum class CommandType : std::uint8_t { resize, show, hide, destroy, request_close };
struct Command { CommandType type{}; Window window{}; std::uint32_t width{},height{}; };
namespace detail {
// No throwing allocation, no fixed capacity. Allocates only on growth.
template<class T, std::size_t Inline=0> requires std::is_trivially_copyable_v<T>
class Buffer {
    std::array<T,Inline> inline_{}; T* p_=inline_.data(); std::size_t size_{},cap_=Inline;
    bool local() const noexcept {return p_==inline_.data();}
public:
    Buffer()=default; Buffer(const Buffer&)=delete; Buffer& operator=(const Buffer&)=delete;
    ~Buffer(){ if(!local())delete[] p_; }
    bool reserve(std::size_t n) noexcept {
        if(n<=cap_) return true;
        if(n>static_cast<std::size_t>(PTRDIFF_MAX)/sizeof(T)) return false;
        auto* p=new(std::nothrow) T[n]; if(!p) return false;
        if(size_) std::copy_n(p_,size_,p); if(!local())delete[] p_; p_=p;cap_=n;return true;
    }
    bool push(T t) noexcept { if(size_==cap_){ auto n=cap_>std::numeric_limits<std::size_t>::max()/2?cap_+1:std::max<std::size_t>(8,cap_*2);if(n<=cap_||!reserve(n))return false;} p_[size_++]=t; return true; }
    void clear() noexcept {size_=0;} void erase(std::size_t i) noexcept {if(i<size_){p_[i]=p_[--size_];}}
    std::span<T> view() noexcept {return {p_,size_};} std::span<const T> view() const noexcept {return {p_,size_};}
    std::size_t size() const noexcept{return size_;} T& operator[](std::size_t i) noexcept{return p_[i];}
    void swap(Buffer& b) noexcept {
        if(this==&b)return;
        if(local()&&b.local()){for(std::size_t i=0;i<std::max(size_,b.size_);++i)std::swap(inline_[i],b.inline_[i]);std::swap(size_,b.size_);return;}
        if(!local()&&!b.local()){std::swap(p_,b.p_);std::swap(size_,b.size_);std::swap(cap_,b.cap_);return;}
        if(!local()){b.swap(*this);return;}
        std::copy_n(p_,size_,b.inline_.data());p_=b.p_;cap_=b.cap_;b.p_=b.inline_.data();b.cap_=Inline;std::swap(size_,b.size_);
    }
};
struct Record { WindowState state{}; std::uintptr_t native{}; };
struct NativeOps;
}
class Platform {
    friend struct detail::NativeOps;
    Config config_{}; Backend backend_=Backend::headless; bool initialized_{};
    std::thread::id owner_{}; Window next_=1; void* native_{};
    detail::Buffer<detail::Record,4> windows_; detail::Buffer<Event,256> events_;
    detail::Buffer<Command,64> pending_,draining_; std::mutex command_mutex_;
    std::mutex snapshot_mutex_; detail::Buffer<WindowState,4> snapshots_;
    bool accepting_{}; Status sticky_{};
    detail::Record* find(Window) noexcept;
    Status check() const noexcept;
    Status publish() noexcept;
    Status emit(Event) noexcept;
    Status execute(Command) noexcept;
public:
    Platform()=default; Platform(const Platform&)=delete; Platform& operator=(const Platform&)=delete;
    // Explicit shutdown on owner thread is required before destruction.
    ~Platform()=default;
    [[nodiscard]] Status init(Config={}) noexcept;
    [[nodiscard]] Status shutdown() noexcept;
    [[nodiscard]] Result<Window> create(WindowDesc={}) noexcept;
    [[nodiscard]] Status destroy(Window) noexcept;
    [[nodiscard]] Status resize(Window,std::uint32_t,std::uint32_t) noexcept;
    [[nodiscard]] Status show(Window,bool=true) noexcept;
    [[nodiscard]] Status title(Window,std::string_view) noexcept;
    [[nodiscard]] Status begin_frame() noexcept;
    [[nodiscard]] Status poll() noexcept;
    // Owner-thread view: invalidated by next mutating owner call.
    [[nodiscard]] std::span<const Event> events() const noexcept {return events_.view();}
    [[nodiscard]] Result<WindowState> state(Window) noexcept;
    [[nodiscard]] Result<NativeHandle> native_handle(Window) noexcept;
    [[nodiscard]] Backend backend() const noexcept {return backend_;}
    // Thread-safe; enqueue only. Completion/failure observed by owner in poll().
    [[nodiscard]] Status post(Command) noexcept;
    // Thread-safe copy of last published state. No borrowed pointers.
    [[nodiscard]] Result<WindowState> snapshot(Window) noexcept;
    // Synthetic input for deterministic headless tests, owner only.
    [[nodiscard]] Status inject(Event) noexcept;
};
[[nodiscard]] constexpr std::string_view error_name(Error e) noexcept {
    switch(e){case Error::none:return "none";case Error::not_initialized:return "not_initialized";case Error::already_initialized:return "already_initialized";case Error::unsupported:return "unsupported";case Error::wrong_thread:return "wrong_thread";case Error::invalid_argument:return "invalid_argument";case Error::invalid_window:return "invalid_window";case Error::out_of_memory:return "out_of_memory";case Error::native_failure:return "native_failure";case Error::id_exhausted:return "id_exhausted";}return "unknown";
}
// Pure compile-time event policy; useful in custom pipelines, no runtime dispatch.
template<EventMode M, EventType E> inline constexpr bool retain_event = M==EventMode::events || E==EventType::close_requested || E==EventType::resized || E==EventType::moved || E==EventType::focus_gained || E==EventType::focus_lost || E==EventType::text || E==EventType::command_failed || (M==EventMode::hybrid && (E==EventType::key_down || E==EventType::key_up || E==EventType::mouse_down || E==EventType::mouse_up));
}
