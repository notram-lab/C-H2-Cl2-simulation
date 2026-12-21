# H2 + Cl2 reaction – 3D particle simulation

A small C++ / OpenGL practice project: a real-time 3D particle simulation
of the H2 + Cl2 → 2 HCl reaction, with an ImGui control panel.

![Simulation screenshot](kep.png)

*Grey/white: hydrogen, red: chlorine, dark red: HCl (edit to match the program).*

## Structure

- `src/particle.h`, `src/particle.cpp` – particle system and physics
- `src/main.cpp` – OpenGL rendering, camera, ImGui UI
- [`anyag.md`](anyag.md) – step-by-step learning notes (in Hungarian)

## Build (Linux / WSL)

Requires: CMake ≥ 3.10, a C++17 compiler, GLFW, [glad](https://glad.dav1d.de/),
[GLM](https://github.com/g-truc/glm) and [Dear ImGui](https://github.com/ocornut/imgui).

```
cmake -S . -B build -DLIBS=/path/to/folder/with/glad-imgui-glm
cmake --build build
./build/proj1
```
