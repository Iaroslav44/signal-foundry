# Signal Foundry

Three mirror puzzles for Unreal Engine 5.5, built in C++. Route the amber beam to the cyan receiver.

![A mirror turns the beam toward the Switchyard receiver.](Media/optical-bench.jpg)

*Switchyard. Offline render of the game's procedural geometry.*

## Play on Windows

1. Install UE 5.5 and Visual Studio 2022 with **Game development with C++** and a Windows SDK.
2. Right-click `SignalFoundry.uproject` and select **Generate Visual Studio project files**. Open the solution and build **SignalFoundry** in **Development Editor | Win64**.
3. Open the project in Unreal Editor and press **Play**.

Click a mirror to rotate it. With the keyboard, select a cell using **WASD** or **arrows** and turn it with **Space** or **Enter**. **R** resets the chamber. **N** advances after a connection.

![Three turns solve Switchyard.](Media/signal-foundry.gif)

*Replay from the C++ model.*

## Implementation

All blades share one mesh. An off-beam turn updates one mirror. A turn on the beam retraces the path from its first contact with that mirror. [Optics](Source/SignalFoundry/Private/OpticsModel.cpp) · [Rendering](Source/SignalFoundry/Private/FoundryTableView.cpp)

## Verify

An independent tracer checks all 2,216 single-mirror turns across 292 configurations. The shortest solutions take two, three and four turns. [Tests](Tests/Checks.cpp)

```sh
cmake -S Tests -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake -E chdir build ctest -C Release --output-on-failure
```

`optics_lab --benchmark` measures CPU model time per turn. The three chamber medians ranged from 16 to 26 ns on an Intel i7-1260P (MSVC 19.44, x64 Release). Use `--replay 2` to export Switchyard. Find the executable in `build/Release` with Visual Studio or `build` with a single-configuration generator.

The portable suite passes on Windows and Linux. UE 5.5 editor compilation, play and GPU timings remain unverified. The editor automation group is `SignalFoundry`. [Engine checks](Source/SignalFoundry/Private/FoundrySmokeTests.cpp)
