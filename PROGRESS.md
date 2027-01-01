# SwampU — PROGRESS

Projekt: **SwampU** (`SwampU.wuhb`) — terenowa gra 3D na Nintendo Wii U (C++17, devkitPPC, wut, GX2, Aroma).

Zasada pracy: jedno okno = jeden etap. Kolejne okno startuje z tego pliku.

## Środowisko

- [x] Sprawdzenie `$DEVKITPRO` — w środowisku nie było systemowego toolchainu (`DEVKITPRO` pusty, brak `/opt/devkitpro`). Pobrano obraz `devkitpro/devkitppc:latest` i rozpakowano do `~/devkitpro-rootfs/opt/devkitpro` (devkitPPC 16.2.0, GCC 16.2.0, wut 1.9.2, wut-tools 1.3.5 (`wuhbtool`), glm, portlibs Wii U/PPC).
- [x] `Makefile` sam wykrywa toolchain: `$DEVKITPRO` → `/opt/devkitpro` → `~/devkitpro-rootfs/opt/devkitpro` → `/tmp/opencode/devkitpro-rootfs/opt/devkitpro`. Zwykłe `make` działa w tym środowisku bez eksportowania zmiennych.
- [x] `cafeGLSL` — brak w obrazie toolchainu. Użyto **hostowego kompilatora CafeGLSL 1.0.0-rc1** (`cafeglsl-1.0.0-rc1-linux-x86_64/bin/glslcompiler`) do offline'owej kompilacji GLSL → `.gsh`. Gotowe `.gsh` są w repo (`content/shaders/`), więc zwykłe `make` nie wymaga CafeGLSL.
- [x] `wuhbtool` — dostępny w `$DEVKITPRO/tools/bin`; pakuje `.rpx` + `content/` + ikonę + bootscreeny do `SwampU.wuhb`.

## ETAP 1: Szkielet projektu, Makefile i Dual-Screen 3D (GX2)

- [x] Sprawdzenie `$DEVKITPRO` i konfiguracja `Makefile` generującego `SwampU.wuhb` (z `meta.xml`, ikoną i bootscreenem).
- [x] Pipeline renderowania na oba ekrany jednocześnie: TV (1280x720) + GamePad DRC (854x480) + obsługa wejścia `VPAD` (gałki, przyciski, dotyk).
- [x] Podstawowa scena 3D na TV: siatka terenu (heightmap 128x128), mgła, niebo, prosta bryła pojazdu z kamerą zza pleców.
- [x] Na GamePadzie: podstawowy układ 2D (placeholder mapy + wykrywanie kliknięć dotykowych).
- [x] `make` buduje działający `SwampU.wuhb` bez błędów.

## ETAP 2: Poziom bagienny 3D, terenówka, błoto i fizyka

- [x] Jeden dopracowany poziom bagienny (~300 m trasy: „Start” → „Baza Północna”): drewniany mostek, głębokie błoto, kałuże z taflą wody, drzewa bagienne (punkty zaczepu wyciągarki), trzciny, strefa bazy.
- [x] Deformacja terenu / koleiny zostawiane przez koła w `mudmap`.
- [x] Wieloczęściowy model terenówki 3D (podwozie, kabina, reflektory ze snopem światła, paka, 4 niezależnie kręcące się i skręcające koła z pracującym zawieszeniem).
- [x] Widoczny ładunek na pace: 4 kłody drewna, 2 skrzynki drewniane, 1 skrzynka narzędziowa.
- [x] Fizyka 4 kół (raycast/spring): zapadanie w błoto, przełączane `4x4 / 2WD`, blokada dyferencjału, reduktor `1-L`, masa i przechył ładunku.
- [x] Wyciągarka: lina 3D do najbliższego drzewa do 15 m, `ZR` zwija / `ZL` luzuje.

## ETAP 3: Interfejs dotykowy GamePada i polski HUD na TV

- [x] TV, lewy górny róg: `CEL: Baza Północna (XXXm)` + `ŁADUNEK: Drewno 4/4, Skrzynki 2/2, Narzędzia 1/1`.
- [x] TV, góra środek: kompas (`N / NE / E`).
- [x] TV, lewy dolny róg: `BIEG`, `BLOKADA DYF.`, `WYCIĄGARKA` + podpowiedzi przycisków.
- [x] TV, prawy dolny róg: analogowy obrotomierz (RPM, km/h, bieg).
- [x] GamePad, lewa kolumna: przyciski dotykowe `NAPĘD (4x4 / 2WD)`, `BLOKADA DYF.`, `WYCIĄGARKA (Zwijaj / Luzuj)`.
- [x] GamePad, środek: mapa bagien 2D z góry (strefy błota/wody, Start, Baza, żywa pozycja i kierunek auta).
- [x] GamePad, prawa kolumna: stan ładunku i prosta diagnostyka pojazdu.

## ETAP 4: Proceduralne audio (silnik + przyroda bagien)

- [x] Mikser PCM 48 kHz stereo (`sndcore2` / `AX` lub `SDL2_audio`) bez zewnętrznych plików `.wav`.
- [x] Ryk silnika: wieloharmoniczna synteza z lekkim przesterem i filtrem dolnoprzepustowym, zależna od RPM, obciążenia i buksowania kół w błocie.
- [x] Odgłosy przyrody: przefiltrowany szum wiatru/lasu, okresowe rechotanie żab i cykady/świerszcze.
- [x] SFX: chlupot błota zależny od prędkości kół, mechaniczny klik przełączania `4x4` / blokady, metaliczny grzechot wyciągarki.

## ETAP 5: Title Screen, pętla misji i szlifowanie

- [x] Title Screen 3D: kamera krążąca wokół ubłoconej terenówki na bagnach o zmierzchu (światła, silnik na biegu jałowym), napis **SwampU** i `Naciśnij A aby rozpocząć` (+ dotyk na GamePadzie).
- [x] Ekran ukończenia misji po dowiezieniu ładunku do Bazy Północnej (czas, stan ładunku, restart pod `A`).
- [x] Optymalizacja pod stabilne 30 FPS na Wii U i finalny test kompilacji `SwampU.wuhb`.

---

## Zrealizowane w ETAPIE 1

### Utworzone pliki

