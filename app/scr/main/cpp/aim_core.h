// cpp | aim_core.h | C++17 | target: aim math
#pragma once
#include <vector>
#include <cmath>

struct Target {
    float cx;
    float cy;
    float confidence;
};

struct Delta {
    float dx;
    float dy;
};

class AimCore {
public:
    AimCore(int screen_w, int screen_h);

    // pilih target terdekat di dalam FOV
    int pick_target(const std::vector<Target>& targets,
                    float fov, float cx, float cy) const;

    // hitung delta drag dengan smoothing
    Delta compute_drag(const Target& target,
                       float smoothing, float cx, float cy) const;

    // sudut dari crosshair ke target (derajat)
    float angle_to(const Target& target, float cx, float cy) const;

private:
    int screen_w_;
    int screen_h_;
};
