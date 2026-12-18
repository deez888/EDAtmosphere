#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace edworld {
inline constexpr double gas_R = 8.31446261815324;
struct species_t { std::string_view name; double kg_mol; };
// Molar masses in kg/mol, rounded from NIST Chemistry WebBook.
inline constexpr std::array<species_t, 13> species{{
  {"Ammonia", .0170305}, {"Argon", .039948}, {"CarbonDioxide", .0440095},
  {"Helium", .004002602}, {"Methane", .0160425}, {"Neon", .0201797},
  {"Nitrogen", .0280134}, {"Oxygen", .0319988}, {"SulphurDioxide", .064066},
  {"Water", .0180153}, {"Hydrogen", .00201588}, {"CarbonMonoxide", .0280101},
  {"SulfurDioxide", .064066}
}};
// Rayleigh cross sections at 532 nm in units of 1e-27 cm^2 per molecule.
// He et al. (2021), ACP 21, 14927: scattering measurements; coefficients need independent verification.
// Other species use the O2 value as an explicitly approximate proxy.
inline auto rayleigh_532(std::string_view name) -> double {
  if(name == "CarbonDioxide") return 13.32;
  if(name == "Methane") return 11.34;
  if(name == "Oxygen") return 4.642;
  if(name == "Helium") {
    double const nu=1e7/532., n=1.+1e-8*(2283.+1.8102e13/(1.5342e10-nu*nu));
    double const l=(n*n-1.)/(n*n+2.);
    double const sigma=24.*std::pow(3.141592653589793,3)*std::pow(nu,4)*l*l/(2.546899e19*2.546899e19);
    return sigma/1e-27;
  }
  return 4.642;
}
struct atmosphere_profile_t {
  double molar{}, height{}, density{}, column{}, lower_cond{}, upper_cond{}, number_factor{1.};
  bool valid{};
};
struct level_t { double temperature{}, pressure{}, density{}; };
// Hydrostatic ideal gas, constant gravity. A prescribed fraction of a dry
// diatomic lapse rate is a visualization assumption, not a measured climate.
inline auto atmosphere_level(double z, double t, double p, double g, double m) -> level_t {
  if(!(t > 0 && p > 0 && g > 0 && m > 0) || !std::isfinite(z)) return {};
  z = std::max(0., z);
  double const lapse = .6 * g * m / (3.5 * gas_R);
  double const zc = std::min(z, .35 * t / lapse);
  double const temp = t - lapse * zc;
  double const pressure = p * std::pow(temp / t, g * m / (gas_R * lapse))
                        * std::exp(-(z-zc) * g * m / (gas_R * temp));
  return {temp, pressure, pressure * m / (gas_R * temp)};
}
// Return -1 outside the supported phase/temperature range.
inline auto saturation_pressure(std::string_view name, double t) -> double {
  if(name == "CarbonDioxide" && t >= 154.26 && t <= 195.89)
    return 1e5 * std::pow(10., 6.81228 - 1301.679 / (t - 3.494)); // NIST, solid
  if(name == "Methane" && t >= 90.99 && t <= 189.99)
    return 1e5 * std::pow(10., 3.9895 - 443.028 / (t - .49)); // NIST, liquid
  if(name == "Ammonia" && t >= 195.0 && t < 239.6)
    return 1e5 * std::pow(10., 3.18757 - 506.713 / (t - 80.78)); // NIST, liquid
  if(name == "Ammonia" && t >= 239.6 && t <= 371.5)
    return 1e5 * std::pow(10., 4.86886 - 1113.928 / (t - 10.409));
  if(name == "Water" && t > 110 && t <= 273.16)
    return std::exp(9.550426 - 5723.265 / t + 3.53068 * std::log(t) - .00728332 * t);
  return -1.;
}
inline auto condensation_prior(std::array<double, species.size()> const & x, level_t l) -> double {
  double prior = 0.;
  for(std::size_t i=0; i<species.size(); ++i) {
    if(x[i] <= 0.) continue;
    double const sat = saturation_pressure(species[i].name, l.temperature);
    // Unknown phase data does not imply absence of clouds.
    if(sat > 0.) prior = std::max(prior, std::clamp(x[i]*l.pressure / sat - .5, 0., 1.));
  }
  return prior;
}
inline auto make_profile(double t, double p, double g, std::array<double, species.size()> const & x) -> atmosphere_profile_t {
  atmosphere_profile_t a{};
  double sum=0.;
  for(std::size_t i=0;i<species.size();++i) { sum+=x[i]; a.molar+=x[i]*species[i].kg_mol; }
  if(!(sum > .99 && sum < 1.01 && t > 0 && p > 0 && g > 0) ||
     !std::isfinite(t+p+g+a.molar)) return {};
  a.molar /= sum;
  a.height=gas_R*t/(a.molar*g);
  a.density=p*a.molar/(gas_R*t);
  a.column=p/g;
  // Equal molecular cross-section reference approximation, number per mass.
  double sigma=0.;
  for(std::size_t i=0;i<species.size();++i) sigma+=x[i]*rayleigh_532(species[i].name);
  a.number_factor=(.02897/a.molar)*(sigma/sum/4.642);
  a.lower_cond=condensation_prior(x, atmosphere_level(a.height, t,p,g,a.molar));
  a.upper_cond=condensation_prior(x, atmosphere_level(3.*a.height,t,p,g,a.molar));
  a.valid=true;
  return a;
}
}
