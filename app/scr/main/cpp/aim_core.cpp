// cpp | aim_core.cpp | C++17 | target: aim math
#include "aim_core.h"
#include <limits>

AimCore::AimCore(int screen_w, int screen_h)
    : screen_w_(screen_w), screen_h_(screen_h) {}

int AimCore::pick_target(const std::vector<Target>& targets,
                         float fov, float cx, float cy) const {
    int best = -1;
    float best_dist = fov;

    for (int i = 0; i < static_cast<int>(targets.size()); ++i) {
        const auto& t = targets[i];
        if (t.confidence < 0.45f) continue;
        float dx = t.cx - cx;
        float dy = t.cy - cy;
        float d = std::sqrt(dx * dx + dy * dy);
        if (d < best_dist) {
            best_dist = d;
            best = i;
        }
    }
    return best;
}

Delta AimCore::compute_drag(const Target& target,
                            float smoothing, float cx, float cy) const {
    return {
        (target.cx - cx) * smoothing,
        (target.cy - cy) * smoothing
    };
}

float AimCore::angle_to(const Target& target, float cx, float cy) const {
    float dx = target.cx - cx;
    float dy = target.cy - cy;
    return std::atan2(dy, dx) * 180.0f / 3.14159265f;
}
