#pragma once
#include <charconv>
#include <cmath>
#include <string_view>

namespace edworld
  {
  struct planet_scan_t
    {
    double radius{}, kelvin{}, gravity{}, pressure{};
    bool pure_co2{};
    bool matches(double r) const noexcept
      {
      return radius > 0 && std::abs(radius - r) < 4. && kelvin > 0 && gravity > 0 && pressure > 0;
      }
    };

  // Read only the scalar fields of a complete Journal Scan event. Unusual JSON
  // (escaped body names, partial records, invalid numbers) uses the fallback.
  inline auto parse_planet_scan(std::string_view line, std::string_view body, double radius) -> planet_scan_t
    {
    using sv = std::string_view;
    if(body.empty() || line.find(body) == sv::npos || line.find_last_not_of(" \t\r") != line.rfind('}')
       || line.find('}') == sv::npos) return {};
    auto value = [&](sv key) -> sv {
      auto pos = line.find(key);
      if(pos == sv::npos) return {};
      pos = line.find_first_not_of(" \t", pos + key.size());
      if(pos == sv::npos || line[pos] != ':') return {};
      pos = line.find_first_not_of(" \t", pos + 1);
      return pos == sv::npos ? sv{} : line.substr(pos);
    };
    auto str = [&](sv key) -> sv {
      sv v = value(key);
      if(v.empty() || v.front() != '"') return {};
      auto end = v.find('"', 1);
      return end == sv::npos ? sv{} : v.substr(1,end - 1);
    };
    if(str("\"event\"") != "Scan" || str("\"BodyName\"") != body) return {};
    auto number = [&](sv key) {
      auto v = value(key);
      if(v.empty()) return 0.;
      double x{};
      auto const result = std::from_chars(v.data(), v.data()+v.size(), x);
      if(result.ec != std::errc{} || result.ptr == v.data()+v.size()
         || sv(",} \t").find(*result.ptr) == sv::npos || !std::isfinite(x)) return 0.;
      return x;
    };
    planet_scan_t data{number("\"Radius\""), number("\"SurfaceTemperature\""), number("\"SurfaceGravity\""),
                       number("\"SurfacePressure\""), str("\"AtmosphereType\"") == "CarbonDioxide"
                       && str("\"Name\"") == "CarbonDioxide" && std::abs(number("\"Percent\"") - 100.) < 0.001};
    return data.matches(radius) && data.kelvin < 10000 && data.gravity < 1000 && data.pressure < 1e9 ? data : planet_scan_t{};
    }
  }
