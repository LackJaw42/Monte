# How Monte renders the helmet grid

Monte draws the same scene five ways. Each path changes how the renderer finds visible helmets and sends them to the GPU. The camera, materials and lighting stay the same.

## What changed performance?

In the starting view, only 178 of 2,000 helmets intersect the camera frustum. Skipping the other 1,822 reduced frame time by **87.8%** with instancing enabled. Moving more work to the GPU had a different effect in the wide view, where 1,730 helmets remained visible.

![Wide view with 1,730 helmets submitted](docs/wide.png)

The table compares median times on an Intel Core i5-12450HX and an RTX 4060 Laptop GPU. Each percentage measures the change from the first time to the second. A negative value means less time spent. CPU submission measures how long the CPU takes to prepare and issue work. Frame time includes waiting for the GPU to finish.

| Implementation | Scene | Metric | Before (ms) | After (ms) | Change |
|---|---|---|---:|---:|---:|
| Enable frustum culling | Close | Frame | 6.20157 | 0.75674 | -87.8% |
| Individual → Instanced | Wide | CPU submission | 0.44018 | 0.06858 | -84.4% |
| Instanced → CPU SoA | All rotating | CPU transforms | 0.06539 | 0.04287 | -34.4% |
| CPU SoA → GPU indirect | All off-screen | Frame | 0.74712 | 0.04093 | -94.5% |
| GPU indirect → GPU multi-draw | Wide | Frame | 5.60600 | 5.59202 | -0.2% |
| Individual → GPU multi-draw | Wide | CPU submission | 0.44018 | 0.00884 | -98.0% |
| Individual → GPU multi-draw | Wide | Frame | 5.20103 | 5.59202 | +7.5% |

In the wide view, multi-draw freed up CPU time while the frame took longer to finish. The GPU was already doing most of the work. The difference between the two indirect paths was just 0.014 ms, too small to call a clear win. The off-screen test isolates the cost of checking 100,000 static objects with no helmets to draw.

![CPU submission and frame time by rendering path](docs/results.svg)

These figures use the median of three runs for each metric. The [recorded measurements](docs/measurements.csv) and [benchmark report](Benchmark.md) cover the test conditions, all six scenes and the earlier cube experiments.

## Rendering paths

[main.cpp](src/main.cpp) owns the mesh, material and graphics resources. Scene objects borrow the mesh and material and store their own transforms. [Renderer](src/Renderer.hpp) selects the path and times each stage.

1. **Individual** checks each object's bounding box against the six camera planes. It sends a model matrix and issues one indexed draw for every visible helmet.
2. **Instanced** groups visible objects by mesh and material. Each [batch](src/RenderBatch.hpp) uploads the visible matrices and draws all its instances in one call. This is the default.
3. **CPU SoA** stores positions, rotations, scales and matrices in separate arrays. [InstanceData](src/InstanceData.hpp) tracks rotating objects so static poses need no per-frame updates. A single pass tests visibility and packs the surviving matrices into the draw buffer.
4. **GPU indirect** keeps static matrices on the GPU. A [compute shader](shaders/cull.comp) checks visibility, copies each surviving matrix into an output buffer and increments the draw command's instance count. The CPU issues the draw without reading that count first.
5. **GPU multi-draw** gives each group of up to 256 objects its own output range and draw command. One call submits all eight commands for the default grid.

The last three paths assume one shared mesh and material. Editing the grid or switching paths rebuilds the packed data. When a pose changes, the GPU paths upload the full input array. The CPU SoA path uploads only visible matrices.

### GPU synchronization

[GpuBatch](src/GpuBatch.hpp) uses three shader storage buffers for input matrices, visible matrices and draw commands. Each visible instance claims a unique slot with an atomic increment. Memory barriers make the shader's writes available to vertex fetches and indirect draws. The UI reads a separate copy after a GPU fence signals completion, so displayed counts can lag behind the camera.

### Scene and lighting

The default grid measures 10 × 20 × 10. Each [Damaged Helmet](assets/DamagedHelmet/README.md) contains 15,452 triangles. [Assimp imports the mesh](src/LoadMesh.hpp), and the [material](src/Material.hpp) binds base color, metallic-roughness, normal, occlusion and emissive maps. At startup, [Environment](src/Environment.hpp) filters a studio panorama for diffuse lighting and reflections. The skybox uses the same panorama.

## Requirements and testing

Monte uses C++20, OpenGL 4.6 and CMake 3.24 or newer. CMake fetches GLAD and Dear ImGui on first configuration. The executable loads shaders and assets from the configured source directory. Reconfigure after moving the checkout.

Follow the [build instructions](README.md#build-and-run). On a hybrid NVIDIA laptop, use the discrete GPU with this command.

```bash
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/release/monte
```

The 1280 × 720 interactive window requests VSync. The CPU profiler averages 60 frames and reports buffer swaps separately. Interactive GPU time includes the UI. To measure the scene alone, run the hidden benchmark with an active display.

```bash
./build/release/monte --benchmark > build/results.csv
```