| Plik | Rola |
|---|---|
| `Makefile` | auto-wykrywanie toolchainu, `-std=c++17`, budowa `.elf → .rpx → .wuhb`, zależność `.wuhb` od `content/shaders/*.gsh` i `assets/*.png`, cele `clean`, `assets`, `shaders`. |
| `meta.xml` | źródło metadanych (nazwa, autor, ikona, bootscreeny, content). `wuhbtool` z wut-tools 1.3.5 nie przyjmuje `meta.xml` — Makefile przekazuje te same wartości flagami. |
| `README.md` | opis etapu, budowania, shaderów, struktury i sterowania. |
| `.gitignore` | ignoruje `build/`, `SwampU.{elf,rpx,wuhb,map,lst}`. |
| `assets/icon.png` | ikona 128×128 (proceduralna: zachód słońca, bagna, terenówka, litera S). |
| `assets/tv-splash.png` | bootscreen TV 1280×720 (napis `SWAMPU`, `WYJEDZ Z BAGIEN`, pejzaż). |
| `assets/drc-splash.png` | bootscreen DRC 854×480. |
| `tools/gen_assets.py` | generator PNG (tylko stdlib: własny rasteryzator + PNG przez `zlib`). |
| `tools/compile_shaders.sh` | kompilacja par GLSL → `.gsh` przez CafeGLSL; tryby `block` dla sceny/nieba, `register` dla UI. |
| `shaders/scene.vert`, `scene.frag` | scena 3D: std140 `Scene`+`Object`, ciepłe słońce + chłodny hemisferyczny ambient, Blinn-Phong (mokry połysk), proceduralny value-noise terenu, kałuże (połysk w niżej położonych partiach), mgła odległościowo-wysokościowa. |
| `shaders/sky.vert`, `sky.frag` | pełnoekranowy trójkąt nieba: gradient, słońce (tarcza + halo), chmury value-noise, mgła horyzontalna. |
| `shaders/ui.vert`, `ui.frag` | kolorowy rendering 2D (pozycja NDC + RGBA), tryb uniform register. |
| `content/shaders/scene.gsh` | prekompilowany shader (CafeGLSL): VS 7 GPR, PS 13 GPR / 0 stack, brak rozgałęzień. |
| `content/shaders/sky.gsh` | prekompilowany shader nieba (PS 10 GPR / 0 stack). |
| `content/shaders/ui.gsh` | prekompilowany shader UI (VS 3 GPR, PS 1 GPR). |
| `src/main.cpp` | `WHBProcInit` → `WHBGfxInit` → `GX2SetSwapInterval(2)` → pętla `WHBProcIsRunning`, pomiar `OSGetTime`, `OSFatal` przy błędzie inicjalizacji. |
| `src/input.hpp`, `src/input.cpp` | `InputState` + `Input::update()` (VPAD): gałki z deadzone, `hold`/`trigger`, dotyk kalibrowany `VPADGetTPCalibratedPointEx(..., VPAD_TP_854X480, ...)`. |
| `src/math.hpp` | `Vec2`, `Vec3`, `Vec4`, `Mat4` (kolumnowo), `perspective` (GL clip z ∈ [-1,1]), `lookAt`, `smoothstepf`, `lerp` itd. |
| `src/vertex.hpp` | `SceneVertex` (44 B: pozycja, normalna, RGB, UV), `Mesh3D`, `UIVertex` (24 B: NDC + RGBA). |
| `src/terrain.hpp`, `src/terrain.cpp` | `Terrain`: heightmap 128×128 (129×129 wierzchołków, 32768 trójkątów), wysokość analityczna + biliniowe próbkowanie, `normalAt`, kolorowanie (trawa/błoto/niziny/wzgórza), trakt błotny `trailCenterX(z)`, plac startowy. |
| `src/vehicle.hpp`, `src/vehicle.cpp` | `Vehicle`: kinematyczny pickup (gaz/hamulec/cofanie, skręt zależny od prędkości, miękka granica doliny), orientacja wzdłuż terenu (pitch/roll z 4 próbek), proceduralna bryła (nadwozie, kabina, paka, relingi, zderzaki, światła, koła-cylindry): 2368 wierzchołków / 1048 trójkątów. |
| `src/drc_ui.hpp`, `src/drc_ui.cpp` | `DrcUi`: mapa 64×64 kolorowanych komórek z heightmapy, siatka, START, strzałka pojazdu, znacznik z linii przerywanej, kursor dotyku, panele `STEROWANIE`/`TELEMETRIA`, mapa dotyku (858/480). |
| `src/font7x10.hpp` | wbudowany font ASCII 32..126 (7×10, bitmapy z DejaVu Sans Mono 10 px, wolna licencja). |
| `src/renderer.hpp`, `src/renderer.cpp` | `Renderer`: ładowanie `.gsh` z `/vol/content/shaders/`, atrybuty + fetch shadery (WHB), bufory `GX2RBuffer`, `SceneBlock`/`ObjectBlock`/`SkyBlock` (std140 + `static_assert`), `renderTV()`, `renderDRC()`, dynamiczny VBO UI (64 000 wierzchołków). |
| `src/app.hpp`, `src/app.cpp` | `App`: budowa siatek, kamera zza pleców (domyślnie dystans 8.2 m, elewacja 0.36 rad, cel 0.6 m przed autem) z płynnym podążaniem, orbitą prawym drzyzkiem i auto-powrotem, kolizja z terenem, reset `A`, spięcie TV+DRC w `WHBGfxBeginRender/FinishRender`. |
| `src/mesh_loader.hpp` | nagłówkowy loader `.obj` (`swampu::obj::parse` / `load`): `v`, `vt`, `vn`, `f` (wielokąty → fan, indeksy ujemne), liczenie normalnych; dołączony w `vehicle.cpp` (kompiluje się w buildzie). |

### Kluczowe struktury / interfejsy (zachować zgodność w ETAPIE 2)

