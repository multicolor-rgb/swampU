# SwampU

Homebrew'owa gra terenowa 3D na **Nintendo Wii U (Aroma)**: wyjeżdżanie terenówką z bagien, wyciągarka i przewożenie ładunku. Projekt rozwijany etapami — stan prac i plan kolejnych kroków: [`PROGRESS.md`](PROGRESS.md).

**Aktualny stan: ETAP 5 — Title Screen 3D, pętla misji i szlifowanie.**

## Funkcje ETAPU 5

- **Title Screen 3D**: kamera krąży wokół ubłoconej terenówki na starcie o zmierzchu; reflektory świecą, silnik pracuje na biegu jałowym, gra tło przyrody. Na TV napis **SwampU** i `Naciśnij A aby rozpocząć`, na GamePadzie ekran dotykowy `DOTKNIJ ABY ROZPOCZĄĆ`.
- **Pętla misji**: `Title → Playing → Complete → Playing`; licznik czasu startuje po rozpoczęciu misji i zatrzymuje się w chwili dowozu.
- **Warunek ukończenia**: ładunek kompletny (4 kłody, 2 skrzynki, 1 skrzynka narzędziowa), pojazd w promieniu 8,5 m od `Level::basePoint()` i prędkość ≤ 1,5 m/s.
- **Ekran ukończenia**: czas przejazdu `mm:ss.s`, stan ładunku, restart pod `A` lub dotknięciem GamePada.
- **HUD TV / DRC**: czas misji i status dowozu (`DOJEDŹ DO BAZY` / `ZATRZYMAJ SIĘ` / `GOTOWE`) w ramach limitów 64 000 wierzchołków.
- **Rozgrywka z ETAPÓW 1–4**: świat 384×384 m Start → Baza Północna, mostek, błoto i kałuże, mudmapa 512×512, fizyka 4 kół, wyciągarka, dotykowy interfejs GamePada, polski HUD TV, proceduralne audio 48 kHz stereo.

## Sterowanie

| Wejście | Akcja |
|---|---|
| `A` / dotyk na Title Screenie | rozpoczęcie misji |
| Lewy drzyżek góra/dół | gaz / hamulec i cofanie |
| Lewy drzyżek lewo/prawo | skręt kół (fizyczny skręt przedniej osi) |
| Prawy drzyżek | obrót i wysokość kamery |
| `X` | przełączenie napędu `4x4 / 2WD` |
| `Y` | blokada dyferencjału |
| `R` | reduktor `1-L` |
| `ZR` / `ZL` | wyciągarka: zwijanie / luzowanie liny |
| `A` w trakcie gry | reset pojazdu na start i odłączenie wyciągarki (czas misji leci dalej) |
| Dotyk DRC | przyciski napędu, blokady, wyciągarki; dotyk mapy = znacznik |
| Dojazd do Bazy Północnej i zatrzymanie | ukończenie misji |
| `A` / dotyk na ekranie ukończenia | restart misji od nowa |

## Budowanie

Wymagania: devkitPPC, `wut`, `wut-tools` (`wuhbtool`, `elf2rpl`).

```sh
export DEVKITPRO=/opt/devkitpro        # lub inna ścieżka instalacji
export DEVKITPPC=$DEVKITPRO/devkitPPC
make                                   # -> SwampU.wuhb
```

`Makefile` sam wykrywa toolchain w `$DEVKITPRO`, `/opt/devkitpro`, `~/devkitpro-rootfs/opt/devkitpro` oraz `/tmp/opencode/devkitpro-rootfs/opt/devkitpro`. Wynik: `SwampU.wuhb` (np. `sd:/wiiu/apps/SwampU/SwampU.wuhb`).

Przydatne cele:

```sh
make clean
make assets                            # regeneracja PNG (python3, tylko stdlib)
GLSLCOMPILER=/ścieżka/bin/glslcompiler make shaders   # GLSL -> content/shaders/*.gsh
```

`glslcompiler` to hostowy kompilator z wydania **CafeGLSL 1.0.0-rc1** (Linux x86_64). Nie jest wymagany do zwykłego `make`, ponieważ gotowe `.gsh` leżą w `content/shaders/` i są pakowane do `.wuhb`.

## Shadery

Źródła GLSL: `shaders/scene.{vert,frag}`, `shaders/sky.{vert,frag}`, `shaders/ui.{vert,frag}`, `shaders/beam.{vert,frag}`.

