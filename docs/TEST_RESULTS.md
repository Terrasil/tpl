# Wyniki testów wykonanych w środowisku generowania

- Linux x86_64, AMD EPYC 9V74, GCC 14.2.0, CMake 3.31.6, libxcb 1.17.0.
- Release, C++23, domyślne optymalizacje Release CMake/GCC (-O3), bez LTO.
- Core CTest: PASS, trzy tryby zdarzeń, ponad 60 tys. sprawdzeń i operacji kontrolowanych przez CHECK. Test klawiszy, delt, rosnących buforów, 8 producentów x 1000 poleceń na tryb, błąd wrong_thread, błędne polecenia, 1024 wirtualne okna, shutdown/reinit, compile-time map i timeline.
- XCB smoke test przez Xvfb: PASS (create, title, resize, show/hide, destroy, shutdown). Bez rzeczywistego GPU, compositora Wayland lub fizycznych peryferiów.
- Debug headless: AddressSanitizer + UndefinedBehaviorSanitizer, CTest PASS. Nie jest to dowód braku wszystkich błędów; nie wykonano ThreadSanitizer.
- Domyślna konfiguracja C++26 z GCC 14.2: kompilacja podstawowej biblioteki i testów PASS (eksperymentalny tryb języka, bez P2996).
- Win32, Vulkan SDK, inne OS i architektury: niezweryfikowane.

## Mikrobenchmark rdzenia

9 prób po 1 mln syntetycznych raw_mouse eventów; mediany, min i max w ns/zdarzenie. Zegar pominięty przez dostarczenie znacznika czasu, brak realnego OS, brak SDL, bez publikacji snapshotu w pomiarze. Bufor zarezerwowany przed pomiarem. Wyniki nie reprezentują opóźnień urządzenia ani wydajności pełnej biblioteki. Nie porównywać bezpośrednio z SDL lub GLFW.

```
0 median 12.3537 ns/event; min 11.8773; max 14.625; retained 0
2 median 12.5428 ns/event; min 12.4222; max 17.5658; retained 0
1 median 13.5029 ns/event; min 13.2245; max 14.1853; retained 1000000

```
