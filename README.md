# Monte

Monte is a rendering playground where you can explore a scene of 2,000 helmets, change the lighting, and compare how fast different drawing methods render the same view.

![Monte showing the helmet grid and live performance controls](docs/monte.png)

## Dependencies

- A graphics driver with OpenGL 4.6 support
- A C++20 compiler, CMake 3.24 or newer, and Python 3 with Jinja2
- GLFW, GLAD, GLM, Assimp, stb_image and Dear ImGui

## Build and run

Run the commands from the project folder. The first build needs an internet connection.

### Windows 10/11 (x64)

Install Visual Studio 2022 Build Tools with **Desktop development with C++**, CMake and Python 3. Open PowerShell with `cmake` and `python` on your PATH. CMake downloads and builds the libraries automatically.

```powershell
python -m venv build/python
.\build\python\Scripts\python.exe -m pip install Jinja2
cmake -S . -B build/windows -G "Visual Studio 17 2022" -A x64 "-DPython_EXECUTABLE=$PWD/build/python/Scripts/python.exe"
cmake --build build/windows --config Release --parallel 4
.\build\windows\Release\monte.exe
```

### Debian 13

Install the system packages below. CMake fetches GLAD and Dear ImGui.

```bash
sudo apt install build-essential cmake libglfw3-dev libglm-dev libassimp-dev libstb-dev python3-jinja2
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j4
./build/release/monte
```

## Controls

- Hold the **right mouse button** to look around.
- Move with **WASD**. Press **Q** to descend or **E** to ascend.
- Open **Objects** to change the grid or **Lights** to edit the lighting.
- Press **Esc** to quit.

For a quick comparison, keep the camera still and toggle **Frustum culling**. Watch how the triangle count and frame time change, then try another **Renderer**.

[Technical guide and performance changes](Implementation.md) · [Full benchmarks](Benchmark.md) · [Asset credits and licenses](assets/README.md)
