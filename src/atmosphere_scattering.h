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
    if(!std::isfinite(radius) || radius <= 0.)
      return 0.0025f;
    if(scan.matches(radius) && scan.optics.molar > 0.)
      return static_cast<float>(std::clamp(gas_scale_height(scan.kelvin, scan.optics.molar, scan.gravity) / radius, 0.000006, 0.06));
    if(kind == atmosphere_kind_e::unknown)
      return 0.0025f;
    auto const & p{atmosphere_physics_table[static_cast<std::size_t>(kind) - 1u]};
    double constexpr gravity_constant{6.67430e-11}, bulk_density{3500.0};
    double const gravity{scan.matches(radius) ? scan.gravity : (4.0 / 3.0) * 3.141592653589793 * gravity_constant * bulk_density * radius};
    return static_cast<float>(std::clamp(gas_scale_height(scan.matches(radius) ? scan.kelvin : p.kelvin, p.molar / 1000.0, gravity) / radius, 0.000006, 0.06));
    }
  inline auto fallback_optics(atmosphere_kind_e kind) noexcept -> atmosphere_optics_t
    {
    std::string_view primary = "Nitrogen";
    for(auto const & print : atmosphere_prints)
      if(print.kind == kind)
        {
        primary = print.name;
        break;
        }
    bool const rich = primary.ends_with("Rich");
    if(rich) primary.remove_suffix(4);
    atmosphere_optics_t mixture{};
    for(auto const & gas : gas_optics)
      {
      if(gas.name == primary) mixture.add(gas, rich ? 0.65 : 1.);
      if(rich && gas.name == "Nitrogen") mixture.add(gas, 0.35);
      }
    return mixture;
    }

  struct scattering_profile_t
    {
    float height_ratio{};
    std::array<float, 3> rayleigh{}, absorption{}, aerosol{};
    float dust_fraction{}, oxygen{}, violet{};
    };

  inline auto scattering_profile(atmosphere_kind_e kind, double radius, planet_scan_t const & scan) noexcept
    -> scattering_profile_t
    {
    scattering_profile_t profile{};
    if(!(std::isfinite(radius) && radius > 0.) || (scan.vacuum && std::abs(scan.radius - radius) < 4.))
      return profile;
    bool const measured = scan.matches(radius);
    auto const mixture = measured && scan.optics.molar > 0. ? scan.optics : fallback_optics(kind);
    // Unmeasured local bodies use a low-pressure column prior (kg/m²).
    double const gravity = measured ? scan.gravity : 9.785e-7 * radius;
    double const temperature = measured ? scan.kelvin : kind == atmosphere_kind_e::unknown ?
      230. : atmosphere_physics_table[static_cast<std::size_t>(kind) - 1u].kelvin;
    double const mass = measured ? scan.pressure / gravity : 420.;
    double const column = optical_column(mass * gravity, gravity, mixture.molar);
    profile.height_ratio = static_cast<float>(std::clamp(gas_scale_height(temperature, mixture.molar, gravity) / radius, 0.000006, 0.06));

    if(!measured && kind == atmosphere_kind_e::unknown) profile.height_ratio = 0.0025f;
    profile.violet = static_cast<float>(std::min(16., column * mixture.violet));
    double const haze = 0.004 + mixture.haze;
    double const dust = mixture.dust;
    profile.dust_fraction = static_cast<float>(dust / (dust + haze));
    double const loading = std::min(mass / 1500., 4.);
    // CPU spectral weights at 640, 550 and 460 nm. Aerosol Ångström
    // exponents are 1 for the neutral haze and 0.25 for coarse dust.
    constexpr std::array ratios{550. / 640., 1., 550. / 460.};
    constexpr std::array coarse{0.963f, 1.f, 1.046f};
    for(std::size_t c = 0; c < ratios.size(); ++c)
      {
      double const q = ratios[c] * ratios[c];
      profile.rayleigh[c] = static_cast<float>(std::min(4., column * mixture.rayleigh_550 * q * q));
      profile.absorption[c] = static_cast<float>(std::min(8., column * mixture.absorption[c]));
      profile.aerosol[c] = static_cast<float>(loading * (haze * ratios[c] + dust * coarse[c]));
      }
    if(measured && scan.optics.molar > 0.)
      profile.oxygen = static_cast<float>(std::min(1., mixture.oxygen / 0.21) * std::min(1., scan.pressure / 3000.));
    return profile;
    }
  }
