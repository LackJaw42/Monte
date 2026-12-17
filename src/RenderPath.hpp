#pragma once

enum class RenderPath { Individual, Instanced, Packed, Indirect, MultiDraw };
inline constexpr const char* pathNames[] = {
    "Individual", "Instanced", "CPU SoA", "GPU indirect", "GPU multi-draw"
};

inline bool usesGPU(RenderPath path) {
    return path == RenderPath::Indirect || path == RenderPath::MultiDraw;
}
