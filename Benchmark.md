# Monte v1.0 measurements

**Frustum culling gave the biggest saving in the default view.** With CPU instancing, rejecting 1,822 of 2,000 helmets reduced median frame latency from 6.202 to 0.757 ms. That is an 8.2× speedup on this camera and machine.

![CPU submission and frame latency in three views](docs/results.svg)

## How to read the results

- **CPU-bound case.** Looking away from 100,000 static objects isolates traversal. The instanced CPU path spent 0.297 ms checking transforms and 0.837 ms testing visibility. Packed arrays brought total CPU submission down from 1.145 to 0.725 ms. Keeping matrices resident on the GPU and dispatching one indirect draw reduced frame latency to 0.041 ms. This extreme case has zero visible helmets.
- **GPU-bound case.** The wide camera submitted 1,730 helmets, about 26.7 million triangles. Switching from individual draws to multi-draw reduced CPU submission from 0.440 to 0.009 ms. Frame latency increased from 5.201 to 5.592 ms. The GPU already dominated the frame. The measurements alone cannot identify the specific GPU stage responsible.
- **Animation.** Rotating all 2,000 helmets reduced the benefit of retaining static data. The packed transform pass took 0.043 ms against 0.065 ms for object instancing. Changing even one pose currently uploads the entire GPU input array. The CPU SoA path uploads just the visible matrices.
- **Single versus multi-draw.** One material and mesh already fit in a single command. The wide-view difference between the two GPU paths was 0.014 ms. Treat small differences as noise until reproduced across more runs. The default remains CPU instancing.

## Method

Measured 17 December 2026 on Debian 13, Intel Core i5-12450HX, NVIDIA GeForce RTX 4060 Laptop GPU, OpenGL 4.6, NVIDIA 550.163.01, GCC 14.2, CMake Release with -O3 and NDEBUG.

