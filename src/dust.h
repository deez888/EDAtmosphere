#pragma once
#include "planet_scan.h"

namespace edworld {
// Shao & Lu (2000), eq. 24, doi:10.1029/2000JD900304. SI units.
// Ideal loose bed, illustrative 100 um grains. Threshold for initiating
// saltation, not the size or mass concentration of the suspended aerosol.
inline double dust_threshold(double rho, double g) noexcept {
  if(!(rho > 0. && g > 0.) || !std::isfinite(rho) || !std::isfinite(g)) return 0.;
  constexpr double d=1.e-4, grain_density=2650., gamma=3.e-4;
  double const u=std::sqrt(.0123 * (grain_density*g*d + gamma/d) / rho);
  return std::isfinite(u) ? u : 0.;
}

// Fraction of imposed shear stress above the threshold. This visual
// transfer function does not reconstruct wind from the cloud speed.
inline float dust_activity(planet_scan_t const & scan, double radius, float friction_ms) noexcept {
  if(!scan.rocky_surface || !scan.profile.valid || scan.confirmed_airless ||
     !scan.matches(radius) || !std::isfinite(friction_ms) || friction_ms <= 0.f) return 0.f;
  double const threshold=dust_threshold(scan.profile.density,scan.gravity);
  double const imposed=std::min(friction_ms,5.f);
  if(!(threshold > 0. && imposed > threshold)) return 0.f;
  double const ratio=threshold/imposed;
  return static_cast<float>(1.-ratio*ratio);
}
}
