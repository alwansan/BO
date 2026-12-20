// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "room_mod_human_presentation.hpp"
#include <cmath>

namespace blackcoop {
// Synthetic guest diagnostic only. Reproject the old body under the new
// camera to isolate apparent motion. This does not establish visible pixels.
enum class PreviewMotion { Invalid, CameraDrift, NoShift, Left, Right };

inline PreviewMotion ComparePreviewMotion(const OriginalWorldCameraFrame& a,
                                         const ModHumanPresentation::Body& old,
                                         const OriginalWorldCameraFrame& b,
                                         const ModHumanPresentation::Body& now) {
  if (!a.serial || b.serial <= a.serial || !a.source.world ||
      a.source.world != b.source.world || !a.source.renderer || !a.source.rwCamera ||
      a.source.renderer != b.source.renderer || a.source.rwCamera != b.source.rwCamera ||
      a.viewport.x != b.viewport.x || a.viewport.y != b.viewport.y ||
      a.viewport.w != b.viewport.w || a.viewport.h != b.viewport.h ||
      !a.viewport.w || !a.viewport.h || old.peer != 2 || now.peer != 2 ||
      old.flags != kModHumanRecentOriginalPose || now.flags != old.flags ||
      old.y != now.y || old.yaw != now.yaw)
    return PreviewMotion::Invalid;
  using Point = std::array<double,4>;
  const auto transform = [](const Point& p, const std::array<float,16>& matrix) {
    Point out{};
    for (unsigned i=0;i<4;++i)
      for (unsigned j=0;j<4;++j) out[j] += p[i]*matrix[4*i+j];
    return out;
  };
  const auto project = [&](const auto& camera, const auto& body, double height, Point& out) {
    const Point world{body.x*.01,body.y*.01+height,body.z*.01,1};
    out = transform(transform(world,camera.view),camera.projection);
    for (double v : out) if (!std::isfinite(v)) return false;
    if (out[3] <= 0 || out[2] < 0 || out[2] > out[3] ||
        std::abs(out[0]) >= out[3] || std::abs(out[1]) >= out[3]) return false;
    out[0] /= out[3];
    out[1] /= out[3];
    return true;
  };
  bool left=true, right=true;
  for (double height : {0.0, .85, 1.70}) {
    Point before, fixed, after, reverse;
    if (!project(a,old,height,before) || !project(b,old,height,fixed) ||
        !project(b,now,height,after) || !project(a,now,height,reverse))
      return PreviewMotion::Invalid;
    // NDC spans two units: tolerate 0.2% camera drift, require 1% body shift.
    for (unsigned axis : {0u,1u})
      if (std::abs(fixed[axis]-before[axis]) > .004 ||
          std::abs(after[axis]-reverse[axis]) > .004)
        return PreviewMotion::CameraDrift;
    left &= after[0]-fixed[0] <= -.02 && reverse[0]-before[0] <= -.02;
    right &= after[0]-fixed[0] >= .02 && reverse[0]-before[0] >= .02;
  }
  return left ? PreviewMotion::Left : right ? PreviewMotion::Right : PreviewMotion::NoShift;
}
} // namespace blackcoop
