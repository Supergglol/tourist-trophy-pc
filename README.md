# Tourist Trophy PAL · static recompilation research

[Español](README.es.md) · [Research notes](docs/research.md) · [Roadmap](ROADMAP.md) · [Contributing](CONTRIBUTING.md) · [Licensing](LICENSE.md)

How can we tell whether an optimization makes a simulation faster when the renderer interpolates frames? This project investigates that question in an experimental Windows x64 port that recompiles PAL SCES_533.72 routines to C++20. The game is incomplete. The timing experiment runs independently.

## Try the experiment without a disc

From the repository root in PowerShell 7, run

```powershell
./tools/fliptrace/Test-Flip.ps1
./tools/fliptrace/Measure-Flip.ps1 tools/fliptrace/sample.txt 0 10
```

The synthetic trace advances 10 frames in half a second while reporting 60 presentations/s. Expect **20 flips/s** and eight passing checks. [Fliptrace](tools/fliptrace/README.md) can compare cumulative work at matching checkpoints in another emulator, replay tool or simulation engine. Only the standalone Fliptrace directory carries the MIT license.

## Results from the private development build

The main menu is the current focus. A saved run measured **22.46 flips/s** over frames 1000–1300. The final four interpolated presentation samples ranged from 53.56 to 55.55/s. Moving background artifacts remain. Startup reaches XInput handoff automatically. Physical control in this menu run remains unverified.

An earlier scripted run confirmed Start at Tsukuba and later stopped during graphics processing. **Riding remains unverified.**

These observations come from a separate local build. The public launcher covers early boot analysis. The synthetic timing experiment above is reproducible from this checkout.

## Public boot prototype on Windows x64

1. Use a legally obtained image of your own PAL SCES-53372 1.00 disc. Other dumps may differ. SHA-256 checks byte identity only.
2. Install Windows PowerShell 5.1, Visual Studio 2022 Community with VC x64 in its default location, Clang, CMake 3.24+, Ninja and 7-Zip. Put clang++, cmake, ninja and 7z on PATH.
3. Open Launcher.cmd and enter the full ISO path. The launcher checks the image, builds selected ELF and CORE.TT routines and runs boot tests. Keep the build directory private.

[Feasibility](docs/viabilidad.md) · [Boot analysis](docs/arranque.md) · [CORE.TT processing](docs/core.md)

## Help test a second engine

Run the sample, then try the [checkpoint format](tools/fliptrace/README.md) with synthetic data from your own frame counter. [Report an independent result](https://github.com/Supergglol/tourist-trophy-pc/issues/new) with your shell version, expected rate and measured rate. Please omit game data.
