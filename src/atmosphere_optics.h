#pragma once

#include <algorithm>
#include <array>
#include <string_view>

namespace edworld
  {
  struct gas_optics_t
    {
    std::string_view name;
    double molar;    // kg/mol
    double rayleigh; // 10^-31 m^2 per molecule at 550 nm
    std::array<double, 3> absorption{}; // effective red, green, blue, same units
    double haze{};   // condensate prior
    double dust{};   // mineral aerosol prior
    double violet{}; // narrow SO2 window, 10^-31 m^2
    };

  // Rounded visible Rayleigh values from refractivity-based curves in He et al.
  // (2021) and Sneep & Ubachs (2005). Where not tabulated here, use the N2
  // scattering magnitude as a proxy while retaining the gas's own molar mass.
  inline constexpr double proxy_rayleigh{4.6};
  inline constexpr std::array gas_optics{
    gas_optics_t{"Argon", .039948, 4.25}, gas_optics_t{"Nitrogen", .0280134, proxy_rayleigh},
    gas_optics_t{"Oxygen", .0319988, 3.8}, gas_optics_t{"CarbonDioxide", .0440095, 11.55, {}, 0., 0.008},
    gas_optics_t{"Methane", .0160425, 10.9, {33.67, 6.63, 0.825}, 0.008}, gas_optics_t{"Helium", .0040026, .064},
    gas_optics_t{"Ammonia", .0170305, proxy_rayleigh, {80., 0., 0.}, 0.020}, gas_optics_t{"Neon", .0201797, 0.18},
    gas_optics_t{"SulphurDioxide", .064066, proxy_rayleigh, {}, 0.050, 0., 544.}, gas_optics_t{"Water", .0180153, proxy_rayleigh, {}, 0.024},
    gas_optics_t{"Hydrogen", .00201588, proxy_rayleigh}, gas_optics_t{"CarbonMonoxide", .0280101, proxy_rayleigh},
    gas_optics_t{"SilicateVapour", .060084, proxy_rayleigh, {}, 0., 0.18}
  };

  struct atmosphere_optics_t
    {
    double molar{};
    double rayleigh_550{};
    double methane{};
    double oxygen{};
    std::array<double, 3> absorption{};
    double haze{};
    double dust{};
    double violet{};

    bool operator==(atmosphere_optics_t const &) const = default;

    constexpr void add(gas_optics_t const & gas, double x) noexcept
      {
      molar += x * gas.molar;
      rayleigh_550 += x * gas.rayleigh;
      for(std::size_t channel = 0; channel < absorption.size(); ++channel)
        absorption[channel] += x * gas.absorption[channel];
      haze += x * gas.haze;
      dust += x * gas.dust;
      violet += x * gas.violet;
      if(gas.name == "Methane") methane += x;
      if(gas.name == "Oxygen") oxygen += x;
      }

    constexpr void normalize(double sum) noexcept
      {
      molar /= sum;
      rayleigh_550 /= sum;
      methane /= sum;
      oxygen /= sum;
      for(double & sigma : absorption) sigma /= sum;
      haze /= sum;
      dust /= sum;
      violet /= sum;
      }
    };

  inline constexpr double optical_column(double pressure, double gravity, double molar) noexcept
    {
    // Surface to space, P/g in kg/m^2. The factor includes Avogadro
    // and the conversion from the table's cross-section units to m^2.
    return (pressure / gravity) * (6.02214076e-8 / molar);
    }
  }
