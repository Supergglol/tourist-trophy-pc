# Tourist Trophy PC · PAL SCES-533.72

[Español](README.es.md) · [Build guide](BUILD.md) · [Architecture](ARCHITECTURE.md) · [Roadmap](ROADMAP.md) · [Contributing](CONTRIBUTING.md) · [Licensing](LICENSE.md)

Experimental Windows x64 port of Tourist Trophy. A static recompiler translates PS2 R5900 routines to C++20 during a local build. The executable loads resources from your own PAL disc image. **Full career completion is unverified.** Spanish progression is the current priority.

## Windows x64 test build

Open [Releases](https://github.com/Supergglol/tourist-trophy-pc/releases) and look for **Tourist-Trophy-PAL-Setup.exe**. This experimental, unsigned installer builds the port locally. It needs your own PAL SCES-533.72 v1.00 ISO, a writable local folder and several GB of space for C++ tools. It asks before using WinGet for missing dependencies. The interface is in Spanish. See the [installation notes](PORT-PC.md) for limitations. Novice 6 is blocked.

## What works in the development build

| Area | Evidence and limits |
| --- | --- |
| Menus and profiles | Original menus and new profiles tested in the five PAL languages. Virtual memory card save and reload tested in Spanish. |
| Riding school | Silver in Novice 1 and 2. A scripted run reloaded both medals and rode the Suzuki Skywave in Novice 3. No third medal yet. |
| Garage (Spanish) | The script selected all nine icons. Estado showed two distinct views. The test profile showed one silver medal and one bike. |
| Riding | Scripted throttle, braking and analog steering at Tsukuba. Challenge mode reached an opponent, failure and retry. |
| Arcade (Spanish) | Scripts loaded **42 distinct track and bike combinations** covering 31 circuits and 23 bikes across five displacement classes. The extended Hong Kong run showed movement and a barrier collision. Full laps and race finishes remain unverified. |
| Controls and performance | XInput detected. Full physical riding remains unverified. Earlier track runs measured about 7–12 fields/s. Rendering, audio and video are incomplete. |

## Build locally

Use Windows x64, PowerShell 7, Visual Studio 2022 Community with the x64 C++ tools, clang++, CMake 3.24+, Ninja and 7-Zip. Put the command-line tools on PATH. Use your own PAL SCES-533.72 1.00 image. Other revisions may fail validation. Run from the repository root with no coretest running.

```powershell
$env:TT_DISC = 'D:\Games\Tourist Trophy.iso'
./dev.ps1 setup
./dev.ps1 build
ctest --test-dir build -R 'pal_services|catalog_ops|pal_blocks|core_entry' --output-on-failure
& './Tourist Trophy.exe' --iso $env:TT_DISC
```

[Player guide](PORT-PC.md) covers local saves and controls. The repository contains source, address manifests and tests. Keep disc files, translated code, executables, captures, cards and analysis databases on your own machine. Older launcher releases cover earlier milestones.

The project does not distribute generated game code. The local recompiler produces it from your disc image.

## Spanish progression and verification

**Novice 6 is blocked.** With either one or two silver medals on the virtual card, the same memory bounds check fails at `0x4F9BEC` despite the lesson resource being present.

Run `./tools/Measure-ArcadeCoverage.ps1` to review local traces and captures. It counts each track and selected bike once per combination, even if several selector positions load the same model. To inspect the Spanish status screen with a private copy of a save, run `./tools/Test-PalGarageMenus.ps1 -Estado -Pages 6 -SavedCard PATH_TO_CARD`. Six captures yielded two distinct views.

## Earlier checks · 27 December 2026

The local build indexed **244,047 entry points**. Of 1,120,713 nonzero CORE text words, 144 remain unmarked. They include 86 apparent identifiers after BREAK and 58 words in cache routines. There are 89 diagnostic BREAK stops, two host cache services and nine function candidates outside the primary text range. These counts cannot predict career completion.

Four targeted tests passed, including 1,056 string and memory checks. The scripted Novice 3 run reached field 2,411. Three of fifteen captures differed from a previous run after steering began. [Progress log](PROGRESS.md) and [handoff](CONTINUAR.md) include reproduction details in Spanish.

## Timing experiment without a disc

Run `./tools/fliptrace/Test-Flip.ps1` in PowerShell 7 for eleven synthetic checks. The [Fliptrace example](tools/fliptrace/README.md) measures 20 simulation flips/s while the display reports 60 presentations/s. See the [research notes](docs/research.md) and [boot analysis](docs/arranque.md). The MIT license applies only to Fliptrace as described in [LICENSE.md](LICENSE.md).
