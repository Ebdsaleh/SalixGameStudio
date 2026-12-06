# SalixGameStudio

*An experimental C++17 game engine featuring a custom reflection system, AI-assisted development tooling, and Python scripting.*

---

## About The Project

SalixGameStudio is an ambitious project that integrates several prototypes into a cohesive game engine. The core is written in modern C++ for high performance, while the architecture is designed to support and be enhanced by AI agents, streamlining the creative process. Game logic can be scripted using Python, providing a flexible and powerful workflow.

This repository tracks the development from its initial commit on **June 14, 2025**.

### Key Features

* **Custom Reflection System:** A custom-built, compile-time reflection system (`ByteMirror`) that automatically generates editor UI for C++ components, drives scene serialization, and enables deep editor integration.
* **Robust Editor Framework:** Built on a hardened implementation of Dear ImGui and ImGuizmo, featuring a custom panel architecture (`IPanel`, `LockablePanel`) that supports complex, multi-purpose editor windows.
* **AI-Assisted Development:** Core tooling designed to integrate with AI agents to aid in content creation and logic.
* **Modern C++ Core:** Built with C++17 for performance, safety, and access to modern language features.
* **Python Scripting:** A flexible and powerful game logic scripting layer supporting Python 3.13 and higher.
* **Cross-Platform Media Layer:** Uses the robust and battle-tested SDL2 library as its default windowing and input backend.

### Tech Stack

* **Language:** C++17
* **Media Layer:** SDL2 (v2.28.5)
* **GUI:** Dear ImGui (+ ImGuizmo)
* **Scripting:** Python 3.13+
* **Build System (Windows):** MSVC (x64) via batch scripts

---

## Getting Started

Follow these instructions to get a local copy up and running on Windows.

### Prerequisites

You must have **Visual Studio 2022** installed with the **"Desktop development with C++"** workload. This provides the required 64-bit MSVC compiler (`cl.exe`) and toolchain.

### Building and Running the Project

1.  **Clone the repository:**
    ```sh
    git clone [https://github.com/Ebdsaleh/SalixGameStudio.git](https://github.com/Ebdsaleh/SalixGameStudio.git)
    ```
2.  **Open the Correct Terminal:**
    From the Windows Start Menu, launch the **"x64 Native Tools Command Prompt for VS 2022"**. This is crucial for setting up the 64-bit build environment.

3.  **Navigate to the Project Directory:**
    ```batch
    cd SalixGameStudio
    ```
4.  **Build the Engine:**
    You can build in either Debug or Release mode. The scripts will automatically clean the build directory.

    *To build for **Debug**:*
    ```batch
    clean_build_debug.bat
    ```
    *To build for **Release**:*
    ```batch
    clean_build_release.bat
    ```

5.  **Run the Engine:**
    Convenience scripts are provided to run the correct executable.

    *To run the **Debug** build:*
    ```batch
    run_debug.bat
    ```
    *To run the **Release** build:*
    ```batch
    run_release.bat
    ```
    Alternatively, you can run the executable directly from the `build` folder:
    * `.\build\Debug\SalixGameStudio.exe`
    * `.\build\Release\SalixGameStudio.exe`

### Recommended Editor Docking Configuration

SalixGameStudio uses the Dear ImGui Docking branch for its customizable Editor workspace. For the best editing experience:

1. Dock the **Realm Designer** (`RealmDesignerPanel`) to the CENTER docking position first, so it fills the remaining available workspace.
2. Dock the **World Tree** (`WorldTreePanel`) to the WEST (left).
3. Dock the **Scrying Mirror** (`ScryingMirrorPanel`) to the EAST (right).
4. Dock or undock auxiliary panels, such as the Realm Portal and Camera Debug Info, as needed. The side panels may also be rearranged or undocked.

**Troubleshooting transform gizmos:** If dragging a transform gizmo moves the Editor layout rather than the selected entity, dock the Realm Designer to the central docking position and retry. This arrangement was observed to restore translation gizmo interaction during the Windows Debug smoke test (CRI058, 1 December 2026). It does not establish that all gizmo operations or entity duplication are free of defects.

### Full regression testing (CRI)

After building the test targets, run from Developer CMD:

```cmd
run_regression.bat
```

The runner executes Engine, Editor and Game even after a failure,
captures stdout and stderr plus dedicated doctest reports into a
unique timestamped run directory under the user's Desktop
SalixRegressionLogs folder, and returns a nonzero exit code if any
suite fails. After all suites finish, a verified ZIP of the complete
run directory is placed directly on the Desktop (or in the log root
if Desktop is unavailable), even for failed tests. Upload that single
ZIP when reporting results. The console prints suite summaries, combined
log and ZIP locations. Previous logs and archives are retained. ZIP
packaging failure also returns nonzero. Optional arguments are
Debug or Release (default Debug) and an absolute log directory.
Do not run concurrent full regressions in the same checkout.

See [the CRI regression evidence standard](docs/architecture/cri077k-regression-evidence-standard.md)
for provenance, failure isolation and closure requirements. A passing
rerun does not resolve an earlier intermittent failure.