Run the [Release build](README.md#build-and-run) three times from the repository root.

~~~bash
for run in 1 2 3; do
    __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia \
        ./build/release/monte --benchmark > "build/run-$run.csv" || exit 1
done
~~~

Each process renders the same six cases and five paths in fixed order. Each combination starts with fresh objects and runs 10 warmup frames and 30 measured frames. The table gives the median of the three per-run medians for each metric. [All 90 per-run rows](docs/measurements.csv) include CPU transform and visibility times. In GPU modes the CPU visibility column measures dispatch overhead. The SoA visibility column includes compaction.

The hidden 1280 × 720 OpenGL window uses the same mesh, materials, four lights, IBL, skybox, 45° vertical FOV and 0.1–100 clipping range as the interactive renderer. No ImGui, presentation, VSync, loading, initial packing or screenshot capture enters the timed region. The benchmark advances animation by 1/60 second per frame. GPU clocks and thermals were uncontrolled.

- CPU time covers clearing, transforms, visibility, buffer updates and submitting the scene and skybox. It ends before the explicit wait.
- GPU time uses GL_TIME_ELAPSED around the clear through skybox draw. It can include idle gaps between commands.
- Frame time measures elapsed wall time through glFinish. This serializes frames to isolate latency. CPU and GPU work overlap within a frame, so adding their medians would double count work. Interactive FPS also depends on frame overlap, presentation and UI work.

The close view uses the startup camera. Small reduces the grid to 10 × 2 × 10. Wide looks down −Z from (0, 33, 55). Unculled uses the close camera without frustum tests. Animated uses the close camera and rotates every helmet at 0.5 radians per second. Away faces +Z from (0, 0, 4) with a 100 × 100 × 10 grid.

After each combination, the runner checks the final submitted count and RGB image against individual draws under identical settings. It fails on a count mismatch, OpenGL error or more than 0.1% differing color channels, allowing for equal-depth ties in GPU compaction. All final comparisons were pixel-identical in these runs. Submitted counts below refer to the final frame.

## Release results

| View | Submitted / total | Path | CPU (ms) | GPU (ms) | Frame (ms) |
|---|---:|---|---:|---:|---:|
| small | 126 / 200 | Individual | 0.0345 | 0.4045 | 0.4497 |
| small | 126 / 200 | Instanced | 0.0098 | 0.5120 | 0.5333 |
| small | 126 / 200 | CPU SoA | 0.0089 | 0.5407 | 0.5609 |
| small | 126 / 200 | GPU indirect | 0.0073 | 0.5663 | 0.5839 |
| small | 126 / 200 | GPU multi-draw | 0.0295 | 0.5765 | 0.5927 |
| close | 178 / 2000 | Individual | 0.0685 | 0.6892 | 0.7699 |
| close | 178 / 2000 | Instanced | 0.0322 | 0.7117 | 0.7567 |
| close | 178 / 2000 | CPU SoA | 0.0304 | 0.6984 | 0.7410 |
| close | 178 / 2000 | GPU indirect | 0.0288 | 0.7910 | 0.8065 |
| close | 178 / 2000 | GPU multi-draw | 0.0074 | 0.7470 | 0.7654 |
| wide | 1730 / 2000 | Individual | 0.4402 | 4.9633 | 5.2010 |
| wide | 1730 / 2000 | Instanced | 0.0686 | 5.3576 | 5.4536 |
| wide | 1730 / 2000 | CPU SoA | 0.0602 | 5.4200 | 5.5013 |
| wide | 1730 / 2000 | GPU indirect | 0.0089 | 5.5731 | 5.6060 |
| wide | 1730 / 2000 | GPU multi-draw | 0.0088 | 5.5716 | 5.5920 |
| unculled | 2000 / 2000 | Individual | 0.4577 | 5.6310 | 5.8323 |
| unculled | 2000 / 2000 | Instanced | 0.0257 | 6.1460 | 6.2016 |
| unculled | 2000 / 2000 | CPU SoA | 0.0225 | 6.1496 | 6.2030 |
| unculled | 2000 / 2000 | GPU indirect | 0.0088 | 6.4195 | 6.4398 |
| unculled | 2000 / 2000 | GPU multi-draw | 0.0089 | 6.1947 | 6.2164 |
| animated | 177 / 2000 | Individual | 0.1329 | 0.5724 | 0.7130 |
| animated | 177 / 2000 | Instanced | 0.0965 | 0.6205 | 0.7278 |
| animated | 177 / 2000 | CPU SoA | 0.0733 | 0.6994 | 0.7845 |
| animated | 177 / 2000 | GPU indirect | 0.0545 | 0.8172 | 0.8834 |
| animated | 177 / 2000 | GPU multi-draw | 0.0545 | 0.8079 | 0.8743 |
| away | 0 / 100000 | Individual | 1.1445 | 0.0143 | 1.1721 |
| away | 0 / 100000 | Instanced | 1.1449 | 0.0123 | 1.1695 |
| away | 0 / 100000 | CPU SoA | 0.7248 | 0.0123 | 0.7471 |
| away | 0 / 100000 | GPU indirect | 0.0072 | 0.0246 | 0.0409 |
| away | 0 / 100000 | GPU multi-draw | 0.0072 | 0.0266 | 0.0432 |

---

The following historical cube tests used different geometry, instrumentation and configurations. Compare results within each experiment.

# Monte renderer baseline

Measured on 17 December 2026 with the working tree at commit `4984da2` plus the local multi-object and cube grid changes.

## Results

Each column reports the median of three runs. Times are milliseconds per frame. Draws count cube submissions only. Timings include the debug panel and light markers.

| Cubes | Columns × rows | Draws/frame | FPS | Frame (ms) | CPU (ms) | GPU (ms) | Swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 20 × 10 | 200 | 1,824.3 | 0.548 | 0.171 | 0.046 | 0.378 |
| 500 | 20 × 25 | 500 | 1,413.5 | 0.707 | 0.341 | 0.048 | 0.365 |
| 1,000 | 40 × 25 | 1,000 | 995.7 | 1.004 | 0.633 | 0.052 | 0.368 |
| 2,500 | 50 × 50 | 2,500 | 489.5 | 2.043 | 1.483 | 0.105 | 0.444 |
| 5,000 | 100 × 50 | 5,000 | 264.8 | 3.776 | 2.913 | 0.267 | 0.825 |
| 10,000 | 100 × 100 | 10,000 | 128.4 | 7.790 | 5.749 | 3.019 | 2.110 |

## Interpretation

CPU time rose from 0.171 ms to 5.749 ms as the cube count increased 50×. CPU submission is a good first profiling target. At 10,000 cubes, buffer swapping also took about 2.1 ms per frame. At 5,000 cubes, swap time varied from 0.734 to 2.599 ms while CPU time stayed near 2.91 ms. Use repeated runs when comparing changes.

The camera stayed fixed. As the grid grew, more cubes fell outside the view or beyond the 100-unit far plane. Monte still submitted every cube. This test measures submission scaling with changing visibility. It does not hold visible geometry or pixel coverage constant.

## OpenGL call count

Counting calls in `SceneObject::draw` and its helpers gives 10 per cube. Each cube performs three uniform location lookups, three uniform writes, two texture binds, one VAO bind and one draw. Another eight calls set the viewport, clear the framebuffer and update three camera uniforms. At 200 cubes that is **2,008 application OpenGL calls per frame**, excluding initialization, ImGui, timer queries and presentation. This count comes from the source code, not a driver trace.

All cubes share one shader, mesh and material. The repeated material updates, texture and VAO binds, uniform lookups and model matrix calculations for static objects are candidates to investigate. These measurements do not isolate their individual costs.

## Test conditions

- Intel Core i5-12450HX and NVIDIA GeForce RTX 4060 Laptop GPU, OpenGL 4.6, NVIDIA driver 550.163.01.
- CMake Release, GCC 14.2, C++20, `-O3 -DNDEBUG`. A temporary build used `glfwSwapInterval(0)` and `__GL_SYNC_TO_VBLANK=0`. Normal application settings were unchanged.
- 1280 × 720 framebuffer. Camera at (3, 2.3, 4.5) looking at the origin, 45° vertical field of view. Camera movement and UI input disabled for repeatability.
- Static cubes spaced 3.5 units apart. Row one centered at the origin, additional rows along negative Z. Shared crate material, one directional light, two point lights and one spotlight. Depth testing and back-face culling enabled.
- Each run used a 0.5 s warm-up and at least 1.5 s of measurement. Pass 1 ran in ascending order and pass 2 in descending order. Pass 3 ran 2,500, 5,000, 10,000, 200, 500 and 1,000 cubes.
- FPS equals completed frames divided by elapsed wall time including swaps. Frame time is the reciprocal in milliseconds. CPU is mean elapsed time from before event polling through draw submission, excluding swap. Swap measures time inside `glfwSwapBuffers` and can include waiting for the driver or presentation.
- GPU is the mean of fresh asynchronous `GL_TIME_ELAPSED` samples covering the scene and UI. The first completed sample after warm-up was discarded. This interval can include gaps between GPU commands. CPU and GPU overlap, so their times should not be added.

## Individual runs

| Cubes | Pass | Frames | GPU samples | FPS | CPU (ms) | GPU (ms) | Swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 1 | 2,688 | 2,687 | 1,791.7 | 0.171 | 0.046 | 0.387 |
| 200 | 2 | 2,745 | 2,744 | 1,829.4 | 0.168 | 0.046 | 0.378 |
| 200 | 3 | 2,737 | 2,736 | 1,824.3 | 0.171 | 0.046 | 0.377 |
| 500 | 1 | 2,145 | 2,144 | 1,429.6 | 0.335 | 0.048 | 0.365 |
| 500 | 2 | 2,115 | 2,114 | 1,409.7 | 0.341 | 0.051 | 0.368 |
| 500 | 3 | 2,121 | 2,120 | 1,413.5 | 0.342 | 0.048 | 0.365 |
| 1,000 | 1 | 1,494 | 1,493 | 995.7 | 0.637 | 0.052 | 0.368 |
| 1,000 | 2 | 1,391 | 1,390 | 926.7 | 0.626 | 0.126 | 0.453 |
| 1,000 | 3 | 1,499 | 1,498 | 998.8 | 0.633 | 0.052 | 0.368 |
| 2,500 | 1 | 735 | 734 | 489.5 | 1.599 | 0.105 | 0.444 |
| 2,500 | 2 | 651 | 650 | 433.9 | 1.479 | 0.205 | 0.826 |
| 2,500 | 3 | 800 | 799 | 532.8 | 1.483 | 0.077 | 0.394 |
| 5,000 | 1 | 398 | 397 | 264.8 | 2.951 | 0.267 | 0.825 |
| 5,000 | 2 | 273 | 272 | 181.4 | 2.913 | 0.460 | 2.599 |
| 5,000 | 3 | 412 | 411 | 274.4 | 2.910 | 0.261 | 0.734 |
| 10,000 | 1 | 193 | 192 | 128.4 | 5.680 | 2.921 | 2.110 |
| 10,000 | 2 | 189 | 188 | 125.8 | 5.749 | 3.082 | 2.202 |
| 10,000 | 3 | 195 | 194 | 129.5 | 5.750 | 3.019 | 1.972 |

## Explicit uniform locations

On 17 December 2026, the renderer used numeric uniform locations for camera, light, model and material uploads. At **10,000 cubes**, median CPU time fell from **5.749 to 4.287 ms** per frame, saving **1.462 ms (25.4%)**. Throughput rose from **128.4 to 169.7 FPS**.

The test used an isolated copy of the source, shaders and assets taken before the next optimization. It retained one draw per cube and all per-object material, texture and VAO updates. At 10,000 cubes this removed 30,003 name lookups per steady-state frame by source count.

The same RTX 4060, driver, Release settings, grid dimensions, camera, UI, warm-up, measurement interval and pass order described above were used. Changes compare three-run medians with the original baseline using unrounded values. Negative CPU changes mean less time spent per frame.

| Cubes | FPS | FPS change | Frame (ms) | Baseline CPU (ms) | CPU (ms) | CPU time change | GPU (ms) | Swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 1,946.6 | +6.7% | 0.514 | 0.171 | 0.137 | -19.7% | 0.047 | 0.377 |
| 500 | 1,586.1 | +12.2% | 0.630 | 0.341 | 0.262 | -23.2% | 0.048 | 0.367 |
| 1,000 | 1,175.1 | +18.0% | 0.851 | 0.633 | 0.481 | -24.0% | 0.052 | 0.370 |
| 2,500 | 660.7 | +35.0% | 1.514 | 1.483 | 1.118 | -24.6% | 0.078 | 0.396 |
| 5,000 | 369.1 | +39.4% | 2.710 | 2.913 | 2.173 | -25.4% | 0.215 | 0.537 |
| 10,000 | 169.7 | +32.2% | 5.894 | 5.749 | 4.287 | -25.4% | 2.167 | 1.615 |

### Individual runs with explicit locations

| Cubes | Pass | Frames | GPU samples | FPS | CPU (ms) | GPU (ms) | Swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 1 | 2,720 | 2,719 | 1,812.8 | 0.147 | 0.047 | 0.405 |
| 200 | 2 | 2,957 | 2,956 | 1,971.2 | 0.132 | 0.047 | 0.376 |
| 200 | 3 | 2,920 | 2,919 | 1,946.6 | 0.137 | 0.046 | 0.377 |
| 500 | 1 | 2,392 | 2,391 | 1,594.5 | 0.261 | 0.048 | 0.366 |
| 500 | 2 | 2,380 | 2,379 | 1,586.1 | 0.262 | 0.048 | 0.368 |
| 500 | 3 | 2,377 | 2,376 | 1,584.1 | 0.264 | 0.049 | 0.367 |
| 1,000 | 1 | 1,763 | 1,762 | 1,175.1 | 0.481 | 0.052 | 0.370 |
| 1,000 | 2 | 1,696 | 1,695 | 1,130.3 | 0.487 | 0.077 | 0.398 |
| 1,000 | 3 | 1,781 | 1,780 | 1,187.3 | 0.473 | 0.052 | 0.369 |
| 2,500 | 1 | 992 | 991 | 660.7 | 1.118 | 0.078 | 0.396 |
| 2,500 | 2 | 901 | 900 | 600.0 | 1.142 | 0.173 | 0.524 |
| 2,500 | 3 | 1,000 | 999 | 666.2 | 1.109 | 0.075 | 0.392 |
| 5,000 | 1 | 554 | 553 | 369.1 | 2.173 | 0.215 | 0.537 |
| 5,000 | 2 | 326 | 325 | 216.8 | 2.204 | 0.363 | 2.408 |
| 5,000 | 3 | 554 | 553 | 369.2 | 2.173 | 0.213 | 0.535 |
| 10,000 | 1 | 256 | 255 | 169.7 | 4.280 | 2.156 | 1.615 |
| 10,000 | 2 | 239 | 238 | 158.7 | 4.287 | 2.167 | 2.013 |
| 10,000 | 3 | 265 | 264 | 176.7 | 4.290 | 2.287 | 1.370 |

### Reading the comparison

CPU time fell at all six sizes. At 10,000 cubes the three CPU measurements were within 0.011 ms of each other. GPU elapsed time also fell from 3.019 to 2.167 ms there. The timer includes gaps between submitted commands, so this does not establish that shader execution itself got faster.

Swap time still varied considerably. At 5,000 cubes, pass 2 spent 2.408 ms swapping buffers and reached 216.8 FPS, while the other two passes spent about 0.54 ms swapping and reached about 369 FPS. Use CPU time alongside FPS when evaluating the next change.

## Mesh and material state tracking

At **10,000 cubes**, median CPU time fell from **4.287 to 2.080 ms** per frame (51.5% lower) and throughput rose from **169.7 to 395.2 FPS**. The renderer still issued 10,000 cube draws and recalculated each model matrix every frame.

This 17 December 2026 test used an isolated snapshot before transform caching. The Release build, RTX 4060, VSync setting, scene, grid dimensions, timing intervals and three pass orders matched the preceding test. Percentages compare unrounded medians against the **explicit uniform locations** version.

The grid shares one mesh and material. Each frame now needs one VAO bind, two texture binds and two material uniform writes across the grid. Including one matrix upload and one draw per cube, the source count at 10,000 cubes falls from 70,000 to 20,005 object-related OpenGL calls. Scenes with frequent material or mesh changes will need more binds.

| Cubes | FPS | FPS change | Frame (ms) | Previous CPU (ms) | CPU (ms) | CPU time change | GPU (ms) | Swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 1,807.9 | -7.1% | 0.553 | 0.137 | 0.096 | -29.7% | 0.048 | 0.452 |
| 500 | 1,752.9 | +10.5% | 0.570 | 0.262 | 0.159 | -39.2% | 0.049 | 0.411 |
| 1,000 | 1,539.8 | +31.0% | 0.649 | 0.481 | 0.264 | -45.2% | 0.051 | 0.385 |
| 2,500 | 1,028.0 | +55.6% | 0.973 | 1.118 | 0.566 | -49.3% | 0.072 | 0.401 |
| 5,000 | 645.1 | +74.8% | 1.550 | 2.173 | 1.086 | -50.0% | 0.114 | 0.451 |
| 10,000 | 395.2 | +132.9% | 2.531 | 4.287 | 2.080 | -51.5% | 0.908 | 0.416 |

### Individual runs with state tracking

| Cubes | Pass | Frames | GPU samples | FPS | CPU (ms) | GPU (ms) | Swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 1 | 2,709 | 2,708 | 1,805.5 | 0.096 | 0.048 | 0.457 |
| 200 | 2 | 2,712 | 2,711 | 1,807.9 | 0.101 | 0.048 | 0.452 |
| 200 | 3 | 2,821 | 2,820 | 1,880.6 | 0.095 | 0.047 | 0.436 |
| 500 | 1 | 2,630 | 2,629 | 1,752.9 | 0.159 | 0.049 | 0.411 |
| 500 | 2 | 2,612 | 2,611 | 1,741.0 | 0.160 | 0.049 | 0.414 |
| 500 | 3 | 2,698 | 2,697 | 1,798.7 | 0.158 | 0.048 | 0.398 |
| 1,000 | 1 | 2,290 | 2,289 | 1,526.6 | 0.270 | 0.051 | 0.385 |
| 1,000 | 2 | 2,310 | 2,309 | 1,539.8 | 0.264 | 0.051 | 0.386 |
| 1,000 | 3 | 2,322 | 2,321 | 1,548.0 | 0.261 | 0.051 | 0.385 |
| 2,500 | 1 | 1,556 | 1,555 | 1,036.8 | 0.566 | 0.072 | 0.398 |
| 2,500 | 2 | 1,543 | 1,542 | 1,028.0 | 0.552 | 0.091 | 0.421 |
| 2,500 | 3 | 1,542 | 1,541 | 1,027.7 | 0.572 | 0.072 | 0.401 |
| 5,000 | 1 | 1,003 | 1,002 | 668.0 | 1.058 | 0.112 | 0.439 |
| 5,000 | 2 | 869 | 868 | 578.9 | 1.086 | 0.216 | 0.641 |
| 5,000 | 3 | 968 | 967 | 645.1 | 1.099 | 0.114 | 0.451 |
| 10,000 | 1 | 605 | 604 | 402.9 | 2.069 | 0.888 | 0.413 |
| 10,000 | 2 | 593 | 592 | 394.8 | 2.080 | 0.913 | 0.453 |
| 10,000 | 3 | 593 | 592 | 395.2 | 2.115 | 0.908 | 0.416 |

### Reading the comparison

CPU time fell at all six sizes. At 200 cubes, FPS fell 7.1% because the increase in median swap time (0.377 to 0.452 ms) outweighed the CPU saving. At 10,000 cubes, swap time fell from 1.615 to 0.416 ms, contributing to the FPS gain. The timings come from separate runs, so the CPU comparison is more informative about submission cost than FPS alone.

## Model matrix caching

Measured on 17 December 2026. **Caching saved 0.103 ms per frame at 10,000 stationary cubes** and reduced CPU time in all three stationary passes at that size. The benefit shrank with more rotation. When all 10,000 cubes rotated, the difference changed sign between passes, so the 0.7% median increase is inconclusive.

| Rotating at 10,000 cubes | CPU change | Uncached FPS | Cached FPS |
|---:|---:|---:|---:|
| 0% | −5.0% | 384.5 | 400.9 |
| 50% | −1.9% | 380.8 | 385.1 |
| 100% | +0.7% | 383.3 | 381.3 |

A clean transform skips matrix construction. Each cube still needs a matrix upload and a draw call, even when stationary. The 0% case uses a fresh control run, which measured 384.5 FPS at 10,000 cubes compared with 395.2 FPS in the earlier state-tracking test.

### Method

Both builds used mesh and material state tracking, explicit uniform locations and one draw per cube. The uncached build used the previous state-tracking source. The cached build included the new transform accessors and dirty flag. Both used identical shaders, assets and benchmark loops. The comparison measures the full implementation change, including the larger transform and the updated ImGui controls.

- The same Release settings, RTX 4060, 1280 × 720 framebuffer, fixed camera, lighting, grid spacing and disabled VSync applied to both builds.
- Each grid started with zero rotation. Either no cubes, every other cube, or all cubes rotated around Y at 0.5 radians per second. Every cube still uploaded a model matrix on each frame.
- Three passes covered six grid sizes and three rotation levels per build, for 108 runs. Each run had a 0.5 s warm-up and at least 1.5 s of measurement. The warm-up excludes the initial cost of populating the cache.
- Grid order followed the original three passes. The starting rotation level cycled across grids and passes. The uncached build ran first in passes 1 and 3, and the cached build ran first in pass 2.
- Each column reports the median of three runs. Changes use unrounded medians from these fresh runs. A negative CPU change means less time spent per frame. FPS includes buffer swaps, which can vary independently of CPU time.

### 0% rotating

| Cubes | Uncached CPU (ms) | Cached CPU (ms) | CPU change | Uncached FPS | Cached FPS | FPS change | Cached frame (ms) | Cached GPU (ms) | Cached swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 0.085 | 0.085 | -0.3% | 2,006.4 | 1,945.3 | -3.0% | 0.514 | 0.047 | 0.429 |
| 500 | 0.160 | 0.142 | -11.3% | 1,783.0 | 1,892.8 | +6.2% | 0.528 | 0.048 | 0.388 |
| 1,000 | 0.257 | 0.242 | -5.8% | 1,582.0 | 1,616.1 | +2.2% | 0.619 | 0.051 | 0.377 |
| 2,500 | 0.566 | 0.537 | -5.1% | 1,043.3 | 1,074.4 | +3.0% | 0.931 | 0.072 | 0.394 |
| 5,000 | 1.074 | 1.017 | -5.3% | 630.7 | 655.7 | +4.0% | 1.525 | 0.186 | 0.511 |
| 10,000 | 2.073 | 1.970 | -5.0% | 384.5 | 400.9 | +4.3% | 2.494 | 0.889 | 0.523 |

### 50% rotating

| Cubes | Uncached CPU (ms) | Cached CPU (ms) | CPU change | Uncached FPS | Cached FPS | FPS change | Cached frame (ms) | Cached GPU (ms) | Cached swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 0.093 | 0.090 | -3.1% | 1,941.2 | 1,869.8 | -3.7% | 0.535 | 0.048 | 0.445 |
| 500 | 0.158 | 0.152 | -3.6% | 1,787.8 | 1,825.6 | +2.1% | 0.548 | 0.048 | 0.395 |
| 1,000 | 0.259 | 0.249 | -3.7% | 1,579.2 | 1,592.2 | +0.8% | 0.628 | 0.051 | 0.378 |
| 2,500 | 0.568 | 0.556 | -2.1% | 1,034.4 | 1,053.8 | +1.9% | 0.949 | 0.072 | 0.393 |
| 5,000 | 1.084 | 1.059 | -2.3% | 645.9 | 649.9 | +0.6% | 1.539 | 0.143 | 0.467 |
| 10,000 | 2.103 | 2.064 | -1.9% | 380.8 | 385.1 | +1.1% | 2.597 | 0.927 | 0.527 |

### 100% rotating

| Cubes | Uncached CPU (ms) | Cached CPU (ms) | CPU change | Uncached FPS | Cached FPS | FPS change | Cached frame (ms) | Cached GPU (ms) | Cached swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 0.096 | 0.092 | -3.9% | 1,948.2 | 1,941.2 | -0.4% | 0.515 | 0.047 | 0.423 |
| 500 | 0.160 | 0.152 | -4.9% | 1,840.1 | 1,879.4 | +2.1% | 0.532 | 0.048 | 0.380 |
| 1,000 | 0.257 | 0.258 | +0.5% | 1,589.3 | 1,577.2 | -0.8% | 0.634 | 0.051 | 0.376 |
| 2,500 | 0.565 | 0.572 | +1.2% | 1,036.9 | 1,035.2 | -0.2% | 0.966 | 0.073 | 0.393 |
| 5,000 | 1.074 | 1.095 | +2.0% | 629.4 | 608.6 | -3.3% | 1.643 | 0.180 | 0.517 |
| 10,000 | 2.083 | 2.098 | +0.7% | 383.3 | 381.3 | -0.5% | 2.623 | 0.939 | 0.525 |

<details>
<summary>All 54 paired measurements (108 runs)</summary>

Each pair lists uncached / cached. Times are per-frame means for each run.

| Rotating | Cubes | Pass | Frames | GPU samples | FPS | CPU (ms) | GPU (ms) | Swap (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 0% | 200 | 1 | 2,866 / 3,031 | 2,865 / 3,030 | 1,910.6 / 2,020.4 | 0.094 / 0.085 | 0.047 / 0.047 | 0.429 / 0.410 |
| 0% | 200 | 2 | 3,010 / 2,907 | 3,009 / 2,906 | 2,006.4 / 1,937.5 | 0.085 / 0.082 | 0.047 / 0.047 | 0.413 / 0.434 |
| 0% | 200 | 3 | 3,075 / 2,919 | 3,074 / 2,918 | 2,049.9 / 1,945.3 | 0.085 / 0.085 | 0.046 / 0.047 | 0.402 / 0.429 |
| 0% | 500 | 1 | 2,702 / 2,926 | 2,701 / 2,925 | 1,801.1 / 1,950.5 | 0.160 / 0.142 | 0.048 / 0.048 | 0.395 / 0.371 |
| 0% | 500 | 2 | 2,646 / 2,840 | 2,645 / 2,839 | 1,763.7 / 1,892.8 | 0.162 / 0.140 | 0.048 / 0.048 | 0.405 / 0.388 |
| 0% | 500 | 3 | 2,675 / 2,736 | 2,674 / 2,735 | 1,783.0 / 1,823.4 | 0.157 / 0.149 | 0.048 / 0.048 | 0.403 / 0.399 |
| 0% | 1,000 | 1 | 2,338 / 2,387 | 2,337 / 2,386 | 1,558.7 / 1,591.2 | 0.263 / 0.247 | 0.052 / 0.052 | 0.378 / 0.382 |
| 0% | 1,000 | 2 | 2,384 / 2,447 | 2,383 / 2,446 | 1,589.0 / 1,630.8 | 0.254 / 0.239 | 0.051 / 0.051 | 0.375 / 0.374 |
| 0% | 1,000 | 3 | 2,374 / 2,425 | 2,373 / 2,424 | 1,582.0 / 1,616.1 | 0.257 / 0.242 | 0.051 / 0.051 | 0.375 / 0.377 |
| 0% | 2,500 | 1 | 1,567 / 1,612 | 1,566 / 1,611 | 1,044.1 / 1,074.4 | 0.565 / 0.537 | 0.072 / 0.072 | 0.393 / 0.394 |
| 0% | 2,500 | 2 | 1,508 / 1,601 | 1,507 / 1,600 | 1,005.0 / 1,066.8 | 0.566 / 0.521 | 0.108 / 0.093 | 0.428 / 0.416 |
| 0% | 2,500 | 3 | 1,566 / 1,613 | 1,565 / 1,612 | 1,043.3 / 1,075.1 | 0.566 / 0.537 | 0.074 / 0.072 | 0.393 / 0.394 |
| 0% | 5,000 | 1 | 947 / 984 | 946 / 983 | 630.7 / 655.7 | 1.070 / 1.014 | 0.191 / 0.186 | 0.515 / 0.511 |
| 0% | 5,000 | 2 | 935 / 965 | 934 / 964 | 623.0 / 642.9 | 1.083 / 1.037 | 0.196 / 0.190 | 0.522 / 0.519 |
| 0% | 5,000 | 3 | 989 / 1,031 | 988 / 1,030 | 659.1 / 687.1 | 1.074 / 1.017 | 0.121 / 0.116 | 0.443 / 0.438 |
| 0% | 10,000 | 1 | 557 / 602 | 556 / 601 | 371.0 / 400.9 | 2.082 / 1.970 | 0.938 / 0.889 | 0.614 / 0.524 |
| 0% | 10,000 | 2 | 577 / 602 | 576 / 601 | 384.5 / 400.8 | 2.072 / 1.971 | 0.928 / 0.889 | 0.528 / 0.523 |
| 0% | 10,000 | 3 | 578 / 607 | 577 / 606 | 384.8 / 404.1 | 2.073 / 1.957 | 0.927 / 0.881 | 0.525 / 0.518 |
| 50% | 200 | 1 | 2,919 / 2,793 | 2,918 / 2,792 | 1,945.4 / 1,861.8 | 0.090 / 0.088 | 0.047 / 0.049 | 0.424 / 0.449 |
| 50% | 200 | 2 | 2,906 / 2,805 | 2,905 / 2,804 | 1,937.3 / 1,869.8 | 0.096 / 0.090 | 0.047 / 0.048 | 0.420 / 0.445 |
| 50% | 200 | 3 | 2,912 / 2,857 | 2,911 / 2,856 | 1,941.2 / 1,904.4 | 0.093 / 0.090 | 0.048 / 0.048 | 0.422 / 0.435 |
| 50% | 500 | 1 | 2,682 / 2,886 | 2,681 / 2,885 | 1,787.8 / 1,923.7 | 0.158 / 0.148 | 0.049 / 0.048 | 0.401 / 0.372 |
| 50% | 500 | 2 | 2,643 / 2,739 | 2,642 / 2,738 | 1,761.9 / 1,825.6 | 0.168 / 0.153 | 0.048 / 0.048 | 0.400 / 0.395 |
| 50% | 500 | 3 | 2,794 / 2,683 | 2,793 / 2,682 | 1,862.6 / 1,788.5 | 0.153 / 0.152 | 0.048 / 0.049 | 0.383 / 0.407 |
| 50% | 1,000 | 1 | 2,304 / 2,389 | 2,303 / 2,388 | 1,535.9 / 1,592.2 | 0.270 / 0.249 | 0.052 / 0.051 | 0.381 / 0.379 |
| 50% | 1,000 | 2 | 2,369 / 2,408 | 2,368 / 2,407 | 1,579.2 / 1,605.1 | 0.259 / 0.247 | 0.052 / 0.051 | 0.375 / 0.376 |
| 50% | 1,000 | 3 | 2,405 / 2,383 | 2,404 / 2,382 | 1,602.7 / 1,588.3 | 0.253 / 0.252 | 0.051 / 0.051 | 0.371 / 0.378 |
| 50% | 2,500 | 1 | 1,552 / 1,569 | 1,551 / 1,568 | 1,034.4 / 1,045.9 | 0.574 / 0.563 | 0.073 / 0.071 | 0.392 / 0.393 |
| 50% | 2,500 | 2 | 1,525 / 1,592 | 1,524 / 1,591 | 1,016.1 / 1,060.9 | 0.568 / 0.543 | 0.095 / 0.078 | 0.416 / 0.400 |
| 50% | 2,500 | 3 | 1,562 / 1,581 | 1,561 / 1,580 | 1,041.2 / 1,053.8 | 0.566 / 0.556 | 0.074 / 0.072 | 0.394 / 0.393 |
| 50% | 5,000 | 1 | 983 / 1,001 | 982 / 1,000 | 655.2 / 667.2 | 1.084 / 1.059 | 0.121 / 0.119 | 0.442 / 0.440 |
| 50% | 5,000 | 2 | 886 / 896 | 885 / 895 | 590.6 / 597.3 | 1.088 / 1.059 | 0.205 / 0.218 | 0.605 / 0.615 |
| 50% | 5,000 | 3 | 969 / 975 | 968 / 974 | 645.9 / 649.9 | 1.072 / 1.072 | 0.153 / 0.143 | 0.476 / 0.467 |
| 50% | 10,000 | 1 | 572 / 559 | 571 / 558 | 380.8 / 372.2 | 2.100 / 2.064 | 0.939 / 0.937 | 0.526 / 0.623 |
| 50% | 10,000 | 2 | 585 / 611 | 584 / 610 | 389.8 / 407.1 | 2.170 / 2.053 | 0.923 / 0.885 | 0.395 / 0.403 |
| 50% | 10,000 | 3 | 571 / 578 | 570 / 577 | 380.1 / 385.1 | 2.103 / 2.070 | 0.937 / 0.927 | 0.528 / 0.527 |
| 100% | 200 | 1 | 2,840 / 3,014 | 2,839 / 3,013 | 1,892.8 / 2,008.8 | 0.102 / 0.088 | 0.047 / 0.046 | 0.426 / 0.410 |
| 100% | 200 | 2 | 3,027 / 2,912 | 3,026 / 2,911 | 2,017.7 / 1,941.2 | 0.096 / 0.092 | 0.046 / 0.047 | 0.399 / 0.423 |
| 100% | 200 | 3 | 2,923 / 2,830 | 2,922 / 2,829 | 1,948.2 / 1,886.2 | 0.089 / 0.092 | 0.048 / 0.048 | 0.424 / 0.438 |
| 100% | 500 | 1 | 2,761 / 2,820 | 2,760 / 2,819 | 1,840.1 / 1,879.4 | 0.160 / 0.152 | 0.048 / 0.048 | 0.384 / 0.380 |
| 100% | 500 | 2 | 2,643 / 2,873 | 2,642 / 2,872 | 1,761.9 / 1,915.1 | 0.160 / 0.149 | 0.048 / 0.047 | 0.408 / 0.373 |
| 100% | 500 | 3 | 2,784 / 2,762 | 2,783 / 2,761 | 1,855.4 / 1,841.2 | 0.151 / 0.159 | 0.048 / 0.048 | 0.388 / 0.384 |
| 100% | 1,000 | 1 | 2,319 / 2,366 | 2,318 / 2,365 | 1,545.7 / 1,577.2 | 0.264 / 0.258 | 0.051 / 0.051 | 0.383 / 0.376 |
| 100% | 1,000 | 2 | 2,384 / 2,365 | 2,383 / 2,364 | 1,589.3 / 1,576.6 | 0.255 / 0.259 | 0.051 / 0.051 | 0.374 / 0.376 |
| 100% | 1,000 | 3 | 2,401 / 2,405 | 2,400 / 2,404 | 1,600.1 / 1,602.8 | 0.257 / 0.252 | 0.051 / 0.051 | 0.368 / 0.372 |
| 100% | 2,500 | 1 | 1,556 / 1,550 | 1,555 / 1,549 | 1,036.9 / 1,033.3 | 0.570 / 0.576 | 0.075 / 0.073 | 0.394 / 0.392 |
| 100% | 2,500 | 2 | 1,542 / 1,578 | 1,541 / 1,577 | 1,027.7 / 1,051.9 | 0.563 / 0.554 | 0.090 / 0.077 | 0.410 / 0.397 |
| 100% | 2,500 | 3 | 1,572 / 1,553 | 1,571 / 1,552 | 1,047.4 / 1,035.2 | 0.565 / 0.572 | 0.072 / 0.072 | 0.389 / 0.393 |
| 100% | 5,000 | 1 | 971 / 958 | 970 / 957 | 646.8 / 638.0 | 1.073 / 1.095 | 0.152 / 0.149 | 0.473 / 0.472 |
| 100% | 5,000 | 2 | 886 / 883 | 885 / 882 | 590.3 / 588.2 | 1.080 / 1.089 | 0.215 / 0.211 | 0.614 / 0.611 |
| 100% | 5,000 | 3 | 945 / 913 | 944 / 912 | 629.4 / 608.6 | 1.074 / 1.126 | 0.190 / 0.180 | 0.515 / 0.517 |
| 100% | 10,000 | 1 | 575 / 572 | 574 / 571 | 383.3 / 381.3 | 2.083 / 2.098 | 0.934 / 0.939 | 0.526 / 0.525 |
| 100% | 10,000 | 2 | 599 / 602 | 598 / 601 | 398.8 / 401.1 | 2.101 / 2.091 | 0.904 / 0.901 | 0.406 / 0.402 |
| 100% | 10,000 | 3 | 557 / 549 | 556 / 548 | 370.8 / 365.7 | 2.077 / 2.114 | 0.933 / 0.948 | 0.619 / 0.621 |

</details>

## Instanced rendering

At **10,000 stationary cubes**, instancing reduced cube draws from 10,000 to one. Median CPU submission time fell from 2.022 to 0.163 ms (92.0% lower), and throughput rose from 412.3 to 1,362.2 FPS (3.30×). At 200 cubes, the CPU saving was smaller than the increase in swap time, and throughput fell 4.5%.

Both paths used the same executable, shader, cached transforms and shared material. Each pair below lists individual draws (I) and instanced draws (B, one batch). All times are milliseconds per frame. Changes compare the unrounded medians of three runs.

| Cubes | CPU I | CPU B | CPU change | FPS I | FPS B | FPS change | GPU I | GPU B | Swap I | Swap B |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 200 | 0.088 | 0.045 | -49.0% | 1,950.4 | 1,862.9 | -4.5% | 0.047 | 0.050 | 0.423 | 0.492 |
| 500 | 0.146 | 0.049 | -66.6% | 1,833.1 | 1,921.8 | +4.8% | 0.048 | 0.053 | 0.399 | 0.470 |
| 1,000 | 0.250 | 0.054 | -78.2% | 1,581.0 | 1,943.3 | +22.9% | 0.051 | 0.057 | 0.381 | 0.461 |
| 2,500 | 0.544 | 0.074 | -86.4% | 1,061.7 | 1,809.7 | +70.5% | 0.072 | 0.060 | 0.397 | 0.473 |
| 5,000 | 1.033 | 0.105 | -89.9% | 672.2 | 1,625.8 | +141.9% | 0.114 | 0.070 | 0.440 | 0.510 |
| 10,000 | 2.022 | 0.163 | -92.0% | 412.3 | 1,362.2 | +230.3% | 0.858 | 0.107 | 0.388 | 0.573 |

The benchmark used the same RTX 4060, Release flags, disabled VSync, fixed camera, grid sizes and three pass orders as the baseline. The two paths ran back to back at each size, alternating which ran first. Each run had 0.5 s of warm-up and at least 1.5 s of measurement. Timings include ImGui. The instanced path uploads every matrix each frame, including 625 KiB at 10,000 cubes. The camera sees only part of the larger grids. GPU elapsed time includes possible gaps between commands.

Separate framebuffer checks found identical RGBA output before the UI overlay for the tested scenes, including 10,000 rotated cubes, non-uniform scaling and two materials sharing a mesh. The latter used two instanced draws.

<details>
<summary>All 36 instancing comparison runs</summary>

| Cubes | Mode | Pass | Frames | GPU samples | FPS | CPU (ms) | GPU (ms) | Swap (ms) |
|---:|---|---:|---:|---:|---:|---:|---:|---:|
| 200 | Individual | 1 | 2,926 | 2,925 | 1,950.4 | 0.090 | 0.047 | 0.423 |
| 200 | Individual | 2 | 3,023 | 3,022 | 2,014.8 | 0.082 | 0.047 | 0.415 |
| 200 | Individual | 3 | 2,860 | 2,859 | 1,906.6 | 0.088 | 0.048 | 0.436 |
| 200 | Instanced | 1 | 2,670 | 2,669 | 1,779.9 | 0.054 | 0.051 | 0.508 |
| 200 | Instanced | 2 | 3,004 | 3,003 | 2,002.1 | 0.043 | 0.048 | 0.457 |
| 200 | Instanced | 3 | 2,795 | 2,794 | 1,862.9 | 0.045 | 0.050 | 0.492 |
| 500 | Individual | 1 | 2,750 | 2,749 | 1,833.1 | 0.146 | 0.048 | 0.399 |
| 500 | Individual | 2 | 2,865 | 2,864 | 1,909.4 | 0.143 | 0.048 | 0.381 |
| 500 | Individual | 3 | 2,692 | 2,691 | 1,794.1 | 0.149 | 0.049 | 0.408 |
| 500 | Instanced | 1 | 2,734 | 2,733 | 1,822.1 | 0.049 | 0.054 | 0.500 |
| 500 | Instanced | 2 | 3,071 | 3,070 | 2,046.7 | 0.048 | 0.052 | 0.441 |
| 500 | Instanced | 3 | 2,883 | 2,882 | 1,921.8 | 0.050 | 0.053 | 0.470 |
| 1,000 | Individual | 1 | 2,366 | 2,365 | 1,577.3 | 0.250 | 0.051 | 0.384 |
| 1,000 | Individual | 2 | 2,372 | 2,371 | 1,581.0 | 0.251 | 0.051 | 0.381 |
| 1,000 | Individual | 3 | 2,426 | 2,425 | 1,617.3 | 0.240 | 0.052 | 0.379 |
| 1,000 | Instanced | 1 | 2,728 | 2,727 | 1,818.4 | 0.057 | 0.059 | 0.493 |
| 1,000 | Instanced | 2 | 2,915 | 2,914 | 1,943.3 | 0.053 | 0.057 | 0.461 |
| 1,000 | Instanced | 3 | 2,992 | 2,991 | 1,994.1 | 0.054 | 0.057 | 0.447 |
| 2,500 | Individual | 1 | 1,593 | 1,592 | 1,061.7 | 0.544 | 0.072 | 0.398 |
| 2,500 | Individual | 2 | 1,635 | 1,634 | 1,089.7 | 0.522 | 0.072 | 0.396 |
| 2,500 | Individual | 3 | 1,580 | 1,579 | 1,053.1 | 0.552 | 0.072 | 0.397 |
| 2,500 | Instanced | 1 | 2,667 | 2,666 | 1,777.7 | 0.071 | 0.061 | 0.491 |
| 2,500 | Instanced | 2 | 2,715 | 2,714 | 1,809.7 | 0.079 | 0.060 | 0.473 |
| 2,500 | Instanced | 3 | 2,816 | 2,815 | 1,876.7 | 0.074 | 0.060 | 0.459 |
| 5,000 | Individual | 1 | 1,009 | 1,008 | 672.2 | 1.048 | 0.114 | 0.440 |
| 5,000 | Individual | 2 | 977 | 976 | 650.7 | 1.033 | 0.178 | 0.504 |
| 5,000 | Individual | 3 | 1,031 | 1,030 | 687.1 | 1.023 | 0.109 | 0.432 |
| 5,000 | Instanced | 1 | 2,300 | 2,299 | 1,533.0 | 0.108 | 0.071 | 0.544 |
| 5,000 | Instanced | 2 | 2,439 | 2,438 | 1,625.8 | 0.105 | 0.070 | 0.510 |
| 5,000 | Instanced | 3 | 2,504 | 2,503 | 1,668.8 | 0.103 | 0.070 | 0.496 |
| 10,000 | Individual | 1 | 616 | 615 | 410.1 | 2.050 | 0.858 | 0.388 |
| 10,000 | Individual | 2 | 626 | 625 | 417.3 | 2.011 | 0.842 | 0.385 |
| 10,000 | Individual | 3 | 619 | 618 | 412.3 | 2.022 | 0.864 | 0.403 |
| 10,000 | Instanced | 1 | 2,024 | 2,023 | 1,349.3 | 0.167 | 0.107 | 0.574 |
| 10,000 | Instanced | 2 | 2,064 | 2,063 | 1,375.6 | 0.163 | 0.107 | 0.564 |
| 10,000 | Instanced | 3 | 2,044 | 2,043 | 1,362.2 | 0.161 | 0.107 | 0.573 |

</details>
