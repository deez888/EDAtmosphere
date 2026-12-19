#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace edworld {
enum class weather_listener_t : std::uint8_t { outside, ship, fighter, srv };

struct weather_sound_t {
  float rain{}, ice{}, wind{};
  weather_listener_t listener{};
};

class weather_synth_t {
public:
  static constexpr unsigned rate{24000};

  std::int16_t sample(weather_sound_t target) noexcept {
    float const noise=random()*2.f-1.f;
    float const impact=random();
    rain_ += .0005f*(target.rain-rain_);
    ice_ += .0005f*(target.ice-ice_);
    wind_ += .0005f*(target.wind-wind_);
    bool const sheltered=target.listener!=weather_listener_t::outside;
    shelter_ += .0005f*(float(sheltered)-shelter_);
    float const hit_tone=target.listener==weather_listener_t::srv ? .98f :
                         target.listener==weather_listener_t::fighter ? .92f : .95f;
    hit_tone_ += .0005f*(hit_tone-hit_tone_);

    // Slow modulation changes the wind bed without short repeating loops.
    wind_low_ += .022f*(noise-wind_low_);
    wind_body_ += .11f*(noise-wind_body_);
    gust_slow_ += .0007f*(wind_low_-gust_slow_);
    float const gust=std::clamp(.65f+12.f*gust_slow_,.25f,1.f);
    float const wind=wind_*gust*(.48f*wind_low_+.12f*wind_body_);

    // Rain imparts a broad noisy pulse. Ice makes sparse, shorter clicks.
    if(impact<rain_*.014f) rain_hit_=std::max(rain_hit_,.13f+.21f*random());
    if(impact>1.f-ice_*.0011f) ice_hit_=std::max(ice_hit_,.08f+.16f*random());
    rain_hit_ *= .965f;
    ice_hit_ *= .89f;
    float const rain=.047f*rain_*(noise-.6f*wind_body_)+rain_hit_*(noise-.3f*wind_low_);
    float const ice=ice_hit_*(noise-wind_body_);
    float const raw=rain+ice+wind;
    muffled_ += .14f*(raw-muffled_);
    // Independent taps excite a short damped panel resonance.
    float tap{};
    if(sheltered && impact<rain_*.0038f) tap=.025f+.020f*random();
    if(sheltered && impact>1.f-ice_*.0008f) tap=.017f+.012f*random();
    float const panel=1.86f*hit_tone_*panel_prev_-.865f*panel_prev2_+tap;
    panel_prev2_=panel_prev_;
    panel_prev_=panel;
    float const mixed=raw*(1.f-shelter_)+(.35f*muffled_+.66f*panel+.8f*tap)*shelter_;
    return static_cast<std::int16_t>(std::clamp(mixed,-.75f,.75f)*32767.f);
  }

private:
  float random() noexcept {
    seed_ ^= seed_<<13;
    seed_ ^= seed_>>17;
    seed_ ^= seed_<<5;
    return static_cast<float>(seed_>>8)/16777216.f;
  }

  std::uint32_t seed_{0x61d92ab3};
  float rain_{}, ice_{}, wind_{}, shelter_{};
  float hit_tone_{.95f}, panel_prev_{}, panel_prev2_{};
  float wind_low_{}, wind_body_{}, gust_slow_{}, rain_hit_{}, ice_hit_{}, muffled_{};
};

void submit_weather_audio(weather_sound_t levels) noexcept;
void service_weather_audio() noexcept;
}
