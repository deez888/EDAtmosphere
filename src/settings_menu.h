#pragma once

#include "runtime.h"

#include <edplugin_common/ini/ini_text.h>
#include <algorithm>
#include <array>
#include <span>
#include <utility>

// Runtime controls shared by INI persistence, the menu and the draw hook.
namespace edworld
  {
  inline constexpr std::uint32_t custom_quality{4};
  inline constexpr std::array quality_names{"Low", "Medium", "High", "Ultra", "Custom"};
  struct quality_t
    {
    std::uint32_t mode;
    float steps, far_steps, max_steps, detail_range;
    bool half_resolution;
    bool operator==(quality_t const &) const = default;
    };

  inline constexpr std::array<quality_t, custom_quality> qualities{{
    {0, 16.f, 4.f, 48.f, 160000.f, true},
    {0, 24.f, 6.f, 72.f, 300000.f, true},
    {0, 32.f, 6.f, 96.f, 500000.f, true},
    {0, 40.f, 8.f, 128.f, 750000.f, false},
  }};

  inline auto quality_of(settings_t const & s) noexcept -> quality_t
    {
    return {s.clouds_mode, s.clouds_steps, s.clouds_far_steps, s.clouds_max_steps, s.clouds_detail_range, s.clouds_half_resolution};
    }

  inline auto active_quality(settings_t const & s) noexcept -> std::uint32_t
    {
    return s.quality_preset < custom_quality && quality_of(s) == qualities[s.quality_preset] ? s.quality_preset : custom_quality;
    }

  inline auto select_quality(settings_t & s, std::uint32_t index) noexcept -> void
    {
    s.quality_preset = std::min(index, custom_quality);
    if(index >= custom_quality) return;
    auto const & q = qualities[index];
    s.clouds_mode = q.mode;
    s.clouds_steps = q.steps;
    s.clouds_far_steps = q.far_steps;
    s.clouds_max_steps = q.max_steps;
    s.clouds_detail_range = q.detail_range;
    s.clouds_half_resolution = q.half_resolution;
    }

  inline auto snow_parts_for(settings_t const & s) noexcept -> unsigned
    {
    if(!s.snow || s.snow_gain <= 0.f) return 0u;
    return (s.snow_crystals ? 1u : 0u) | (s.snow_haze ? 2u : 0u);
    }

  struct atmosphere_pass_t
    {
    bool volume, flat;
    explicit operator bool() const noexcept { return volume || flat; }
    };

  inline auto atmosphere_pass(settings_t const & s) noexcept -> atmosphere_pass_t
    {
    if(!s.atmosphere_enabled || !s.clouds) return {};
    bool const lower = s.lower_clouds && s.clouds_opacity > 0.f;
    bool const volume = s.clouds_volume && (lower || s.upper_clouds > 0.f || s.aurora ||
                        s.atmosphere_scatter > 0.f || s.entry_glow > 0.f || snow_parts_for(s));
    return {volume, s.lower_clouds && s.clouds_alpha > 0.f};
    }

  inline bool is_menu_setting(std::string_view name) noexcept
    {
    constexpr std::string_view keys[]{
      "atmosphere_enabled", "menu_key", "quality_preset", "lower_clouds", "clouds_half_resolution",
      "clouds_mode", "clouds_steps", "clouds_far_steps", "clouds_max_steps", "clouds_detail_range",
      "atmosphere_scatter", "upper_clouds", "clouds_weather", "clouds_cyclones", "snow", "snow_haze",
      "snow_crystals", "haze_strength", "aurora", "entry_glow"
    };
    return std::find(std::begin(keys), std::end(keys), name) != std::end(keys);
    }

  inline auto update_menu_ini(std::string_view original, std::span<std::pair<std::string_view, std::string> const> values)
    -> std::string
    {
    using namespace edplugin_common;
    auto body = ini_without_bom(original);
    std::string result{original.substr(0, original.size() - body.size())};
    auto const newline = ini_line_end(original);
    std::vector<bool> written(values.size(), false);
    while(!body.empty())
      {
      auto const end = body.find('\n');
      auto const line = body.substr(0, end);
      auto const parsed = parse_ini_line(line);
      auto const field = std::find_if(values.begin(), values.end(), [&](auto const & v) { return v.first == parsed.key; });
      if(parsed.kind == ini_line_e::setting && !parsed.adding && field != values.end())
        {
        auto const old = ini_value(parsed.value, comment_e::anywhere);
        auto const offset = static_cast<std::size_t>(old.data() - line.data());
        result.append(line.substr(0, offset));
        if(old.empty()) result += ' ';
        result += field->second;
        if(old.empty() && offset < line.size() && (line[offset] == ';' || line[offset] == '#')) result += ' ';
        result.append(line.substr(offset + old.size()));
        written[static_cast<std::size_t>(field - values.begin())] = true;
        }
      else result.append(line);
      if(end == body.npos) break;
      result += '\n';
      body.remove_prefix(end + 1);
      }
    for(std::size_t i{}; i < values.size(); ++i)
      if(!written[i])
        {
        if(result.size() > original.size() - ini_without_bom(original).size() && result.back() != '\n')
          result.append(newline);
        result.append(values[i].first);
        result += " = ";
        result += values[i].second;
        result.append(newline);
        }
    return result;
    }

  struct menu_visibility_t
    {
    bool open{}, held{};
    auto update(bool focused, bool down) noexcept -> void
      {
      if(focused && down && !held) open = !open;
      // Do not open on a key already held when focus returns.
      held = down;
      }
    };

  auto poll_settings_menu() noexcept -> bool;
  auto settings_menu_input(unsigned width, unsigned height) -> void;
  auto draw_settings_menu(unsigned width, unsigned height) -> void;
  }
