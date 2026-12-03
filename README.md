# Signal Foundry

A tabletop optical puzzle built in C++ for Unreal Engine 5.5. Rotate a mirror, follow the amber pulse, and connect the cyan receiver. In the final chamber, the solution crosses its own beam.

![Three mirror rotations redirect a beam around Switchyard and bring its receiver online.](Media/signal-foundry.gif)

*Switchyard in three turns. This animated diagram uses the exact routes exported by the gameplay model.*

## Play the first chamber

1. Install Unreal Engine 5.5 and Visual Studio 2022 with **Game development with C++** and a Windows SDK. [Epic's toolchain setup](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.5).
2. Right-click `SignalFoundry.uproject` and choose **Generate Visual Studio project files**. Open the solution and build **SignalFoundry** in **Development Editor | Win64**.
3. Open the project in Unreal Editor and press **Play**. The native game mode builds the optical bench on the engine's Entry map. The Procedural Mesh Component plugin ships with the engine and is enabled in the project.

**First connection.** The first mirror is already selected. Press **Space**, move **Up** twice, then press **Space** again. The beam turns east into the receiver. Press **N** to open Switchyard.

| Input | Action |
| --- | --- |
| Click a mirror | Select and rotate it |
| Arrow keys or WASD | Move the selection |
| Space or Enter | Rotate the selected mirror |
| R | Reset this chamber |
| N after a connection | Open the next chamber, or replay after the last |

## Inside the implementation

- **Tracing.** Each cell and outgoing direction form a distinct state. A crossing stays valid when the second pass has a different heading. A mirror outside the current beam can turn in constant time. Turning a mirror on the beam retraces the route into preallocated storage. [OpticsModel.cpp](Source/SignalFoundry/Private/OpticsModel.cpp)
- **Geometry.** A bevelled prism builder produces the instrument case, slotted absorbers, mirror mounts and graduated rails. Stationary surfaces are grouped by finish. Mirror blades share one mesh. An off-beam turn updates one blade transform and leaves the moving pulse on its route. [FoundryGeometry.cpp](Source/SignalFoundry/Private/FoundryGeometry.cpp) and [FoundryTableView.cpp](Source/SignalFoundry/Private/FoundryTableView.cpp)
- **Motion.** The view reduces a route to its straight runs and caches their cumulative lengths. Between turns, the travelling light follows that path at a constant world-space speed. [FoundryTableView.cpp](Source/SignalFoundry/Private/FoundryTableView.cpp)

## Correctness and cost

The test harness visits every assignment of the mirrors. Consecutive assignments differ by one turn, so the test exercises the same incremental updates as play. An independent implementation reflects a direction vector and checks every cell in the resulting path. It also counts the fewest flips from the initial layout to any solved configuration. [Exhaustive checks](Tests/Checks.cpp)

| Chamber | Mirror configurations checked | Minimum turns |
| --- | ---: | ---: |
| First Light | 4 | 2 |
| Switchyard | 32 | 3 |
| Crosstalk | 256 | 4 |

Run the portable C++17 suite with CMake 3.16 or newer and a C++ compiler.

```sh
cmake -S Tests -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Run `optics_lab --benchmark` to time mirror turns or `optics_lab --replay 2` to export the Switchyard solution as JSON. With Visual Studio the executable is `build/Release/optics_lab.exe`. With a single-configuration generator it is `build/optics_lab`.

The benchmark cycles through every mirror orientation, including turns outside the beam. It reports the median of nine batches of 1,048,576 turns per chamber after a warm-up. The timed region includes the model update and a path-length checksum. [Benchmark source](Tests/Benchmark.cpp)

| CPU model time per turn | First Light | Switchyard | Crosstalk |
| --- | ---: | ---: | ---: |
| Intel Core i7-1260P, Windows x64, MSVC 19.44, Release | 53.9 ns | 43.4 ns | 66.0 ns |

**Verification scope.** GitHub Actions builds and tests the optical model on Windows and Linux. In Unreal Editor, open **Tools > Session Frontend > Automation** and run the `SignalFoundry` group to check project wiring, material parameters and mesh winding. An editor build, a play session and GPU frame timings are still pending verification. [Model CI](https://github.com/Iaroslav44/signal-foundry/actions/workflows/optics.yml) and [engine tests](Source/SignalFoundry/Private/FoundrySmokeTests.cpp)
