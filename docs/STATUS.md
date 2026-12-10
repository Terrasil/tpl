# Stan implementacji 0.1.0

| Obszar | Stan |
|---|---|
| Headless | Zaimplementowany i przetestowany na x86-64 Linux |
| X11/XCB | Zaimplementowane podstawy, smoke test Xvfb |
| Win32 | Kod podstawowy (okno, zdarzenia, względny Raw Input), niekompilowany tutaj |
| Wayland | Niezaimplementowany; enum zwraca unsupported |
| Cocoa/AppKit | Niezaimplementowany; enum zwraca unsupported |
| BSD/SteamOS | XCB potencjalnie przenośny; bez testów na tych systemach |
| x86, ARM32, ARM64, RV32, RV64 | Przenośny kod C++, bez cross-build i testów |
| Vulkan WSI | Nagłówek Win32/XCB/headless, niekompilowany z SDK tutaj |
| Multiwindow | Wiele rekordów, rosnący bufor; headless test 1024 okien |
| Okno | Create, destroy, resize, show/hide, title, close request; brak zaawansowanego fullscreen/DPI/HDR |
| Input | Klawisze, mysz, scroll, fokus, stan i zdarzenia; native code, brak kompletnego IME |
| Tryby zdarzeń | State, Events, Hybrid; konfiguracja runtime |
| Threading | MPSC przez mutex per instancja, snapshot przez mutex; brak dedykowanego wątku i automatycznego dispatch wszystkich funkcji |
| Pamięć | Stack-first inline + wzrost na stertę; bez testu licznika alokacji, brak caller-owned allocator |
| Error handling | Status, std::expected, native code, bez popupów |
| Compile-time | ActionMap, retain_event, CursorAnimation, tablice rozszerzeń |
| Refleksja P2996 | Brak; C++26 tryb kompilatora, kod jest podzbiorem C++23 |
| Kursory | Algorytm harmonogramu klatek, hotspot i uchwyty caller-owned; brak natywnego tworzenia/ustawiania/animowania |
| Gamepad / HID / haptic / joystick / sensory | Brak |
| Display / DPI / HDR / VRR | Brak |
| Clipboard / Drag & Drop / Tray / dialogs / accessibility | Brak |
| Touch / Pen | Brak |
| Input recording/replay | Syntetyczne inject dla headless; brak formatu nagrania i odtwarzacza |
| AutoVec | Przenośny kod bez ręcznego SIMD; brak analizy asemblera i dowodu wektoryzacji ścieżki zdarzeń |
| Benchmark SDL/GLFW/SFML | Brak; benchmark jedynie własnego rdzenia |

## Następne kroki w celu osiągnięcia pełnej specyfikacji

1. Zweryfikować Win32 i Vulkan na GCC 16.2 MinGW z rzeczywistym GPU, obsłużyć DPI awareness, Unicode/IME, resize/focus/fullscreen, znormalizowane scancode, Raw Input batch, kontrolery i native cursors.
2. Wprowadzić wybór backendu Linux XCB/Wayland runtime; Wayland xdg-shell, wl_seat, xkbcommon, protokoły relative-pointer/pointer-constraints/fractional-scale i data-device. XCB rozbudować o XKB, XI2, RandR, kursory i EWMH.
3. Cocoa: Objective-C++ bridge, AppKit main runloop, GameController, CoreGraphics, CAMetalLayer i Vulkan portability.
4. Zaimplementować system urządzeń, HID, kontrolery i haptics, monitorowanie zmian urządzeń, schowek, kursory, gesty, dodatkowe funkcje według ustalonego zakresu.
5. Zastąpić runtime mode przez kompozycję compile-time i P2996 tam, gdzie pomiary potwierdzą korzyści; generowany fallback dla innych kompilatorów. Rozdzielić API owner/async; dodać ticket, wakeup, weryfikację bezpieczeństwa i kolejki bez blokad po pomiarach. Zapewnić konfigurowalną pamięć caller-owned.
6. Testy per backend i architektura, w tym testy sterowników, IME, hotplug, wielu okien oraz współbieżności; porównywalne testy SDL3 i GLFW (jednakowe semantyki, konfiguracja i środowisko).

Źródła API: https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html ; https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-destroywindow ; https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getrawinputdata . Kod projektu jest nowy; nie zawiera skopiowanego kodu SDL.