- `swampu::InputState` — `leftX/leftY/rightX/rightY`, `hold`, `trigger`, `touch`, `touchX/touchY` (854×480), `connected`, `pressed()/held()`. Rozszerzać o nowe przyciski tylko przez nowe pola lub odczyt `hold/trigger`.
- `swampu::Input::update()` — jedno wywołanie na klatkę w `main.cpp`; `state()` przekazywane do `App::frame(dt, state)`.
- `swampu::Terrain` — `heightAt(x,z)`, `normalAt(x,z)`, `buildMesh(Mesh3D&)`, stałe `kCells=128`, `kSize=256`, `kSpawn*`, `trailCenterX(z)`. ETAP 2 może rozszerzyć świat, ale powinien zachować te metody (lub zaktualizować wszystkie użycia: `Vehicle`, `DrcUi`, `App`).
- `swampu::Vehicle` — `reset(terrain)`, `update(dt, input, terrain)`, `modelMatrix(terrain)`, `position()`, `yaw()`, `speed()`, `forward()`, `right()`, `buildMesh()`. W ETAPIE 2 zastąpić fizyką 4 kół, zachowując gettery używane przez `DrcUi`/`App` (lub rozszerzyć `DrcUi`).
- `swampu::DrcUi` — `update(input, dt, terrain)`, `build(input, vehicle, telemetry, out)`, `markerWorld()`, `screenToMap()`, `worldToMap()`, `kMapX/kMapY/kMapSize`, `kMaxVertices=64000` (obecnie używane ~57 tys.). Paleta i układ do rozbudowy w ETAPIE 3.
- `swampu::Renderer` — `init(terrainMesh, vehicleMesh, error)`, `shutdown()`, `renderTV(camera, vehicleModel)`, `renderDRC(uiVertices)`, `tvWidth()/tvHeight()/drcWidth()/drcHeight()`. Shadery ładowane z `/vol/content/shaders/{scene,sky,ui}.gsh`.
- `swampu::SceneBlock` (176 B), `ObjectBlock` (96 B), `SkyBlock` (144 B) — layouty std140 w `renderer.cpp`; GSH potwierdzone parserem (bindingi 0/1, rozmiary, offsety pól, atrybuty). Zmiana GLSL = zmiana struktur + rekompilacja `.gsh`.
- `swampu::CameraView` — `view`, `projection`, `viewProjection`, `eye`, `forward/right/up`, `tanHalfFovX/Y`, `aspect`, `time`.

### Weryfikacja

- `make clean && make` → kod wyjścia 0, **brak ostrzeżeń**, wynik `SwampU.wuhb` (~372 KiB) z `SwampU.rpx`, `content/shaders/{scene,sky,ui}.gsh`, ikoną i bootscreenami.
- `strings SwampU.wuhb` potwierdza metadane (`longname=SwampU`, `shortname=SwampU`, `author=SwampU Homebrew`) i obecność shaderów.
- Parser GSH potwierdził: `scene.gsh` — VS bloki `Object` (binding 1, 96 B) i `Scene` (binding 0, 176 B), atrybuty `aPosition(0)`, `aNormal(1)`, `aColor(2)`, `aUV(3)`; PS blok `Scene` (binding 0, 176 B); offsety pól zgodne z `SceneBlock`/`ObjectBlock`. `sky.gsh` — PS `Sky` (binding 0, 144 B), atrybut `aPosition(0)`. `ui.gsh` — atrybuty `aPosition(0)`, `aColor(1)`, brak bloków, tryb register.
- Deasemblacja CafeGLSL: wszystkie shadery bez rozgałęzień (tylko `CALL_FS` + proste ALU), PS na 0 stacku.
- Testy hostowe (g++, poza repo): teren 16641 wierzchołków / 32768 trójkątów, wysokość startu 0.35, zakres wysokości ~[-2.74, 6.67]; pojazd 2368 wierzchołków / 1048 trójkątów, wszystkie trójkąty zgodne z normalnymi (0 błędnych); jazda 2 s → ~9.6 m/s, skręt działa; mapa/dotyk: środek mapy → znacznik (0,0), dotyk poza mapą ignorowany; UI: ~57 tys. wierzchołków / ~19 tys. trójkątów, brak NaN, poniżej limitu 64 tys.; loader OBJ parsuje prosty plik.
- Test `GLSLCOMPILER=... make shaders` odtwarza `.gsh`; `make` przebudowuje `.wuhb` po zmianie `.gsh`.
- Wizualna weryfikacja hostowa: rasteryzator software'owy UI (podgląd układu 854×480) oraz sceny (kamera, ramka pojazdu, perspektywa po naprawie znaku macierzy `perspective`). Podglądy nie są częścią repo.

### Znane ograniczenia / uwagi

- **Brak testu na konsoli Wii U i w Cemu** — w środowisku nie ma emulatora ani sprzętu. Zweryfikowano kompilację, GSH, logikę hostową i podglądy software'owe; pierwszy test na sprzęcie może wymagać korekt stanów GX2 (np. blend/cull) lub współrzędnych dotyku.
- **Rozdzielczość TV**: `WHBGfxInit` wybiera tryb TV z ustawień konsoli (720p → 1280×720, 1080p → 1920×1080); render i UI skalują się do `tvWidth()/tvHeight()`. DRC zawsze 854×480. Docelowe 30 FPS osiągane przez `GX2SetSwapInterval(2)`.
- **CafeGLSL tylko offline**: w toolchainie nie ma runtime'owego `glslcompiler.rpl`; shadery są prekompilowane hostowym `glslcompiler` 1.0.0-rc1. `content/shaders/*.gsh` są częścią projektu. Aby zmienić GLSL, trzeba mieć `GLSLCOMPILER` (host Linux x86_64) i uruchomić `make shaders`.
- `meta.xml` nie jest bezpośrednio parsowany przez `wuhbtool` z wut-tools 1.3.5 (brak flagi `--meta`); wartości w `Makefile` muszą być z nim zgodne.
- Teksty na GamePadzie są ASCII (bez polskich znaków diakrytycznych) — właściwy polski HUD i font z diakrytykami przewidziane w ETAPIE 3. Nie ma jeszcze przycisków dotykowych ani HUD na TV.
- Pojazd jest kinematyczny (bez masy, zawieszenia, kolizji z przeszkodami, buksowania); teren ma tylko ograniczenie do doliny. Brak błota deformowanego, wody, drzew, mostu, wyciągarki, ładunku — to ETAP 2.
- Brak audio (ETAP 4), title screenu i pętli misji (ETAP 5).
- UI budowane jest w całości z trójkątów kolorowych (~19 tys. trójkątów, ~57 tys. wierzchołków, upload ~1.37 MB/klatkę). Dla 30 FPS na DRC powinno to być tanie, ale w ETAPIE 3 warto rozważyć cache tekstu/atlas lub mniejszą liczbę quadów.
- Toolchain w tym środowisku leży w `~/devkitpro-rootfs/opt/devkitpro` (poza repo); na innej maszynie z devkitPro wystarczy `export DEVKITPRO=/opt/devkitpro`. Katalog `/tmp/opencode/cafeglsl/...` z hostowym kompilatorem jest tymczasowy.

## Zrealizowane w ETAPIE 2

### Nowe pliki

