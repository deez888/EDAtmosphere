#pragma once
#include "atmosphere_kind.h"
#include "planet_scan.h"
#include <algorithm>
#include <cmath>

namespace edworld
  {
  // Isothermal ideal-gas scale height H = R T / (M g), SI units.
  inline auto gas_scale_height(double kelvin, double molar_kg, double gravity) noexcept -> double
    {
    if(not std::isfinite(kelvin) or not std::isfinite(molar_kg) or not std::isfinite(gravity)
       or kelvin <= 0 or molar_kg <= 0 or gravity <= 0)
      return 0;
    return 8.314462618 * kelvin / (molar_kg * gravity);
    }

  // NIST SRD 69, Giauque & Egan (1937), solid CO2. Result in Pa.
  inline auto co2_vapour_pressure(double t) noexcept -> double
    {
    if(!(t >= 154.26 && t <= 195.89)) return 0.;
    return 1e5 * std::pow(10., 6.81228 - 1301.679 / (t - 3.494));
    }

  // Gravity may be unavailable in orbit. Estimate it for a uniform rocky sphere
  // with an assumed bulk density of 3500 kg/m^3.
  inline auto atmospheric_height_ratio(atmosphere_kind_e kind, double radius, planet_scan_t const & scan = {}) noexcept -> float
    {
    if(kind == atmosphere_kind_e::unknown or not std::isfinite(radius) or radius <= 0)
      return 0.0025f;
    auto const & p{atmosphere_physics_table[static_cast<std::size_t>(kind) - 1u]};
    double constexpr gravity_constant{6.67430e-11}, bulk_density{3500.0};
    double const gravity{scan.matches(radius) ? scan.gravity : (4.0 / 3.0) * 3.141592653589793 * gravity_constant * bulk_density * radius};
    if(scan.matches(radius) && scan.profile.valid) return static_cast<float>(std::clamp(scan.profile.height / radius, 0.000006, 0.06));
    return static_cast<float>(std::clamp(gas_scale_height(scan.matches(radius) ? scan.kelvin : p.kelvin, p.molar / 1000.0, gravity) / radius, 0.000006, 0.06));
    }
  }
