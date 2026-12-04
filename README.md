# OpenGL Template

A simple template for OpenGL 4.6 (core profile): draws a spinning 3D cube in the center of the window.

The code is structured after [TheCherno/Architecture](https://github.com/TheCherno/Architecture):

- `Core/` — a static library with the reusable application framework:
  - `Application` — owns the window and the layer stack, and runs the main loop
  - `Window` — wraps a GLFW window and turns GLFW callbacks into `Event`s
  - `Layer` — the unit of application logic: `OnEvent`, `OnUpdate(ts)`, `OnRender`
  - `Event`, `WindowEvents`, `InputEvents` — the event types and the `EventDispatcher`
  - `Renderer/` — OpenGL helpers (shader loading, debug message callback)
- `App/` — the executable: `Main.cpp` sets up the `Application` and pushes `AppLayer`, which draws the cube.
  Shaders live in `App/Shaders` and are copied next to the executable when it is built.

## Build

Generate project files/build using CMake, for example:
```
cmake -B build
cmake --build build
```
Then run `build/App/App`. Dependencies (GLFW, glad, GLM) are found on the system or fetched by `Dependencies.cmake`.
A C++23 compiler is required (`std::print`, `std::format`).
