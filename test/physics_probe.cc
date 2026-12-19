#include "../src/planet_scan.h"
#include "../src/dust.h"
#include "../src/water_precipitation.h"
#include <cstdio>
#include <iostream>
#include <string>
int main() {
  std::string line;
  while(std::getline(std::cin,line)) {
    auto s=edworld::parse_planet_scan(line,"Test b",1000000.);
    auto const & a=s.profile;
    auto l=edworld::atmosphere_level(a.height,s.kelvin,s.pressure,s.gravity,a.molar);
    auto const & deck=s.decks.back();
    auto const water=edworld::water_precipitation(s,1000000.,1.f);
    std::printf("{\"mixed\":%.9g,\"lower\":%.9g,\"upper\":%.9g,\"liquid\":%.12g,",
                deck.mixed,deck.lower,deck.upper,edworld::supercooled_pa(s.kelvin));
    std::printf("\"sat_pa\":%.12g,",edworld::water_saturation_pa(s.kelvin));
    std::printf("\"water_pa\":%.12g,\"particles\":%.9g,\"fall\":%.9g,\"rain\":%s,",
                s.water_vapor_pa,water.occupancy,water.fall_ms,water.rain?"true":"false");
    std::printf("\"threshold\":%.12g,\"dust\":%.9g,",edworld::dust_threshold(a.density,s.gravity),
                edworld::dust_activity(s,1000000.,1.2f));
    std::printf("\"valid\":%s,\"airless\":%s,\"M\":%.12g,\"H\":%.12g,\"rho\":%.12g,\"column\":%.12g,\"number\":%.12g,\"T1\":%.12g,\"P1\":%.12g,\"co2\":%.12g,\"ch4\":%.12g,\"nh3\":%.12g,\"ice\":%.12g}\n",
      a.valid?"true":"false",s.confirmed_airless?"true":"false",a.molar,a.height,a.density,a.column,a.number_factor,
      l.temperature,l.pressure,edworld::saturation_pressure("CarbonDioxide",180),
      edworld::saturation_pressure("Methane",110),edworld::saturation_pressure("Ammonia",200),edworld::saturation_pressure("Water",250));
  }
}
