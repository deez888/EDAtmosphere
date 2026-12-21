// edworld: the clouds' constant buffer (clouds3d.hlsl's `clouds` at b4, 152 floats) made of the settings, the planet
// as read and the frame. One place for the game's draw (hooks.cc, from what it read) and the render test
// (test/render_test.cc, from a scene of its own), so the test draws what the game gets.
#pragma once

#include "atmosphere_kind.h"
#include "atmosphere_scattering.h"
#include "aurora.h"
#include "fits.h"
#include "runtime.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace edworld
  {
  inline constexpr std::size_t clouds_value_count{156u};

  ///\brief the planet the clouds are for, as read off the game (hooks.cc) or set by a test
  struct clouds_planet_t
    {
    atmosphere_kind_e kind{atmosphere_kind_e::unknown};  ///< unknown: none of the kinds' clouds, no storms, no aurora
    float radius{};       ///< metres
    float kind_weight{};  ///< how far the kind's clouds have come in, 0..1
    float day_s{};        ///< its day, 0 = not read yet
    float day_fade{};     ///< how far what waits for the day has come in since it was read, 0..1
    float spin{-1.f};     ///< the way it turns about y, +1 or -1
    bool volcanic{};      ///< neon's second print
    float light_rg{}, light_bg{}, light_g{};  ///< the star's light at the last read (light_g 0 = none read)
    double utc_s{};       ///< the time the storm's level and the substorms follow
    };

  ///\brief what changes each draw beside the planet
  struct clouds_frame_t
    {
    float seconds{};          ///< the clouds' clock (the wind, the aurora's motion)
    double flicker_s{};       ///< the same clock in double, for the aurora's flicker
    float pixel{1.f};         ///< 2 when the volume is drawn at half size
    float port_height{};      ///< picture height in pixels
    planet_scan_t scan{};
    float scan_weight{1.f};
    atmosphere_kind_e native_optical_kind{atmosphere_kind_e::unknown};
    bool game_atmosphere_shell{}; // actual atmosphere draw, even before a Scan is read
    float entry_radius{};
    float entry{};            ///< smoothed glide effect strength
    float port_width{};       ///< the picture's width, pixels
    float noise_shift{};      ///< the steps' start moved by this, 0..1 (clouds_noise_shift)
    std::array<float, 12> snow{};  ///< the snow's values 112..123 (hooks.cc keeps the eye's way)
    };

  // Pure, stable parts of the draw constants. Each rendering thread owns
  // its memo; the scan fade, winds, light and aurora animation are live.
  struct clouds_solver_cache_t
    {
    struct optics_t
      {
      atmosphere_kind_e kind{atmosphere_kind_e::unknown};
      double radius{};
      planet_scan_t scan{};
      scattering_profile_t value{};

      auto get(atmosphere_kind_e k, double r, planet_scan_t const & s) noexcept -> scattering_profile_t
        {
        if(kind != k || radius != r || !(scan == s))
          {
          kind = k;
          radius = r;
          scan = s;
          value = scattering_profile(k, r, s);
          }
        return value;
        }
      };
    optics_t prior, measured;
    std::array<float, 3> cyclone_key{};
    cyclone_set_t cyclones{};

    auto cyclone_profile(float radius, float rossby, float spin) noexcept -> cyclone_set_t
      {
      std::array<float, 3> const key{radius, rossby, spin};
      if(key != cyclone_key)
        {
        cyclone_key = key;
        cyclones = cyclones_of(rossby, static_cast<std::uint64_t>(std::llround(radius)), spin);
        }
      return cyclones;
      }
    };

  ///\brief what the values were made of, for the log lines of a change
  struct clouds_report_t
    {
    cyclone_set_t storms{};
    float rossby{};
    bool aurora_on{};
    aurora_planet_t aurora{};
    float level{};
    aurora_height_t height{};
    };

  ///\brief the shift of the steps' start (0..1) this frame: the frame times the golden ratio's fraction, so each frame's
  /// grain differs from the last ones; by edupscale's jitter frame (-1: it does not jitter) or, with mode 2 and no
  /// jitter, edworld's own count of the clouds' draws
  [[nodiscard]]
  constexpr auto clouds_noise_shift(std::uint32_t mode, int jitter_frame, std::uint64_t own_frame) noexcept -> float
    {
    if(mode == 0u or (mode != 2u and jitter_frame < 0))
      return 0.f;  // a mode over 2 as 1
    std::uint64_t const n{jitter_frame >= 0 ? static_cast<std::uint64_t>(jitter_frame) : own_frame};
    double const x{static_cast<double>(n % 1000003u) * 0.6180339887498949};
    return static_cast<float>(x - static_cast<double>(static_cast<std::uint64_t>(x)));
    }

  static_assert(clouds_noise_shift(0u, 5, 5u) == 0.f and clouds_noise_shift(1u, -1, 5u) == 0.f and clouds_noise_shift(2u, -1, 0u) == 0.f
                and clouds_noise_shift(1u, 1, 0u) > 0.618f and clouds_noise_shift(1u, 1, 0u) < 0.619f
                and clouds_noise_shift(2u, -1, 1u) > 0.618f and clouds_noise_shift(2u, 2, 7u) == clouds_noise_shift(1u, 2, 0u));

  ///\brief the clouds' and the aurora's settings held to the ranges clouds_values gives the shader (the table's
  /// "(clamped)"), after each read of the ini: the settings published are the ones drawn. clouds_values holds them
  /// again and gets the same values (test_app checks it)
  inline auto clouds_settings_held(settings_t & s) noexcept -> void
    {
    s.clouds_steps = clouds_steps_held(s.clouds_steps);
    s.clouds_far_steps = clouds_steps_held(s.clouds_far_steps);
    s.clouds_max_steps = clouds_steps_held(s.clouds_max_steps);
    s.clouds_near_to = std::max(s.clouds_near_to, s.clouds_near_from + 0.001f);
    s.clouds_full_from_px = std::max(s.clouds_full_from_px, s.clouds_hide_below_px + 1.f);
    s.clouds_edge_full_px = std::max(s.clouds_edge_full_px, s.clouds_edge_hide_px + 0.01f);
    s.clouds_edge_band_px = std::max(s.clouds_edge_band_px, 0.01f);
    s.clouds_haze = std::max(s.clouds_haze, 0.f);
    s.clouds_size_var = std::clamp(s.clouds_size_var, 0.f, 0.9f);
    s.clouds_weather = std::clamp(s.clouds_weather, 0.f, 2.f);
    // as atmosphere_clouds and atmosphere_clouds_tinted take them: below 0 (and NaN) as 0, no top
    s.clouds_physics_intensity = s.clouds_physics_intensity > 0.f ? s.clouds_physics_intensity : 0.f;
    s.clouds_tint = s.clouds_tint > 0.f ? s.clouds_tint : 0.f;
    s.aurora_gain = std::clamp(s.aurora_gain, 0.f, 3.f);
    // below 0: by the time, kept as it is
    if(s.aurora_activity >= 0.f)
      s.aurora_activity = std::min(s.aurora_activity, 9.f);
    s.aurora_dance = std::clamp(s.aurora_dance, 0.f, 2.f);
    }

  ///\brief values 0..151 of the clouds' buffer: the start-only fields from `start`, the live ones from `s` (the game
  /// gives the two from their own places; a test may give the same settings twice)
  inline auto clouds_values(settings_t const & start, settings_t const & s, clouds_planet_t const & p,
                            clouds_frame_t const & f, std::array<float, clouds_value_count> & v,
                            clouds_solver_cache_t * cache = nullptr) -> clouds_report_t
    {
    v.fill(0.f);
    if(f.scan.clear_cloud_decks) v[150] = static_cast<float>(f.scan.radius);
    v[128] = std::clamp(s.upper_clouds, 0.f, 1.f);
    v[129] = std::clamp(s.haze_strength, 0.f, 2.f);
    v[130] = std::clamp(s.entry_glow, 0.f, 1.f) * std::clamp(f.entry, 0.f, 1.f);
    v[131] = f.port_height;
    clouds_report_t report{};
    v[0] = start.clouds_bottom;
    v[1] = start.clouds_top;
    v[2] = start.clouds_cover;
    v[3] = start.clouds_light;
    v[4] = clouds_steps_held(s.clouds_steps);
    v[5] = start.clouds_density;
    v[6] = start.clouds_opacity;
    v[152] = s.lower_clouds ? 0.f : 1.f;
    v[7] = start.clouds_top_gain;
    v[8] = start.clouds_min_light;
    v[9] = start.clouds_under_gain;
    v[10] = start.clouds_detail;
    v[11] = start.clouds_detail_size;
    v[12] = s.clouds_detail_range;
    v[13] = start.clouds_detail_edge;
    v[14] = start.clouds_detail_gap;
    v[15] = f.seconds;
    v[16] = start.clouds_wind_low / 3.6f;
    v[17] = start.clouds_wind_high / 3.6f;
    v[18] = f.pixel;
    v[19] = static_cast<float>(s.clouds_game_fade);
    v[20] = static_cast<float>(s.clouds_mode);
    v[21] = clouds_steps_held(s.clouds_far_steps);
    v[22] = s.clouds_near_from;
    v[23] = std::max(s.clouds_near_to, s.clouds_near_from + 0.001f);
    v[24] = static_cast<float>(s.clouds_debug);
    v[25] = f.port_width;
    v[26] = s.clouds_hide_below_px;
    v[27] = std::max(s.clouds_full_from_px, s.clouds_hide_below_px + 1.f);
    v[28] = clouds_steps_held(s.clouds_max_steps);
    v[29] = s.clouds_edge_hide_px;
    v[30] = std::max(s.clouds_edge_full_px, s.clouds_edge_hide_px + 0.01f);
    v[31] = std::max(s.clouds_edge_band_px, 0.01f);
    v[32] = std::max(s.clouds_haze, 0.f);
    v[43] = std::clamp(s.clouds_size_var, 0.f, 0.9f);
    // the flicker's phase, wound in double: the shader's float seconds lose the 8 Hz after hours (C23)
    v[91] = static_cast<float>(std::fmod(f.flicker_s * 50.265, 6.283185307179586));
    std::copy(f.snow.begin(), f.snow.end(), v.begin() + 112);
    v[89] = atmosphere_weather_shift * std::clamp(s.clouds_weather, 0.f, 2.f);
    float const blend = f.scan_weight * f.scan_weight * (3.f - 2.f * f.scan_weight);
    bool const measured{f.scan.matches(p.radius) && f.scan.optics.molar > 0.};
    bool const known_kind{p.kind != atmosphere_kind_e::unknown};
    bool const by_kind{s.clouds_by_kind && known_kind};
    bool const scan_present = f.scan.matches(f.scan.radius) || f.scan.vacuum;
    bool const optical_profile = scan_present || known_kind;
    v[147] = f.game_atmosphere_shell ? 1.f : 0.f;
    if(optical_profile || f.game_atmosphere_shell)
      v[127] = std::clamp(s.atmosphere_scatter, 0.f, 1.f);
    if(optical_profile && v[127] > 0.f)
      {
      double const radius = scan_present ? f.scan.radius : p.radius;
      auto const native_kind = std::abs(p.radius - radius) >= 4. ? atmosphere_kind_e::unknown :
        f.scan.matches(p.radius) && f.scan.journal_kind != atmosphere_kind_e::unknown ? f.native_optical_kind : p.kind;
      auto const kind = f.scan.journal_kind == atmosphere_kind_e::unknown ? native_kind : f.scan.journal_kind;
      auto const prior = cache ? cache->prior.get(native_kind, radius, {}) : scattering_profile(native_kind, radius, {});
      auto const profile = cache ? cache->measured.get(kind, radius, f.scan) : scattering_profile(kind, radius, f.scan);
      float const fade = f.scan.vacuum ? 1.f : scan_present ? blend : 0.f;
      v[133] = std::lerp(prior.dust_fraction, profile.dust_fraction, fade);
      for(std::size_t c = 0; c < 3; ++c)
        {
        v[136u+c] = std::lerp(prior.rayleigh[c], profile.rayleigh[c], fade);
        v[140u+c] = std::lerp(prior.absorption[c], profile.absorption[c], fade);
        v[144u+c] = std::lerp(prior.aerosol[c], profile.aerosol[c], fade);
        }
      v[139] = profile.oxygen * fade;
      v[143] = std::lerp(prior.violet, profile.violet, fade);
      v[148] = static_cast<float>(radius);
      v[149] = std::lerp(prior.height_ratio, profile.height_ratio, fade);
      }
    if(known_kind || measured)
      {
      v[33] = p.radius;
      v[132] = std::lerp(atmospheric_height_ratio(p.kind, p.radius),
                         atmospheric_height_ratio(p.kind, p.radius, f.scan), blend);
      v[134] = 1.f;
      if(f.scan.matches(p.radius))
        {
        double const molar = measured ? f.scan.optics.molar :
          atmosphere_physics_table[static_cast<std::size_t>(p.kind)-1u].molar * 0.001;
        double const density = f.scan.pressure * molar / (8.314462618 * f.scan.kelvin);
        v[134] = std::lerp(1.f, static_cast<float>(std::clamp(density / 0.09, 0.001, 4.)), blend);
        }
      }
    if(!by_kind)
      return report;

    v[135] = 1.f; // lower cloud cover multiplier
    if(f.scan.matches(p.radius))
      {
      double const saturation{co2_vapour_pressure(f.scan.kelvin)};
      // Surface saturation is a weak prior, not a forecast of higher-level cloud.
      if(f.scan.pure_co2 && p.kind == atmosphere_kind_e::carbon_dioxide && saturation > 0.)
        v[135] = static_cast<float>(0.8 + 0.2 * std::clamp(f.scan.pressure / saturation, 0., 1.));
      }
    if(std::abs(f.entry_radius - p.radius) >= 4.f) v[130] = 0.f;
    // 33..42: the planet whose kind is known and its clouds
    atmosphere_clouds_t const c{atmosphere_clouds_tinted(atmosphere_clouds(p.kind, s.clouds_physics_intensity), s.clouds_tint)};
    v[33] = p.radius;
    v[34] = p.kind_weight * p.kind_weight * (3.f - 2.f * p.kind_weight);
    v[35] = c.bottom;
    v[36] = c.top;
    v[37] = c.cover * std::lerp(1.f, v[135], blend);
    v[38] = c.opacity * start.clouds_opacity;
    v[39] = c.detail * start.clouds_detail;
    v[40] = c.tint[0];
    v[41] = c.tint[1];
    v[42] = c.tint[2];

    // 44..85: the storms, each its centre and size, then their twists, then their count; none until the day is read
    // (they would stand on the kind's median and jump), then they grow in
    report.rossby = rossby_ratio(p.kind, p.radius, p.day_s);
    if(s.clouds_cyclones and p.day_s > 0.f)
      {
      report.storms = cache ? cache->cyclone_profile(p.radius, report.rossby, p.spin) :
                              cyclones_of(report.rossby, static_cast<std::uint64_t>(std::llround(p.radius)), p.spin);
      for(std::uint32_t i{}; i != report.storms.count; ++i)
        {
        v[44u + i * 4u] = report.storms.at[i].x;
        v[45u + i * 4u] = report.storms.at[i].y;
        v[46u + i * 4u] = report.storms.at[i].z;
        v[47u + i * 4u] = report.storms.at[i].size * std::max(p.day_fade, 0.01f);  // the shader divides by the size
        v[76u + i] = report.storms.at[i].twist;
        }
      v[84] = static_cast<float>(report.storms.count);
      }

    // 86..90: the lumps by the layer, then how far the weather moves a cloud's edge and the R/L it follows
    if(s.clouds_lumps_by_layer)
      {
      atmosphere_lumps_t const l{atmosphere_lumps(p.kind, p.radius)};
      v[86] = l.scale;
      v[87] = l.detail_m;
      v[88] = l.lean;
      }
    v[90] = report.rossby;

    // 92..111: the aurora, over the clouds' top as the storms raise it (twice the layer on a planet with storms, C17)
    float const tower{v[84] > 0.f ? 1.f + p.day_fade * p.day_fade * (3.f - 2.f * p.day_fade) : 1.f};
    if(s.aurora)
      {
      std::uint64_t const seed{static_cast<std::uint64_t>(std::llround(p.radius))};
      report.aurora = aurora_planet(p.radius, p.day_s, report.rossby, p.volcanic, seed);
      if(s.aurora_field >= 0.f)
        report.aurora.field = s.aurora_field >= 0.5f;
      float const raw_level{s.aurora_activity >= 0.f ? std::min(s.aurora_activity, 9.f) : aurora_storm_level(seed, p.utc_s)};
      // a strong star's wind adds to the storm here, once, for the substorms and the shader's oval alike (C14); no
      // light read yet: no wind added
      float const wind{p.light_g > 0.f ? aurora_star_wind(p.light_rg, p.light_bg, p.light_g) : 0.6f};
      report.level = aurora_level_with_wind(raw_level, wind);
      aurora_substorm_t const sub{aurora_substorm(report.level, report.aurora.substorm_s, p.utc_s, seed)};
      aurora_colours_t const colours{aurora_colours(p.kind)};
      // no aurora until the planet's day is read (its field and substorms come from the day), then it comes in; a
      // field set by hand (aurora_field) needs no day. Without a field of its own the glow is the same in a storm as
      // in a quiet sky (C15)
      float const fade{s.aurora_field >= 0.f ? 1.f : p.day_fade};
      report.height = aurora_height(p.kind, p.radius, tower);
      report.aurora_on = true;
      v[92] = colours.yield * std::clamp(s.aurora_gain, 0.f, 3.f) * (report.aurora.field ? sub.bright : 1.f) * fade;
      v[93] = report.level;
      v[94] = sub.dance * std::clamp(s.aurora_dance, 0.f, 2.f);
      v[95] = sub.shift;
      std::copy(colours.low, colours.low + 3, v.begin() + 96);
      v[99] = s.aurora_flicker ? 1.f : 0.f;
      std::copy(colours.high, colours.high + 3, v.begin() + 100);
      v[103] = report.aurora.field ? 1.f : 0.f;
      std::copy(report.aurora.axis, report.aurora.axis + 3, v.begin() + 104);
      v[107] = report.height.floor;
      v[108] = report.height.ceiling;
      std::copy(colours.edge, colours.edge + 3, v.begin() + 109);
      }

    // 124..127: the weather's R/L from the kind's median (before the day was read) and how far the day's R/L has come
    // in, over the same 4 s as the storms (C19)
    v[124] = rossby_ratio(p.kind, p.radius, 0.f);
    v[125] = p.day_s > 0.f ? p.day_fade : 1.f;
    v[127] = std::clamp(s.atmosphere_scatter, 0.f, 1.f);
    v[126] = f.noise_shift;  // the steps' start moved (clouds_noise_time)

    // the storms tower to twice the layer's height (v1.4s): the kind's top raised, the tower told to the shader
    if(v[84] > 0.f)
      {
      v[36] = v[35] + (v[36] - v[35]) * tower;
      v[85] = tower;
      }
    v[151] = 0.35f * (v[36] - v[35]);
    if(measured && f.scan.cloud_top_m > f.scan.cloud_base_m)
      {
      // Limit extreme low-gravity shells to the renderer's atmosphere envelope.
      double scale = std::min(1. / p.radius, 0.19 / f.scan.cirrus_base_m);
      float base = static_cast<float>(scale * f.scan.cloud_base_m);
      float depth = std::max(0.000004f, static_cast<float>(scale * (f.scan.cloud_top_m - f.scan.cloud_base_m)));
      float top = base + depth * tower;
      float gap = std::max(0.1f * depth, static_cast<float>(scale * f.scan.cirrus_base_m) - top);
      v[35] = std::lerp(v[35], base, blend);
      v[36] = std::lerp(v[36], top, blend);
      v[151] = std::lerp(v[151], gap, blend);
      }
    return report;
    }

  // Resolve the journal profile identically for the live draw and synthetic flights.
  inline auto flight_clouds_values(settings_t const & start, settings_t const & s, clouds_planet_t & p,
                                   clouds_frame_t f, std::array<float, clouds_value_count> & v,
                                   clouds_solver_cache_t * cache = nullptr) -> clouds_report_t
    {
    if(!f.scan.matches(p.radius))
      return clouds_values(start, s, p, f, v, cache);
    auto const native = p;
    f.native_optical_kind = native.kind;
    bool const identified = f.scan.journal_kind != atmosphere_kind_e::unknown;
    if(identified)
      {
      p.kind = f.scan.journal_kind;
      p.kind_weight = native.kind == atmosphere_kind_e::unknown ?
                      f.scan_weight : std::max(native.kind_weight, f.scan_weight);
      }
    double const period = std::abs(f.scan.rotation_s);
    if(period >= 60. && period <= 1e9)
      {
      p.day_s = static_cast<float>(period);
      p.day_fade = f.scan_weight;
      p.spin = f.scan.rotation_s > 0. ? -1.f : 1.f;
      }
    auto const report = clouds_values(start, s, p, f, v, cache);
    if(f.scan_weight < 1.f && native.kind != atmosphere_kind_e::unknown && p.kind != native.kind)
      {
      // Interpolate continuous deck parameters only. Storm counts and IDs are discrete.
      std::array<float, clouds_value_count> before{};
      f.scan = {};
      clouds_values(start, s, native, f, before);
      float const w = f.scan_weight * f.scan_weight * (3.f - 2.f * f.scan_weight);
      for(auto i : {35,36,37,38,39,40,41,42,86,87,88,132,151})
        v[i] = std::lerp(before[i], v[i], w);
      }
    return report;
    }
  }  // namespace edworld
