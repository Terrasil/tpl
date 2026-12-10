# tpl 0.1.0

Wersja fundamentowa / prototype, nie gotowy zamiennik SDL3. Biblioteka statyczna obsługi okien i wejścia, bez renderera. Kod natywny, bez SDL/GLFW. CMake domyślnie wybiera eksperymentalny tryb C++26; kod wersji 0.1 używa przenośnego podzbioru C++23. Nie zawiera jeszcze statycznej refleksji P2996. Nie ma gwarancji kompletności, wydajności ani gotowości produkcyjnej.

## Budowanie (GCC 16 / MinGW, Windows)

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DTPL_CXX_STANDARD=26
cmake --build build
ctest --test-dir build --output-on-failure
.\build\tpl_native_test.exe
.\build\tpl_bench.exe
```

Wybierz zainstalowany kompilator MinGW przez ustawienia toolchain CLion lub CMake. Opcjonalnie `-DTPL_LTO=ON`. Aby sprawdzić adapter Vulkan, ustaw `-DTPL_VULKAN=ON` i skonfiguruj dostęp do Vulkan SDK. Adapter używa nagłówków Vulkan, aplikacja dostarcza `vkGetInstanceProcAddr`. W środowisku testowym nie było MinGW, więc kod Win32 nie został skompilowany ani uruchomiony.

## Linux

Zależności: CMake >= 3.25, kompilator i biblioteka standardowa z `std::expected`, pkg-config, libxcb (nagłówki i biblioteka). Na Debianie typowo `libxcb1-dev`, `pkg-config`, `ninja-build`, opcjonalnie `xvfb`, `xauth`, `libvulkan-dev`.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DTPL_CXX_STANDARD=23
cmake --build build
ctest --test-dir build --output-on-failure
xvfb-run -a ./build/tpl_native_test
./build/tpl_bench
```

`-DTPL_XCB=OFF` buduje tylko headless na Unix. `-DTPL_TESTS=OFF -DTPL_BENCHMARKS=OFF -DTPL_EXAMPLES=OFF` wyłącza programy testowe. Opcja `TPL_NO_EXCEPTIONS` (domyślnie ON) dla GCC/Clang kompiluje samą bibliotekę bez wyjątków i RTTI. Użytkownik może ustawić `-march` / `-mtune` w swoim toolchain; biblioteka nie narzuca zestawu instrukcji ani fast-math. GCC -O3 automatycznie włącza wektoryzację loop i SLP. Nie ma intrinsics ani assemblera.

## Integracja z silnikiem

```cmake
add_subdirectory(tpl)
target_link_libraries(MyEngine PRIVATE tpl::tpl)
```

```cpp
#include <tpl/platform.hpp>
// ...
tpl::Platform platform; // stack-first: wewnętrzne bufory inline
if (auto s = platform.init(); !s) { /* własna obsługa błędu */ return 1; }
auto result = platform.create({.title="Tale Engine", .width=1920, .height=1080});
if (!result) { (void)platform.shutdown(); return 1; }
auto window = *result;
for (;;) {
    if (!platform.begin_frame() || !platform.poll()) break;
    auto state = platform.state(window);
    if (!state || state->close_requested) break;
    // render Vulkan; obsługa platform.events() i state->input
}
// Najpierw zniszcz swapchain i powierzchnię Vulkan.
(void)platform.shutdown();
```

`begin_frame()` zeruje delty i opróżnia zdarzenia poprzedniej klatki; `poll()` wykonuje oczekujące polecenia, pobiera zdarzenia natywne i publikuje kopię stanu. Wywołuj begin_frame na początku, przed innymi operacjami, których zdarzenia chcesz zachować. Widoki zdarzeń są ważne tylko do następnej mutacji przez wątek właściciela. `state()` odczytuje bieżący stan na wątku właściciela, `snapshot()` kopię z ostatniego poll z dowolnego wątku. `post()` umożliwia asynchroniczne zlecenie resize/show/hide/destroy/request_close przez wiele wątków; właściciel musi wywołać poll. Zwrócenie sukcesu z post oznacza przyjęcie polecenia, nie wykonanie; błędy wykonania pojawiają się jako command_failed. Brak automatycznego wakeup, ticketów i synchronicznego cross-thread dispatch. Wersja 0.1 nie ma osobnego trybu jednowątkowego eliminującego wszystkie blokady. Nie wolno równolegle inicjalizować, zamykać i niszczyć obiektu; właściciel zapewnia zakończenie pracy producentów przed zmianami cyklu życia. `events()`, `backend()`, `native_handle()` są przewidziane dla właściciela (nie są uniwersalnie thread-safe). Błąd wrong_thread jest zwracany bez popupa, tekstowego logowania ani asercji. Brak automatycznego zwalniania okien przy destrukcji Platform; wywołanie shutdown jest obowiązkowe. Bufory wewnętrzne zwalniają własną pamięć w destruktorach.

Stan i zdarzenia: key code jest kodem natywnym X11 albo Win32, a nie wspólnym scancode. Win32 text dostarcza jednostki UTF-16 (bez składania par i IME). Scroll: jednostki Windows 120 na skok, XCB core przyciski 4–7. Raw Input Win32 ograniczony do względnej myszy; XCB raw_mouse zwraca unsupported. W tej wersji wymiary 1–32767 ze względu na wspólny bezpieczny zakres implementacji, do rozszerzenia per backend. Bufory zdarzeń, okien i poleceń rosną na żądanie, bez ustalonej maksymalnej liczby; w przypadku OOM operacja zwraca błąd. Domyślna pojemność inline nie jest limitem. Natywne API i XCB mogą samodzielnie alokować pamięć; brak gwarancji zero-allocation dla całego stosu. Wewnętrzne mutexy per instancja, nie globalne; katastrofalne błędy blokady systemowej nie są obsługiwalne w trybie noexcept. Windows: używaj jednej instancji backendu per proces; rejestracja Raw Input ma zakres procesu. Współbieżne niszczenie surface/window niedozwolone.

## Vulkan

```cpp
#include <tpl/vulkan.hpp>
auto extensions = tpl::vulkan::required_extensions(platform.backend());
// Włącz rozszerzenia przy tworzeniu VkInstance; sprawdź ich dostępność.
auto native = platform.native_handle(window);
// Po sprawdzeniu native:
auto surface = tpl::vulkan::create_surface(*native, instance, vkGetInstanceProcAddr);
```

Nie tworzy instancji, urządzenia ani swapchaina. Surface należy do aplikacji; zniszcz go przed oknem lub zamknięciem połączenia. Headless surface jest opcjonalny i zależy od sterownika (można renderować offscreen bez surface). WSI nie wymaga konkretnie Vulkan 1.4; renderer odpowiada za wymagane możliwości urządzenia. Adapter napisano zgodnie z interfejsem Khronos, ale nie skompilowano go tutaj z powodu braku nagłówków Vulkan SDK.

## Stan prac

Zobacz `docs/STATUS.md` oraz `docs/TEST_RESULTS.md`. Nie należy traktować niezaimplementowanych pozycji jako funkcji biblioteki.
