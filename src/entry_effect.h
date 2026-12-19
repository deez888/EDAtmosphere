#pragma once
#include "game_state.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace edworld
  {
  // Status.json exposes glide mode and sampled altitude. It does not expose
  // airspeed or hull temperature, so this is a visual approximation.
  inline auto entry_target(flight_t const & f, std::uint64_t now) noexcept -> float
    {
    constexpr std::uint64_t main_ship{1ull << 24}, docked{1ull}, glide{1ull << 12};
    if(not f.has_position or f.has_ground or (f.flags & main_ship) == 0 or (f.flags & docked) != 0
       or (f.flags2 & glide) == 0 or f.fix_tick_ms == 0 or now < f.fix_tick_ms
       or now - f.fix_tick_ms + f.fix_age_ms > 12000 or not std::isfinite(f.altitude)
       or not std::isfinite(f.planet_radius) or f.planet_radius <= 0 or f.altitude < 0)
      return 0.f;
    float speed{0.f};
    if(std::isfinite(f.vertical_speed))
      {
      if(f.vertical_speed >= 0.0) return 0.f;
      // Estimate ground-relative speed from the descent angle between fixes.
      // Near-horizontal fixes make that estimate ill-conditioned.
      double const slope{std::sin(-f.path_angle * 0.017453292519943295)};
      double const relative{slope > 0.08 ? -f.vertical_speed / (2500. * slope) : -f.vertical_speed / 1500.};
      float const v{static_cast<float>(std::clamp(relative, 0., 1.))};
      speed = v * v * v;
      }
    return speed * std::clamp(static_cast<float>(f.altitude / 2500.0), 0.f, 1.f);
    }

  struct entry_filter_t
    {
    float strength{};
    std::uint64_t last{};
    auto update(flight_t const & f, std::uint64_t now) noexcept -> float
      {
      float const target{entry_target(f, now)};
      float const dt{last != 0 and now >= last ? std::min(static_cast<float>(now - last) * 0.001f, 0.1f) : 0.f};
      last = now;
      strength += (target - strength) * (1.f - std::exp(-dt * (target > strength ? 2.f : 3.f)));
      if(strength < 0.001f)
        strength = 0.f;
      return strength;
      }
    };
  }