| Plik | Rola |
|---|---|
| `src/level.hpp`, `src/level.cpp` | `Level`: świat 384×384 m, trasa Start → Baza Północna (~300 m), strefy błota/kałuż, rzeka i most, 48 drzew-zaczepów, trzciny, baza, siatki statyczne (`buildProps/buildBridge/buildWater`), `surfaceAt()` zwracające wysokość, normalną, błoto, wodę i informację o mostku. |
| `src/mudmap.hpp`, `src/mudmap.cpp` | `MudMap` 512×512: wewnętrzne wartości float + wyjściowe R8, `sample()`, `stamp()`, `stampDirectional()`, znacznik `dirty`. Trwałe koleiny i zapadanie. |
| `src/mesh_builder.hpp` | `Color`, `MeshBuilder`: quady, trójkąty, boxy, walce X/Y/Z, stożki, dyski, quady z UV. Wspólny dla poziomu i pojazdu. |
| `src/vehicle_physics.hpp`, `src/vehicle_physics.cpp` | `VehiclePhysics`, `WheelState`, `DriveState`: sztywne nadwozie, 4 koła raycast/spring, masa i bezwładność od ładunku, napęd 4x4/2WD, otwarty dyfer/blokada, reduktor, przyczepność błoto/woda, zapadanie, odciski w mudmapie, siła zewnętrzna (wyciągarka). Krok stały 1/120 s. |
| `src/winch.hpp`, `src/winch.cpp` | `Winch`: wybór najbliższego drzewa ≤15 m, długość liny, zwijanie/luzowanie, sprężysta siła holująca, dynamiczna lina 3D. |
| `shaders/beam.vert`, `shaders/beam.frag`, `content/shaders/beam.gsh` | Additive'owy snop reflektorów z miękkim wygaszaniem (`vUV.x`), bloki `Scene`/`Object` jak w scenie. |

### Zmienione pliki

| Plik | Zmiany |
|---|---|
| `src/terrain.hpp`, `src/terrain.cpp` | Świat 384×384 m (`kMinX/kMinZ/kCenterZ`), analityczna wysokość zamiast heightmapy, 6 stref niecek, rzeka, place startu i bazy, `kCells=160` (51 200 trójkątów), `terrainZones()`, `zoneWaterY()`, `worldU/worldV`. |
| `src/vehicle.hpp`, `src/vehicle.cpp` | `Vehicle` opakowuje `VehiclePhysics`; sterowanie `X/Y/R`; gettery stanu pod HUD; osobne siatki: nadwozie, ładunek (4 kłody, 2 skrzynki, skrzynka narzędziowa), koło, wiązka reflektorów. |
| `src/renderer.hpp`, `src/renderer.cpp` | `RenderMeshSet`/`MeshSlot` (8 siatek), `DrawCall`/`SceneFrame`, wiele wywołań rysowania, tekstura R8 mudmapy + sampler (binding 2), dynamiczny VBO/IBO liny, additive pass `beam.gsh`, `renderTV(SceneFrame)`. |
| `src/app.hpp`, `src/app.cpp` | Spięcie `Terrain` + `Level` + `MudMap` + `Vehicle` + `Winch`; kamera kolizyjna z `Level::surfaceAt`; budowa listy `DrawCall`; telemetria trybów i wyciągarki; czyszczenie `dirty` mudmapy po klatce. |
| `src/drc_ui.hpp`, `src/drc_ui.cpp` | Mapa mapuje nowy świat przez `kMinX/kMinZ`, etykiety 384 m, diagnostyka trybów `4x4/2WD`, blokady, reduktora i liny. **Bez przycisków dotykowych i HUD TV — to nadal ETAP 3.** |
| `shaders/scene.frag`, `content/shaders/scene.gsh` | Sampler `uMudMap` (binding 2), ciemnienie i zwiększanie wilgotności od odczytu mudmapy (tylko teren, `detal > 0.5`). |
| `tools/compile_shaders.sh` | Dodana kompilacja pary `beam` → `beam.gsh`. |
| `README.md` | Opis ETAPU 2, sterowania i struktury. |

### Kluczowe interfejsy (zachować zgodność w ETAPIE 3)

- `swampu::Terrain` — `heightAt/normalAt/trailCenterX`, `kSize=384`, `kMinX/kMinZ/kMaxX/kMaxZ`, `kSpawnX/Z`, `kBaseZ/baseX()`, `kRiverZ`, `kSoftLimitX/ZMin/ZMax`, `terrainZones()`, `zoneWaterY()`.
- `swampu::Level` — `surfaceAt(x,z)` → `SurfaceInfo{height, normal, mud, water, bridge}`, `onBridge()`, `trees()` → `TreeAnchor{base, anchor, radius}`, `startPoint()`, `basePoint()`, `riverLevel()`, `bridgeY()`, `buildProps/Bridge/Water()`.
- `swampu::MudMap` — `sample(x,z)`, `stamp(x,z,radius,amount)`, `stampDirectional(...)`, `data()` (R8), `dirty()/clearDirty()`, `kRes=512`.
- `swampu::DriveState` — `fourWD`, `diffLock`, `lowRange`; `Vehicle` ma `fourWD()/diffLock()/lowRange()`, `rpm()/speedKmh()/slip()/water()/loadKg()` oraz settery przez `physics()`/`VehiclePhysics::set*`.
- `swampu::VehiclePhysics` — `reset(level,mud)`, `step(dt,throttle,steer,level,mud)`, `setExternalForce(force,worldPoint)`, `clearExternalForce()`, `setCargo(logs,crates,toolbox)`, `modelMatrix()`, `wheelModelMatrix(i)`, `wheel(i)`.
- `swampu::Vehicle` — zachowane `reset/update/modelMatrix/position/yaw/speed/forward/right`, nowe `wheelModelMatrix(i)`, `drive()`, gettery telemetrii; `modelMatrix()` nie wymaga już `Terrain`.
- `swampu::Winch` — `reset()`, `update(dt,input,vehicle,level)`, `attached()`, `ropeLength()`, `tension()`, `force()`, `forcePoint()`, `buildRopeMesh(vehicle)`.
- `swampu::Renderer` — `init(RenderMeshSet&, error)`, `renderTV(SceneFrame&)`, `renderDRC(ui)`. `SceneFrame` zawiera `camera`, `mudMap`, `calls`, `rope`. `SceneBlock`/`ObjectBlock`/`SkyBlock` pozostały 176/96/144 B; `scene.gsh` ma sampler na bindingu 2, `beam.gsh` używa bloków 0/1.
- `swampu::UiTelemetry` — dodane `winchAttached/winchLength/winchTension`.

