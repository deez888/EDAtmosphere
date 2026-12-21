#pragma once
#include "atmosphere_kind.h"
#include "atmosphere_optics.h"
#include "journal_json.h"
#include <cmath>
#include <algorithm>
#include <string_view>

namespace edworld
  {
  struct planet_scan_t
    {
    double radius{}, kelvin{}, gravity{}, pressure{};
    bool pure_co2{};
    atmosphere_kind_e journal_kind{atmosphere_kind_e::unknown};
    double rotation_s{};
    atmosphere_optics_t optics{};
    bool clear_cloud_decks{};
    double cloud_base_m{}, cloud_top_m{}, cirrus_base_m{};
    bool vacuum{};
    bool operator==(planet_scan_t const &) const = default;
    bool matches(double r) const noexcept
      {
      return radius > 0 && std::abs(radius - r) < 4. && kelvin > 0 && gravity > 0 && pressure > 0;
      }
    };

  // Equilibrium screening only. Rounded triple points (K, Pa), latent heats/R
  // (K, sublimation then vaporisation), and critical temperatures (K).
  // NIST Chemistry WebBook SRD 69; Fray & Schmitt 2009, doi:10.1016/j.pss.2009.09.011.
  inline bool cloud_candidate(std::string_view gas, double fraction, double surface_k, double pressure_pa, double * first_level = nullptr)
    {
    struct phase_t { std::string_view gas; double t0, p0, solid, liquid, critical; };
    static constexpr phase_t phases[]{
      {"Argon",83.81,68890,930,775,150.69}, {"Nitrogen",63.15,12520,850,670,126.19},
      {"Oxygen",54.36,146,910,820,154.58}, {"CarbonDioxide",216.59,517950,3100,1950,304.13},
      {"Methane",90.69,11696,1170,990,190.56}, {"Ammonia",195.4,6060,3750,2800,405.4},
      {"Neon",24.56,43370,255,210,44.49}, {"SulphurDioxide",197.7,1670,4000,3000,430.6},
      {"Water",273.16,611.657,6130,5300,647.1}, {"Hydrogen",13.80,7040,124,108,33.15},
      {"CarbonMonoxide",68.16,15370,920,730,132.86}};
    // Helium lacks a conventional triple point. Below its critical T, leave
    // condensation unresolved. No equilibrium model for aggregate silicate vapour.
    if(gas == "Helium") return surface_k * std::exp(-0.5) < 5.20;
    for(auto const & phase : phases)
      if(gas == phase.gas)
        {
        // Approximate a cooling troposphere across two log-pressure intervals.
        // T/Ts=(P/Ps)^0.25 is an assumed profile, not journal telemetry.
        auto saturated = [&](double level) {
          double t = surface_k * std::exp(-0.25 * level);
          if(t >= phase.critical) return false;
          double latent = t < phase.t0 ? phase.solid : phase.liquid;
          double log_sat = std::log(phase.p0) + latent * (1./phase.t0 - 1./t);
          return std::log(fraction * pressure_pa) - level >= log_sat;
          };
        for(int level = 0; level <= 32; ++level)
          {
          double upper = level / 16.;
          if(!saturated(upper)) continue;
          double lower = std::max(0., upper - 1./16.);
          for(int i = 0; i < 16; ++i)
            {
            double mid = (lower + upper) * 0.5;
            if(saturated(mid)) upper = mid;
            else lower = mid;
            }
          if(first_level) *first_level = std::min(*first_level, upper);
          return true;
          }
        return false;
        }
    return true; // unresolved species
    }

  // Only actual arrivals establish the system. Navigation targets can be elsewhere.
  inline auto arrival_system(std::string_view line) -> std::string
    {
    if(line.find("Location") == line.npos && line.find("FSDJump") == line.npos &&
       line.find("CarrierJump") == line.npos) return {};
    journal_json::value_t root;
    if(!journal_json::parse(line, root)) return {};
    auto const event = root.str("event");
    if(event != "Location" && event != "FSDJump" && event != "CarrierJump") return {};
    return std::string(root.str("StarSystem"));
    }

  // Read the journal on the polling thread, pairing the scan with the
  // correct body and rejecting incomplete mixtures before normalizing them.
  inline auto parse_planet_scan(std::string_view line, std::string_view body, double radius,
                                 std::string_view system = {}) -> planet_scan_t
    {
    if(line.size() > 1024u * 1024u || (body.empty() && system.empty()) ||
       line.find(body.empty() ? system : body) == line.npos || line.find("\"Radius\"") == line.npos)
      return {};
    journal_json::value_t root;
    if(!journal_json::parse(line, root) || root.str("event") != "Scan" || root.str("BodyName").empty() ||
       (!body.empty() && root.str("BodyName") != body) ||
       (!system.empty() && root.str("StarSystem") != system))
      return {};
    planet_scan_t data{root.num("Radius"), root.num("SurfaceTemperature"), root.num("SurfaceGravity"), root.num("SurfacePressure")};
    auto const * pressure = root.get("SurfacePressure");
    if(data.radius > 0. && std::abs(data.radius - radius) < 4. && pressure &&
       pressure->kind == journal_json::value_t::kind_e::number && pressure->number == 0.)
      {
      data.vacuum = true;
      data.clear_cloud_decks = true;
      return data;
      }
    if(!data.matches(radius) || !(data.kelvin < 10000. && data.gravity < 1000. && data.pressure < 1e9))
      return {};
    auto const atmosphere = root.str("AtmosphereType");
    if(atmosphere == "WaterRich")
      data.journal_kind = atmosphere_kind_e::water;
    else
      for(auto const & print : atmosphere_prints)
        if(print.name == atmosphere)
          {
          data.journal_kind = print.kind;
          break;
          }
    data.rotation_s = root.num("RotationPeriod");

    using kind = journal_json::value_t::kind_e;
    auto const * composition = root.get("AtmosphereComposition");
    if(!composition || composition->kind != kind::array)
      return data;

    atmosphere_optics_t mixture{};
    std::array<bool, gas_optics.size()> seen{};
    std::array<double, gas_optics.size()> fractions{};
    double sum = 0.;
    double carbon_dioxide = 0.;
    for(auto const & component : composition->items)
      {
      auto name = component.str("Name");
      auto const * fraction = component.get("Percent");
      if(component.kind != kind::object || !fraction || fraction->kind != kind::number ||
         !(fraction->number >= 0. && fraction->number <= 100.))
        return data;
      if(fraction->number == 0.)
        continue;
      if(name == "SulfurDioxide")
        name = "SulphurDioxide";
      std::size_t i = 0;
      while(i < gas_optics.size() && gas_optics[i].name != name)
        ++i;
      if(i == gas_optics.size() || seen[i])
        return data;
      seen[i] = true;
      double const x = fraction->number / 100.;
      fractions[i] = x;
      sum += x;
      mixture.add(gas_optics[i], x);
      if(name == "CarbonDioxide") carbon_dioxide = x;
      }
    if(sum >= 0.99 && sum <= 1.01)
      {
      mixture.normalize(sum);
      data.optics = mixture;
      double first = 3.; // -ln(P/Ps), outside the search range
      bool possible = false;
      for(std::size_t i = 0; i < fractions.size(); ++i)
        if(fractions[i] > 0.)
          possible |= cloud_candidate(gas_optics[i].name, fractions[i] / sum, data.kelvin, data.pressure, &first);
      data.clear_cloud_decks = !possible;
      if(first <= 2.)
        {
        // Stull, Practical Meteorology ch.1: integrate dz = -RT dlnP/(Mg)
        // for the same power-law temperature profile, constant g and molar mass.
        double const H = 8.314462618 * data.kelvin / (mixture.molar * data.gravity);
        auto altitude = [H](double level) { return -4. * H * std::expm1(-0.25 * level); };
        data.cloud_base_m = altitude(first);
        // Visual pressure intervals above condensation, not measured cloud tops.
        data.cloud_top_m = altitude(first + 0.32);
        data.cirrus_base_m = altitude(first + 0.95);
        }

      data.pure_co2 = atmosphere == "CarbonDioxide" && carbon_dioxide / sum >= 0.99999;
      }
    return data;
    }
  }
