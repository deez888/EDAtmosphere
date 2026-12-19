#pragma once
#include "journal_json.h"
#include "cloud_phase.h"
#include <cstdint>

namespace edworld {
struct planet_scan_t {
  double radius{}, kelvin{}, gravity{}, pressure{};
  bool pure_co2{};
  atmosphere_profile_t profile{};
  bool confirmed_airless{};
  bool rocky_surface{};
  double water_vapor_pa{};
  std::array<cloud_phase_t,atmosphere_clouds_table.size()> decks{};
  bool matches(double r) const noexcept {
    return radius > 0 && std::abs(radius-r) < 4. && kelvin > 0 && gravity > 0 && pressure > 0;
  }
};
// Called only by the journal polling thread. Match exact body and radius.
inline auto parse_planet_scan(std::string_view line, std::string_view body, double radius) -> planet_scan_t {
  if(body.empty() || line.size() > 1024*1024) return {};
  journal_json::value_t root;
  if(!journal_json::parse(line,root) || root.str("event") != "Scan" || root.str("BodyName") != body) return {};
  using kind = journal_json::value_t::kind_e;
  planet_scan_t s{root.num("Radius"),root.num("SurfaceTemperature"),root.num("SurfaceGravity"),root.num("SurfacePressure")};
  if(!(s.radius > 0 && std::abs(s.radius-radius) < 4.)) return {};
  if(root.str("AtmosphereType") == "None" && s.pressure == 0.) {
    s.confirmed_airless=true; return s;
  }
  if(!s.matches(radius) || s.kelvin >= 10000 || s.gravity >= 1000 || s.pressure >= 1e9) return {};
  auto const terrain=root.str("PlanetClass");
  s.rocky_surface=root.str("AtmosphereType")!="None" &&
                  (terrain=="Rocky body" || terrain=="High metal content body");
  auto const * components=root.get("AtmosphereComposition");
  if(!components || components->kind != kind::array || components->items.empty()) return s;
  std::array<double,species.size()> x{};
  double total=0.;
  for(auto const & c: components->items) {
    auto const * percent=c.get("Percent");
    if(c.kind != kind::object || !percent || percent->kind != kind::number ||
       !std::isfinite(percent->number) || percent->number < 0 || percent->number > 100) return s;
    double const fraction=percent->number/100.;
    if(fraction == 0.) continue;
    auto const name=c.str("Name");
    std::size_t i=0;
    for(;i<species.size();++i) if(species[i].name == name) break;
    if(i==species.size() || x[i] != 0.) return s; // unknown or duplicate, use kind fallback
    x[i]=fraction; total+=fraction;
  }
  if(total < .99 || total > 1.01) return s;
  for(double & v:x) v/=total;
  s.pure_co2=x[2] > .99999;
  s.profile=make_profile(s.kelvin,s.pressure,s.gravity,x);
  if(s.profile.valid && root.str("AtmosphereType") != "None")
    {
    for(std::size_t k=0;k<s.decks.size();++k)
      s.decks[k]=cloud_phase(atmosphere_clouds_table[k],s.radius,s.kelvin,s.pressure,s.gravity,s.profile.molar,x);
    for(std::size_t i{}; i < species.size(); ++i)
      if(species[i].name == "Water")
        s.water_vapor_pa = s.pressure * x[i];
    }
  return s;
}
}