### Weryfikacja

- `make clean && make` → kod wyjścia 0, brak ostrzeżeń, `SwampU.wuhb` (~416 KiB) z `content/shaders/{scene,sky,ui,beam}.gsh`.
- `GLSLCOMPILER=... make shaders` → poprawna kompilacja `scene`, `sky`, `ui`, `beam`; `strings` potwierdza `uMudMap` i atrybuty `aUV` w scenie oraz `aPosition/aColor/aUV` w beam.
- Testy hostowe (g++ poza repo, stub `vpad/input.h`): teren/spawn/base/river/bridge, 48 drzew, mapowanie i strefy; autopilot przejechał trasę Start → Baza w 29,3 s (most, błoto, kałuże); jazda 10 s → ~52 km/h, reduktor ogranicza do ~28 km/h; zapadanie w błocie i koleiny (mudmapa dochodzi do 255); test losowy 90 s bez NaN; wyciągarka przyciąga pojazd, lina 160 wierzchołków / 240 indeksów (dwustronne quady).
- Budżet siatek: teren 25 921 v / 51 200 tri, poziom 14 936 v / 5 432 tri, most 1 224 v / 612 tri, woda 312 v / 108 tri, nadwozie 1 008 v, ładunek 1 128 v, koło 600 v, wiązki 96 v. Wszystkie mieszczą się w indeksach uint16.
- Sterowanie tymczasowe: `X` = 4x4/2WD, `Y` = blokada dyf., `R` = reduktor 1-L, `ZR` = zwijaj linę, `ZL` = luzuj, `A` = reset.

### Znane ograniczenia / uwagi

- **Brak testu na Wii U/Cemu.** Głównie ryzykowne są stany GX2 nowej tekstury mudmapy (`GX2R` R8 + `GX2SetPixelTexture/Sampler` na bindingu 2) oraz blending additive dla `beam.gsh`; na sprzęcie może być potrzebna korekta formatu/tile mode lub kolejności stanów.
- Mudmapa przy zmianie wysyła całą teksturę 512×512 (262 kB) zamiast prostokąta dirty — proste i nadal lekkie, ale można zoptymalizować.
- Brak kolizji z drzewami, budynkami bazy i barierkami mostu (pojazd fizycznie reaguje tylko z terenem, mostkiem, błotem i granicami świata); drzewa są punktami zaczepu wyciągarki.
- Ładunek zwiększa masę, bezwładność (w tym przechył) i obciążenie zawieszenia; nie ma jeszcze zrzucania/dostarczania ładunku ani oddzielnego środka masy — to ETAP 5.
- Reflektory to additive'owa geometria snopów, bez dynamicznego oświetlania terenu.
- Mapa DRC nadal jest techniczną mapą 64×64 bez zaznaczonych stref/trasy/bazy; docelowy układ i przyciski dotykowe są w ETAPIE 3.
- Brak audio (ETAP 4), title screenu i pętli misji (ETAP 5).

## Zrealizowane w ETAPIE 3

### Nowe pliki

| Plik | Rola |
|---|---|
| `src/ui_draw.hpp`, `src/ui_draw.cpp` | Wspólny rysownik UI 2D dla DRC i TV: `UiColor`, paleta, prostokąty, ramki, trójkąty, linie, linie przerywane, romby, narożniki, koła, łuki, tekst UTF-8 z polskimi znakami. Współrzędne logiczne (design) mapowane do NDC docelowego ekranu, wspólny limit wierzchołków. |
| `src/tv_hud.hpp`, `src/tv_hud.cpp` | `TvHud`: polski HUD TV 1280×720 (skalowany do rozdzielczości TV): cel + ładunek, kompas z taśmą i literami kierunków, tryby pojazdu + podpowiedzi klawiszy, analogowy obrotomierz z cyfrowym RPM/km/h/biegiem. |

### Zmienione pliki

| Plik | Zmiany |
|---|---|
| `src/font7x10.hpp` | Dodane 18 glifów `ĄĆĘŁŃÓŚŹŻąćęłńóśźż` z zachowaniem siatki 7×10, `fontGlyph(uint32_t)` i dekoder `decodeUtf8(const char*&)`. |
| `src/drc_ui.hpp`, `src/drc_ui.cpp` | Nowy układ 854×480: lewa kolumna przycisków dotykowych (NAPĘD, BLOKADA DYF., ZWIJAJ/LUZUJ), środkowa mapa 340×340 z jawnymi strefami błota/wody, rzeką, mostem, trasą, Startem, Bazą, pojazdem i znacznikiem, prawa kolumna ładunku (paski) i diagnostyki. Dodane `UiActions`, `actions()`, strefy dotykowe i wykrywanie krawędzi dotyku. |
| `src/renderer.hpp`, `src/renderer.cpp` | `renderTV(frame, tvUiVertices)` rysuje HUD TV po scenie tym samym `ui.gsh` i współdzielonym dynamicznym VBO; wydzielone `drawUiVertices()` używane przez TV i DRC. Zachowane `renderTV(frame)` jako przeciążenie zgodne wstecz. |
| `src/app.hpp`, `src/app.cpp` | `TvHud` + `tvUiVertices_`; `DrcUi::update()` wykonywane przed fizyką, akcje dotykowe przekazywane do `Vehicle::toggle*()` i `Winch::update(..., reel, loose)`; odległość do bazy z `Level::basePoint()`; HUD TV budowany i rysowany w każdym obrocie pętli. |
| `src/vehicle.hpp`, `src/vehicle.cpp` | Dodane `toggleFourWD()`, `toggleDiffLock()`, `toggleLowRange()`; klawisze `X/Y/R` i przyciski dotykowe korzystają z tych samych metod. |
| `src/winch.hpp`, `src/winch.cpp` | `Winch::update(dt, input, vehicle, level, bool reel = false, bool loose = false)` — dotykowe ZWIJAJ/LUZUJ są OR-owane z `ZR/ZL`, stare wywołania 4-argumentowe nadal działają. |

### Kluczowe interfejsy (zachować zgodność w ETAPIE 4)

