# Monte

Monte is a rendering playground where you can explore a scene of 2,000 helmets, change the lighting, and compare how fast different drawing methods render the same view.

![Monte showing the helmet grid and live performance controls](docs/monte.png)

## Build and run

On Debian 13, run these commands from the project folder. The first build needs an internet connection.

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
