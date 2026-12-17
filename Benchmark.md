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