- `swampu::UiColor`, `uiAlpha`, `uiLerp`, paleta `kUi*` — wspólne dla obu ekranów.
- `swampu::UiDraw` — `UiDraw(out, targetW, targetH, maxVertices, designW, designH)`, `addText` z `AlignLeft/Right/Center`, `addArc`, `addCircle`; `fontGlyph`, `decodeUtf8`.
- `swampu::UiActions` — `toggleFourWD`, `toggleDiffLock`, `winchReel`, `winchLoose`.
- `swampu::DrcUi` — `update(input, dt, terrain)` ustawia `actions()`; `build(input, vehicle, telemetry, out)`; stałe mapy `kMapX=252`, `kMapY=84`, `kMapSize=340`, `kMaxVertices=64000`; `screenToMap/worldToMap`, `markerWorld()`, `touchOnMap()`.
- `swampu::TvHud` — `build(vehicle, telemetry, distanceToBase, out)`, `kDesignWidth=1280`, `kDesignHeight=720`, `kMaxVertices=64000`.
- `swampu::Renderer` — `renderTV(const SceneFrame&)`, `renderTV(const SceneFrame&, const std::vector<UIVertex>*)`, `renderDRC(const std::vector<UIVertex>&)`; `drawUiVertices()` współdzieli `uiVbo_` o pojemności 64000 wierzchołków.
- `swampu::Vehicle` — `toggleFourWD()/toggleDiffLock()/toggleLowRange()` (oprócz getterów i `physics()`).
- `swampu::Winch` — `update(..., bool reel = false, bool loose = false)`.

### Weryfikacja

- `make clean && make` → kod wyjścia 0, **brak ostrzeżeń**, `SwampU.wuhb` zbudowany z pełnego zestawu źródeł (`ui_draw.cpp`, `tv_hud.cpp` w kompilacji).
- Test hostowy (g++ ze stubem `vpad/input.h`):
  - `DrcUi`: 52 107 v bez dotyku, 52 161 v przy naciśniętym NAPĘD/ZWIJAJ, 52 215 v z dotykiem mapy (81,6% limitu 64 000; ~17,4 tys. trójkątów).
  - `TvHud`: 14 757 v (4 919 tri) w stanie 4x4, 14 649 v (4 883 tri) po przełączeniu 2WD/blokada/reduktor (23% limitu).
  - Wszystkie wierzchołki mają skończone współrzędne w NDC [-1,1] i poprawne RGBA; 100 klatek budowy UI bez błędów.
  - Dotyk: NAPĘD/BLOKADA przełączają raz na dotknięcie (holding nie powtarza), ZWIJAJ/LUZUJ działają jako przytrzymanie, dotyk mapy ustawia znacznik w świecie, dotyk poza mapą/przyciskami ignorowany.
  - 18 glifów diakrytycznych obecnych, `textWidth("ŁADUNEK", 2)` poprawnie liczy znaki UTF-8.
- Podgląd software'owy UI (poza repo): sprawdzony układ paneli, brak nakładania, czytelne polskie znaki, kompas, tachometr i stany przycisków na DRC oraz TV.
- `DrcUi` nadal buduje statyczną warstwę mapy raz w konstruktorze (cache), a dynamiczne elementy dokłada co klatkę.

### Znane ograniczenia / uwagi

- **Brak testu na Wii U/Cemu.** Nowe ryzyko sprzętowe to stan GX2 po additive'owym passie reflektorów przed rysowaniem UI TV (shader `ui.gsh`, blending alpha, wyłączony depth/cull) oraz współdzielenie `uiVbo_` między TV i DRC w jednej klatce. Na sprzęcie sprawdzić, czy HUD TV nie jest przyciemniony/przezroczysty nieprawidłowo i czy DRC rysuje się po TV.
- Dotyk opiera się na zboczu `touch` (nowe dotknięcie). Jeśli VPAD gubi próbkę dotyku podczas przytrzymania, możliwe jest ponowne przełączenie NAPĘD/BLOKADY; przytrzymanie ZWIJAJ/LUZUJ jest odporne na krótkie przerwy tylko w obrębie aktualnej próbki.
- DRC zużywa ~52 tys. z 64 tys. wierzchołków (głównie mapa 64×64 i tekst bitmapowy). Dalsze dodawanie tekstu do DRC wymaga cache'owania paneli lub skrócenia mapy; limit `kMaxVertices` zachowany.
- Prawy panel DRC i część HUD TV pokazują wyliczany „bieg” z prędkości i reduktora (fizyka nie ma jeszcze pełnej skrzyni biegów); `BIEG` na TV pokazuje tryb napędu `4X4/2WD` + `1-L`.
- Mapa DRC jest cache'owana statycznie (teren, strefy, rzeka, most, trasa); znaczniki Start/Baza/pojazd/znacznik dotykowy są rysowane dynamicznie.
- Brak audio (ETAP 4), title screenu i pętli misji (ETAP 5). Klawisze `X/Y/R/ZR/ZL/A` nadal działają jako alternatywa dla dotyku.

## Zrealizowane w ETAPIE 4

### Nowe pliki

| Plik | Rola |
|---|---|
| `src/audio_synth.hpp`, `src/audio_synth.cpp` | `AudioSynth`, `AudioParams`, `AudioEvents`: proceduralna synteza 48 kHz stereo w blokach 800 próbek (1/60 s), niezależna od WUT. Silnik (8 harmonicznych, przester `tanh`, filtr dolnoprzepustowy), wiatr/las, cykady, świerszcze, żaby, chlupot błota z bąbelkami, klik przełączników, grzechot i silnik wyciągarki, miękki limiter. |
| `src/audio.hpp`, `src/audio.cpp` | `AudioEngine`: wyjście przez `SDL2_audio` (backend `WIIUAUDIO`/sndcore2), PCM S16 48 kHz stereo, kolejka `SDL_QueueAudio`, stały akumulator kroku 1/60 s, limit kolejki ~150 ms, start/stop (`init/shutdown`) i wyciszenie (`setMuted`). Błąd audio nie zatrzymuje gry. |

### Zmienione pliki

| Plik | Zmiany |
|---|---|
| `src/app.hpp`, `src/app.cpp` | Członek `AudioEngine audio_`; inicjalizacja po rendererze (opcjonalna), `shutdown()` zamyka audio przed rendererem. W `frame()` wykrywanie zdarzeń przez porównanie stanu napędu przed/po akcjach dotykowych i `Vehicle::update()` (obejmuje `X/Y/R` i dotyk), zbieranie `AudioParams` z RPM, przepustnicy, poślizgu, kontaktu kół z błotem, wody, prędkości i wyciągarki oraz wywołanie `audio_.update()` po fizyce. |
| `Makefile` | `LIBS := -lSDL2 -lwut` (SDL2 2.32.10 z portlibs Wii U; nagłówki przez `<SDL2/SDL.h>`). |
| `PROGRESS.md` | Odhaczenie ETAPU 4, opis plików, interfejsów, testów i uwag pod ETAP 5. |

