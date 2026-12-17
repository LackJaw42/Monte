# Monte

Monte is a C++20 and OpenGL 4.6 playground for measuring what happens when transform processing, visibility tests and draw submission move between the CPU and GPU. The startup scene contains 2,000 instances of Damaged Helmet in a 10 × 20 × 10 grid. Each helmet has 15,452 triangles.

![Close view of the PBR helmet grid with the GPU multi-draw path selected](docs/monte.png)

## Build and run

On Debian 13, install a working OpenGL 4.6 driver and these build dependencies.

~~~bash
sudo apt install build-essential cmake libglfw3-dev libglm-dev libassimp-dev libstb-dev python3-jinja2
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j4
./build/release/monte
~~~

CMake 3.24 or newer fetches pinned GLAD and Dear ImGui sources on first configuration. The executable loads assets and GLSL from the configured source directory. Keep the checkout in place or configure again after moving it.

On a hybrid NVIDIA laptop, select the discrete GPU with the following command.

~~~bash
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/release/monte
~~~

## Try an experiment

1. Hold the right mouse button to look around. Move with WASD, use Q and E to descend and ascend, and press Escape to exit.
2. Leave the camera still. Toggle **Frustum culling** and watch the submitted triangles and GPU time. The initial camera submits 178 of 2,000 helmets on the reference machine.
3. Switch **Renderer** and watch the CPU visibility, upload and draw stages. GPU submission counts come from the most recent completed sample and may lag the camera.
4. Under **Objects**, edit a pose, enable rotation or change the grid dimensions and click **Replace helmets with grid**. **Lights** edits directional, point and spot lights. Skybox visibility and image-based lighting have independent toggles.

The interactive window is fixed at 1280 × 720 and requests VSync. The CPU profiler shows a rolling 60-frame average and separates the buffer swap. The interactive GPU query includes UI rendering. Run the hidden benchmark for repeatable comparisons on a machine with an active display.

~~~bash
./build/release/monte --benchmark > build/results.csv
~~~

## Five paths through the same scene

| Renderer | Visibility and model data | Helmet submission |
|---|---|---|
| Individual | CPU tests each scene object's cached matrix | One indexed draw per survivor |
| Instanced (default) | CPU groups survivors by mesh and material | One instanced draw per nonempty batch |
| CPU SoA | Separate arrays for positions, rotations, scales and matrices. A list tracks rotating objects. | One compacted instance buffer |
| GPU indirect | Compute tests resident matrices and compacts survivors into a vertex buffer | One indexed indirect command |
| GPU multi-draw | Each workgroup handles up to 256 candidates and fills a separate command | One multi-draw call, eight commands for 2,000 helmets |

[main.cpp](src/main.cpp) owns the context-bound resources. Scene objects borrow their mesh and material. [Renderer](src/Renderer.hpp) selects a path and records CPU stages. The object paths retain support for different meshes and materials. The packed paths take advantage of the single shared mesh and material in this scene.

[InstanceData](src/InstanceData.hpp) rebuilds its structure of arrays on edits, path changes or grid changes. Only animated indices need new matrices between edits. Poses stay synchronized with the object editor. Static GPU matrices remain resident while the camera moves.

[GpuBatch](src/GpuBatch.hpp) binds three shader storage buffers for input matrices, output matrices and indirect commands. The [compute shader](shaders/cull.comp) projects transformed box half-axes onto the six frustum planes. Each survivor atomically reserves a slot in its command's range. Memory barriers make the generated counts and instance attributes visible to the draw. The CPU can submit the draw without reading the results. A separate fenced copy supplies UI statistics.

[Environment](src/Environment.hpp) filters a studio HDR panorama at startup. All paths use the same metallic-roughness PBR shader, normal mapping, diffuse irradiance, prefiltered specular reflections and skybox.

![Wide camera with 1,730 helmets submitted](docs/wide.png)

## What changed performance?

On the RTX 4060 Laptop GPU, culling cut the default instanced frame from 6.202 to 0.757 ms. In the wide view, GPU multi-draw saved CPU time while overall latency increased. The [benchmark report](Benchmark.md) includes the methodology, limitations, results and earlier cube experiments.

![CPU and frame latency by rendering path](docs/results.svg)

## Assets

See [asset credits](assets/README.md) and the [helmet terms](assets/DamagedHelmet/README.md). The original helmet carries a noncommercial license. Check those terms before redistributing the model or using the scene commercially.
