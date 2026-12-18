#pragma once

#include "planet_scan.h"
#include "snow.h"

namespace edworld {
inline constexpr float rain_particle_bit{8.f};

struct water_precipitation_t {
  float occupancy{};
  float fall_ms{};
  bool rain{};
};

// Murphy & Koop over ice and Wagner & Pruss (IAPWS) over liquid water.
// The rendering model stops at 373.15 K. Pressure in Pa, temperature in K.
inline double water_saturation_pa(double kelvin) noexcept {
  if(!(kelvin > 110. && kelvin <= 373.15)) return 0.;
  if(kelvin < 273.16) return saturation_pressure("Water", kelvin);
  constexpr double critical_k=647.096;
  double const t=1.-kelvin/critical_k;
  double const exponent=-7.85951783*t + 1.84408259*std::pow(t,1.5)
                       -11.7866497*std::pow(t,3.) + 22.6807411*std::pow(t,3.5)
                       -15.9618719*std::pow(t,4.) + 1.80122502*std::pow(t,7.5);
  return 22064000.*std::exp(critical_k/kelvin*exponent);
}

inline auto water_precipitation(planet_scan_t const & scan, double radius, float gain) noexcept -> water_precipitation_t {
  if(!(gain > 0.f) || !std::isfinite(gain) || !scan.profile.valid ||
     !scan.matches(radius) || !(scan.water_vapor_pa > 0.)) return {};

  bool const rain{scan.kelvin >= 273.16};
  double const saturation=water_saturation_pa(scan.kelvin);
  if(saturation<=0. || scan.pressure < saturation) return {};
  double const ratio{scan.water_vapor_pa / saturation};
  // The Scan is a bulk surface proxy. This ramp controls rendering, not precipitation rate.
  float const strength{static_cast<float>(std::clamp((ratio - .85) / .15, 0., 1.))};
  // Atlas et al. (1973), 1 mm drop in terrestrial reference air. Used as an animation reference.
  float const fall{rain ? static_cast<float>(9.65 - 10.3 * std::exp(-.6))
                        : snow_fall_speed(scan.gravity / 9.80665, scan.profile.density)};
  return {snow_most * std::clamp(gain, 0.f, 1.f) * strength, fall, rain};
}
}