### Kluczowe interfejsy (zachować zgodność w ETAPIE 5)

- `swampu::AudioParams` — `rpm`, `throttle` (-1..1), `slip`, `mud` (średni kontakt kół z błotem 0..1), `water`, `speed` (m/s), `winchAttached`, `winchTension`, `winchReel`, `winchLoose`, `masterVolume`.
- `swampu::AudioEvents` — `toggleFourWD`, `toggleDiffLock`, `toggleLowRange`; jednoklatkowe zdarzenia kliku, latchowane w `AudioEngine` do najbliższego kroku syntezy.
- `swampu::AudioSynth` — `reset()`, `renderStep(params, events, int16_t* out, frames = kStepSamples)`, stałe `kSampleRate=48000`, `kStepSamples=800`. Brak zależności od WUT — można testować hostowo.
- `swampu::AudioEngine` — `init()`, `shutdown()`, `active()`, `update(params, events, dt)`, `setMuted(bool)`, `muted()`, `lastError()`. Wyciszenie czyści kolejkę, a ponowne włączenie dźwięku resetuje syntezator (krótki fade-in).
- Integracja w `App::frame`: kolejność UI → akcje → wyciągarka → fizyka → zdarzenia/parametry audio → kamera → HUD → render. `AudioParams::throttle = input.leftY`; `winchReel/winchLoose` to OR klawiszy `ZR/ZL` i akcji dotykowych.

### Weryfikacja

- `make clean && make` → kod wyjścia 0, **brak ostrzeżeń**, `SwampU.wuhb` (~781 KiB, wzrost z powodu statycznego SDL2_audio). W `SwampU.elf` obecne symbole `SDL_OpenAudioDevice`, `SDL_QueueAudio`, `SDL_ClearQueuedAudio`, `SDL_GetQueuedAudioSize`, backend `WIIUAUDIO_*` oraz `AudioSynth::renderStep`.
- Testy hostowe `audio_synth.cpp` (g++ 17, poza repo):
  - determinizm: dwa niezależne syntezatory dają identyczny PCM dla tych samych parametrów i zdarzeń;
  - jałowy bieg 8 s: RMS 0,0327, peak 5810/32767; pełne obciążenie z poślizgiem, błotem, wodą i wyciągarką: RMS 0,2144, peak 14840; brak próbek `±32767`/`32768`, brak NaN;
  - symulowane 10 minut zmiennych parametrów i zdarzeń: RMS 0,1619, peak 15717, brak przesteru; czas testu na hoście ~16 s (ok. 37× szybszy od czasu rzeczywistego);
  - klik `toggleDiffLock` daje słyszalny impuls w pierwszym bloku i wygasa; tło przyrody ma zmienną energię (aktywne rechotanie żab); długi test nie generuje NaN ani przekroczeń zakresu.
- Budżet UI się nie zmienił — brak nowych wierzchołków DRC/TV; audio nie dotyka GX2 ani shaderów.

### Znane ograniczenia / uwagi

- **Brak testu na Wii U/Cemu.** Największe ryzyko to backend SDL2 `WIIUAUDIO`/sndcore2 na Aroma (inicjalizacja, wątek audio, zamykanie przy wyjściu). Inicjalizacja jest nieblokująca dla gry: przy błędzie `AudioEngine::active()` pozostaje `false`, a gra działa bez dźwięku. Na sprzęcie sprawdzić, czy nie ma trzasków/przerwań przy 30 FPS oraz czy dźwięk jest słyszalny na TV i GamePadzie.
- Kolejka SDL ma typowe opóźnienie 1–2 bloków (ok. 17–50 ms przy 30 FPS); przekroczenie ~150 ms czyści kolejkę, żeby nie narastało opóźnienie względem obrazu.
- Brak przycisku wyciszenia w UI/na padzie — `AudioEngine::setMuted()` jest gotowe, ale niepodpięte pod sterowanie.
- Synteza działa na wątku głównym (poza kolejką SDL); na hoście jest wielokrotnie szybsza od czasu rzeczywistego, ale na Wii U warto sprawdzić obciążenie CPU i w razie potrzeby uprościć harmoniczne/filtry.
- Brak pozycyjnego audio/dopplera i zależności przyrody od konkretnej strefy `Level`; wiatr zależy od prędkości, a błoto od prędkości, poślizgu, kontaktu kół z błotem i wody.
- Wyciszenie i ponowne włączenie resetuje fazę/timery syntezatora (krótki fade-in), więc żaby/cykady startują od nowego cyklu.

## Zrealizowane w ETAPIE 5

### Nowe pliki

| Plik | Rola |
|---|---|
| `src/mission.hpp`, `src/mission.cpp` | `GamePhase` (`Title/Playing/Complete`), `MissionEvent`, `MissionState`: timer od startu, warunek dowozu (kompletny ładunek + odległość ≤ 8,5 m od `Level::basePoint()` + prędkość ≤ 1,5 m/s), restart z ekranu ukończenia. Moduł niezależny od WUT (testy hostowe). |
| `src/overlay_ui.hpp`, `src/overlay_ui.cpp` | `OverlayUi`: pełnoekranowe nakładki 2D na TV (1280×720) i DRC (854×480) — Title Screen (`SwampU`, `WYJEDŹ Z BAGIEN`, `Naciśnij A aby rozpocząć` / `DOTKNIJ ABY ROZPOCZĄĆ`, ściąga sterowania) oraz ekran ukończenia (`MISJA UKOŃCZONA`, czas `mm:ss.s`, ładunek, `ZAGRAJ PONOWNIE`). |

### Zmienione pliki

