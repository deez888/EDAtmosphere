#pragma once
#include "atmosphere_kind.h"
#include "physics_profile.h"

namespace edworld {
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

// Murphy & Koop (2005), eq. 10. Only used in the mixed-phase window.
inline double supercooled_pa(double t) noexcept {
  if(!(t > 243.15 && t < 273.15)) return 0.;
  double const log_t=std::log(t);
  return std::exp(54.842763 - 6763.22/t - 4.210*log_t + .000367*t
    + std::tanh(.0415*(t-218.8))*(53.878 - 1331.22/t - 9.44523*log_t + .014025*t));
}

struct cloud_phase_t {
  float lower{}, upper{}, mixed{};
  bool lower_known{}, upper_known{};
};

// Run once on the journal thread. The renderer identifies the kind later from
// the game's scattering table. Store results at the heights of each possible deck.
inline cloud_phase_t cloud_phase(atmosphere_clouds_t const & deck, double radius,
    double t, double p, double g, double molar, std::array<double,species.size()> const & x) noexcept {
  cloud_phase_t out{};
  double const span=deck.top-deck.bottom;
  for(double h : {.1, .3, .5, .7, .9, 1.4, 1.6, 1.8}) {
    auto const l=atmosphere_level(radius*(deck.bottom+span*h), t,p,g,molar);
    double best=0.;
    for(std::size_t i=0;i<x.size();++i) {
      if(x[i]<=0.) continue;
      auto const gas=species[i].name;
      double const sat=gas=="Water" ? water_saturation_pa(l.temperature) : saturation_pressure(gas,l.temperature);
      if(!(sat>0.)) continue;
      if(h<1.) out.lower_known=true;
      else out.upper_known=true;
      double const partial=x[i]*l.pressure;
      best=std::max(best,std::clamp(partial/sat-.5,0.,1.));
      if(gas!="Water" || h>=1.) continue;
      double const liquid=supercooled_pa(l.temperature);
      if(liquid<=0. || partial<std::max(liquid,sat)) continue;
      double const window=std::clamp(std::min(l.temperature-243.15,273.15-l.temperature)/8.,0.,1.);
      out.mixed=std::max(out.mixed,static_cast<float>(window));
    }
    if(h<1.) out.lower+=static_cast<float>(best/5.);
    else out.upper+=static_cast<float>(best/3.);
  }
  return out;
}

// Event timing and envelope are visual choices. Vary location once per
// 12-second interval, keeping both ends dark across the interval boundary.
inline double flash_peak(double slot, double radius) noexcept {
  double const phase=std::fmod(std::floor(radius)*.001 + slot*.61803398875,1.);
  return 2.+8.*phase;
}
inline float flash_envelope(double seconds, double radius) noexcept {
  if(!(seconds>=0.) || !std::isfinite(seconds) || !std::isfinite(radius)) return 0.f;
  double const dt=std::fmod(seconds,12.)-flash_peak(std::floor(seconds/12.),radius);
  double const u=std::clamp(1.-std::abs(dt)/(dt<0. ? .09 : .45),0.,1.);
  return static_cast<float>(u*u*(3.-2.*u));
}
}