| Shader | Tryb GX2 | Bloki / tekstury |
|---|---|---|
| `scene.gsh` | `UNIFORM_BLOCK` | VS: `Scene` (0, 176 B), `Object` (1, 96 B); PS: `Scene` (0), sampler `uMudMap` (binding 2) |
| `sky.gsh` | `UNIFORM_BLOCK` | PS: `Sky` (0, 144 B) |
| `ui.gsh` | `UNIFORM_REGISTER` | brak |
| `beam.gsh` | `UNIFORM_BLOCK` | VS: `Scene` (0), `Object` (1); additive bez zapisu głębi |

Layouty bloków są zdefiniowane w `src/renderer.cpp` (`SceneBlock`, `ObjectBlock`, `SkyBlock`) i chronione `static_assert`. Po zmianie GLSL należy zregenerować `.gsh` i przebudować projekt. Paleta zmierzchu Title Screenu jest realizowana po stronie `renderer.cpp` (`SceneFrame::dusk`) bez zmian shaderów.

## Struktura

```text
Makefile                  budowa .elf -> .rpx -> .wuhb (auto-wykrywanie toolchainu)
meta.xml                  metadane (źródło prawdy dla opcji wuhbtool)
assets/                   icon.png, tv-splash.png, drc-splash.png (generowane)
shaders/                  źródła GLSL (scena, niebo, UI, reflektory)
content/shaders/          prekompilowane GX2 .gsh (pakowane do .wuhb)
src/main.cpp              WHBProc + WHBGfxInit + pętla 30 FPS
src/app.*                 spina świat, poziom, mudmapę, pojazd, wyciągarkę, misję, kamerę, UI i renderer
src/mission.*             maszyna stanów Title/Playing/Complete, timer, warunek dowozu, restart
src/overlay_ui.*          nakładki Title Screen i ekranu ukończenia (TV + DRC)
src/renderer.*            GX2: shadery, bufory GX2R, tekstura mudmapy, TV + DRC, paleta zmierzchu
src/tv_hud.*              polski HUD TV: cel, ładunek, kompas, tryby, obrotomierz, czas i dowóz
src/drc_ui.*              UI 2D GamePada: przyciski dotykowe, mapa, ładunek, diagnostyka, czas
src/ui_draw.*             wspólny rysownik 2D (kształty, tekst UTF-8 z polskimi znakami)
src/terrain.*             analityczny teren 384x384, strefy, kolory, siatka 160x160
src/level.*               strefy podłoża, most, drzewa, trzciny, baza, siatki statyczne
src/mudmap.*              trwała mapa błota/kolein R8 512x512
src/vehicle.*             model terenówki, ładunek, koła, reflektory, wejście trybów
src/vehicle_physics.*     fizyka nadwozia + 4 kół (raycast/spring), napęd, błoto
src/winch.*               wyciągarka, lina 3D, siła holująca
src/audio_synth.*         proceduralna synteza audio (silnik, przyroda, SFX)
src/audio.*               wyjście SDL2_audio 48 kHz stereo
src/input.*               VPAD (gałki, przyciski, dotyk 854x480)
src/math.hpp              vec3/mat4, perspektywa, lookAt
src/mesh_builder.hpp      proceduralny builder siatek (boxy, walce, stożki, quady UV)
src/mesh_loader.hpp       lekki loader .obj
src/font7x10.hpp          wbudowany font bitmapowy ASCII + polskie znaki
src/vertex.hpp            formaty wierzchołków (SceneVertex, UIVertex)
tools/gen_assets.py       generator ikony i bootscreenów
tools/compile_shaders.sh  GLSL -> .gsh (CafeGLSL)
```

## Uwagi

- Rozdzielczość TV jest brana z aktywnego trybu konsoli (WHB); DRC zawsze 854×480. Docelowe 30 FPS przez `GX2SetSwapInterval(2)`.
- Brak testu na sprzęcie/Cemu w środowisku budowania — zweryfikowano kompilację, GSH, testy hostowe logiki misji/UI oraz budżet wierzchołków.
- Pierwszy test przez `wiiload`: sprawdzić Title Screen (kamera, zmierzch, światła, dźwięk jałowy), przejście `A`/dotyk, timer i status dowozu na TV/DRC, ekran ukończenia oraz restart.