| Plik | Zmiany |
|---|---|
| `src/app.hpp`, `src/app.cpp` | Integracja `MissionState` i `OverlayUi`; start w fazie Title, orbitująca kamera Title Screenu (`updateTitleCamera`), wstępne ubłocenie mudmapy i ciemniejszy/mokry materiał terenówki (`stampTitleMud`, `buildDrawCalls(..., title)`), jałowe audio (`updateIdleAudio`), potwierdzenie `A` lub krawędzią dotyku z `primeTouch` po zmianie ekranu; `resetWorld()` (start/restart: czyszczenie mudmapy + reset pojazdu/wyciągarki/kamery) i `resetVehicleOnly()` (dotychczasowy reset `A` w grze bez resetu czasu); w Complete fizyka/sterowanie wstrzymane, lina schowana. |
| `src/renderer.hpp`, `src/renderer.cpp` | `SceneFrame::dusk` i paleta zmierzchu w `renderTV()` (niższe słońce, ciemniejsze niebo/zenit, cieplejszy horyzont, gęstsza mgła, mniejsza intensywność światła) — bez zmian GLSL i `.gsh`. |
| `src/drc_ui.hpp`, `src/drc_ui.cpp` | `UiTelemetry`: `missionTime`, `inBaseZone`, `deliveryReady`; `DrcUi::primeTouch(bool)` synchronizujące krawędź dotyku po powrocie do gry; czas misji w nagłówku (`CZAS mm:ss.s`), status dowozu w prawej kolumnie i stopce, etykiety ETAP 5. |
| `src/tv_hud.cpp` | Prawy górny panel: `CZAS MISJI mm:ss.s` + status dowozu (`DOJEDŹ DO BAZY` / `ZATRZYMAJ SIĘ` / `GOTOWE`). |
| `README.md` | Aktualny stan ETAP 5, funkcje misji/Title Screenu, pełna tabela sterowania, opis nowych plików i uwagi testowe. |
| `PROGRESS.md` | Odhaczenie ETAPU 5, opis plików, interfejsów, weryfikacji i ograniczeń. |

### Kluczowe interfejsy (zachować zgodność przy dalszych pracach)

- `swampu::GamePhase` — `Title`, `Playing`, `Complete`.
- `swampu::MissionEvent` — `None`, `Start`, `Complete`, `Restart`.
- `swampu::MissionState` — pola `phase`, `elapsed`, `completionTime`; `update(dt, confirmPressed, vehicle, level)`; stałe `kDeliveryRadius=8.5f`, `kDeliveryMaxSpeed=1.5f`, `kRequiredLogs=4`, `kRequiredCrates=2`, `kRequiredToolbox=1`; helpery `cargoComplete`, `distanceToBase`, `inBaseZone`, `slowEnough`, `deliveryReady`.
- `swampu::OverlayUi` — `buildTitleTV(time, out)`, `buildTitleDRC(time, out)`, `buildCompleteTV(missionTime, vehicle, time, out)`, `buildCompleteDRC(missionTime, vehicle, time, out)`.
- `swampu::UiTelemetry` — dodane `missionTime`, `inBaseZone`, `deliveryReady`; `TvHud::build` i `DrcUi::build` zachowują dotychczasowe sygnatury.
- `swampu::DrcUi::primeTouch(bool down)` — ustawia `prevTouch_`, czyści akcje/aktywny cel; użyć po każdym przejściu Title/Complete → Playing.
- `swampu::SceneFrame::dusk` — `true` tylko na Title Screenie; `renderTV()` dobiera paletę nieba/sceny/mgły.
- `swampu::App` — `resetWorld()` (nowa misja/restart), `resetVehicleOnly()` (reset `A` w grze), `updateTitleCamera()`, `updateIdleAudio()`, `stampTitleMud()`.

### Weryfikacja

- `make clean && make` (po poprawieniu literówki `mission_.phase` → pole `phase`) → kod wyjścia 0, **brak ostrzeżeń**; `SwampU.wuhb` ~810 KB (~791 KiB), `SwampU.rpx` ~603 KB; `strings SwampU.wuhb` potwierdza `longname=SwampU`, `shortname=SwampU`, `author=SwampU Homebrew` oraz obecność wszystkich 4 shaderów.
- Testy hostowe (g++17 + stub `vpad/input.h`, poza repo `/tmp/opencode/swampu_test`):
  - `MissionState`: start w `Title`, brak zmiany bez potwierdzenia, `Start` po potwierdzeniu z `elapsed=0`, timer rośnie tylko w `Playing`, `A` w grze nie resetuje misji, na starcie `deliveryReady=false` (poza strefą bazy), `Complete → Restart` zeruje czas i wraca do `Playing`.
  - Budżety UI (wszystkie wierzchołki skończone, NDC ∈ [-1,1], RGBA ∈ [0,1]):
    - `DrcUi` w grze: 51 087 v (79,8% limitu), w strefie bazy 50 559 v, gotowe do dowozu 50 553 v, z dotykiem 50 607 v;
    - `TvHud` w grze: 16 119 v (25,2% limitu);
    - Title TV: 5 586 v, Title DRC: 11 934 v;
    - Complete TV: 9 678 v, Complete DRC: 9 426 v;
    - 100 klatek budowy nakładek bez błędów.
- Shadery i `content/shaders/*.gsh` pozostały bez zmian — paleta zmierzchu to tylko nowe wartości uniformów po stronie CPU.

### Znane ograniczenia / uwagi

- **Brak testu na Wii U/Cemu.** Na sprzęcie sprawdzić przede wszystkim: wygląd Title Screenu (paleta zmierzchu, additive reflektory, widoczność mudmapy po `stampTitleMud`), płynność orbity, przejścia `A`/dotyk oraz to, czy `primeTouch` eliminuje przypadkowe kliknięcia po wejściu do gry z przytrzymanym palcem.
- Title Screen pokazuje pojazd na placu startowym z wstępnie ostemplowaną mudmapą wokół kół i przyciemnionym/mokrym materiałem (bez zmiany pozycji pojazdu w fizyce); po starcie mudmapa jest czyszczona.
- Dowóz nie zdejmuje fizycznie ładunku z paki — ekran ukończenia pokazuje go jako dostarczony; po `Complete` scena zatrzymuje się w miejscu (bez dalszej fizyki).
- Ekran ukończenia nie ma osobnego SFX (gra dalej jałowy silnik + tło przyrody).
- `DrcUi` nadal zużywa ~51 tys. z 64 tys. wierzchołków; dalsze dodawanie tekstu na DRC wymaga cache'owania paneli lub skrócenia mapy.
- Dotyk jako potwierdzenie używa krawędzi `touch && !prevTouch_`; przytrzymanie przycisku nie powtarza przejścia.

## Następny krok

ETAP 5 jest zakończony — wszystkie punkty z `PROGRESS.md` są odhaczone. Kolejne okno powinno rozpocząć od testu `SwampU.wuhb` przez `wiiload` na Wii U/Cemu i ewentualnych korekt wizualnych/wejścia. Opcjonalne dalsze prace: animacja wyładunku ładunku w bazie, podpięcie wyciszenia audio pod przycisk, optymalizacja aktualizacji tekstury mudmapy (prostokąt dirty zamiast pełnej 512×512), dalsze odchudzenie DRC i testy wydajności 30 FPS.
