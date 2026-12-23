#include "settings_menu.h"

#include <imgui.h>

#include <cfloat>

namespace edworld
  {
  namespace
    {
    menu_visibility_t menu;
    HWND foreground{};
    bool save_pending{};
    bool save_failed{};

    auto save_settings() noexcept -> void
      {
      save_failed = !save_menu_settings(acquire_settings());
      save_pending = save_failed;
      }

    auto key_down(int vk) noexcept -> bool { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

    auto update_input(ImGuiIO & io, unsigned width, unsigned height) -> void
      {
      io.ConfigFlags &= ~(ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoKeyboard);
      io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
      POINT cursor{};
      RECT area{};
      bool const mouse = foreground && GetCursorPos(&cursor) && ScreenToClient(foreground, &cursor) &&
                         GetClientRect(foreground, &area) && area.right > 0 && area.bottom > 0 &&
                         PtInRect(&area, cursor);
      io.MouseDrawCursor = mouse;
      if(mouse)
        io.AddMousePosEvent(static_cast<float>(cursor.x) * width / area.right,
                            static_cast<float>(cursor.y) * height / area.bottom);
      else io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
      io.AddMouseButtonEvent(0, mouse && key_down(VK_LBUTTON));
      constexpr std::pair<int, ImGuiKey> navigation[]{
        {VK_TAB, ImGuiKey_Tab}, {VK_UP, ImGuiKey_UpArrow}, {VK_DOWN, ImGuiKey_DownArrow},
        {VK_LEFT, ImGuiKey_LeftArrow}, {VK_RIGHT, ImGuiKey_RightArrow}, {VK_RETURN, ImGuiKey_Enter},
        {VK_SPACE, ImGuiKey_Space}, {VK_ESCAPE, ImGuiKey_Escape}, {VK_SHIFT, ImGuiMod_Shift}
      };
      for(auto const & [vk, key] : navigation)
        io.AddKeyEvent(key, foreground && key_down(vk));
      }

    template<typename T>
    auto toggle(char const * name, T & value, T enabled) -> bool
      {
      bool on = value > T{};
      if(!ImGui::Checkbox(name, &on)) return false;
      value = on ? enabled : T{};
      return true;
      }
    }

  auto poll_settings_menu() noexcept -> bool
    {
    auto const now = GetTickCount64();
    static ULONGLONG next{};
    if(now < next) return menu.open;
    next = now + 8;
    HWND const window = GetForegroundWindow();
    DWORD owner{};
    if(window) GetWindowThreadProcessId(window, &owner);
    bool const focused = owner == GetCurrentProcessId();
    auto const key = VK_F1 + static_cast<int>(settings_menu_key()) - 1;
    bool const down = key_down(key);
    bool const was_open = menu.open;
    menu.update(focused, down);
    if(was_open && !menu.open && save_pending) save_settings();
    foreground = focused ? window : nullptr;
    return menu.open;
    }

  auto settings_menu_input(unsigned width, unsigned height) -> void
    {
    update_input(ImGui::GetIO(), width, height);
    }

  auto draw_settings_menu(unsigned width, unsigned height) -> void
    {
    settings_t s{acquire_settings()};
    auto const & startup = start_fields();
    settings_t const defaults{};
    ImGui::SetNextWindowPos({24.f, 26.f}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({std::min(400.f, width * 0.9f), std::min(548.f, height * 0.88f)}, ImGuiCond_FirstUseEver);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 3.f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, {0.037f, 0.042f, 0.048f, 0.97f});
    ImGui::PushStyleColor(ImGuiCol_TitleBg, {0.18f, 0.075f, 0.022f, 1.f});
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, {0.33f, 0.12f, 0.022f, 1.f});
    ImGui::PushStyleColor(ImGuiCol_CheckMark, {1.f, 0.52f, 0.12f, 1.f});
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, {1.f, 0.52f, 0.12f, 1.f});
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, {1.f, 0.67f, 0.24f, 1.f});
    ImGui::PushStyleColor(ImGuiCol_Button, {0.36f, 0.15f, 0.038f, 1.f});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.58f, 0.24f, 0.038f, 1.f});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, {0.72f, 0.30f, 0.06f, 1.f});
    if(ImGui::Begin("EDPlanetaryFX", &menu.open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings))
      {
      bool changed = ImGui::Checkbox(s.atmosphere_enabled ? "EDPlanetaryFX ON###enabled" : "EDPlanetaryFX OFF###enabled",
                                     &s.atmosphere_enabled);
      ImGui::Separator();
      int preset = static_cast<int>(active_quality(s));
      if(ImGui::Combo("Quality", &preset, quality_names.data(), static_cast<int>(quality_names.size())))
        {
        select_quality(s, static_cast<std::uint32_t>(preset));
        changed = true;
        }
      if(!startup.clouds || !startup.clouds_volume)
        ImGui::TextWrapped("Enable clouds and clouds_volume in the INI and restart for all effects.");
      ImGui::BeginDisabled(!startup.clouds);
      changed |= ImGui::Checkbox("Lower cloud layer", &s.lower_clouds);
      ImGui::EndDisabled();
      ImGui::BeginDisabled(!startup.clouds || !startup.clouds_volume);
      changed |= toggle("Atmospheric scattering", s.atmosphere_scatter, defaults.atmosphere_scatter);
      changed |= toggle("High clouds", s.upper_clouds, defaults.upper_clouds);
      ImGui::BeginDisabled(!s.lower_clouds && s.upper_clouds <= 0.f);
      changed |= toggle("Weather fronts", s.clouds_weather, defaults.clouds_weather);
      changed |= toggle("Cloud cyclones", s.clouds_cyclones, defaults.clouds_cyclones);
      ImGui::EndDisabled();
      changed |= toggle("Snow", s.snow, defaults.snow);
      ImGui::BeginDisabled(!s.snow);
      changed |= ImGui::Checkbox("Falling ice crystals", &s.snow_crystals);
      changed |= ImGui::Checkbox("Snow haze near ground", &s.snow_haze);
      ImGui::EndDisabled();
      ImGui::BeginDisabled(s.atmosphere_scatter <= 0.f);
      changed |= toggle("Dust and aerosol haze", s.haze_strength, defaults.haze_strength);
      ImGui::EndDisabled();
      changed |= toggle("Aurora", s.aurora, defaults.aurora);
      changed |= toggle("Atmospheric entry glow", s.entry_glow, defaults.entry_glow);
      ImGui::EndDisabled();
      if(ImGui::CollapsingHeader("Manual quality"))
        {
        bool manual = false;
        int mode = static_cast<int>(s.clouds_mode);
        if(ImGui::Combo("March mode", &mode, "Automatic\0Near\0Far\0"))
          {
          s.clouds_mode = static_cast<std::uint32_t>(mode);
          manual = true;
          }
        manual |= ImGui::SliderFloat("Near steps", &s.clouds_steps, 1.f, 256.f, "%.0f", ImGuiSliderFlags_NoInput);
        manual |= ImGui::SliderFloat("Far steps", &s.clouds_far_steps, 1.f, 256.f, "%.0f", ImGuiSliderFlags_NoInput);
        manual |= ImGui::SliderFloat("Step budget", &s.clouds_max_steps, 1.f, 256.f, "%.0f", ImGuiSliderFlags_NoInput);
        manual |= ImGui::SliderFloat("Detail range (m)", &s.clouds_detail_range, 1000.f, 2000000.f, "%.0f", ImGuiSliderFlags_NoInput);
        manual |= ImGui::Checkbox("Half resolution", &s.clouds_half_resolution);
        if(manual)
          {
          s.quality_preset = custom_quality;
          changed = true;
          }
        }
      int key = static_cast<int>(s.menu_key - 1);
      if(ImGui::Combo("Menu key", &key, "F1\0F2\0F3\0F4\0F5\0F6\0F7\0F8\0F9\0F10\0F11\0F12\0"))
        {
        s.menu_key = static_cast<unsigned>(key + 1);
        changed = true;
        }
      bool const save = ImGui::Button("Save to INI");
      ImGui::SameLine();
      if(ImGui::Button("Reset menu defaults"))
        {
        // Reset the controls offered here. Keep settings unrelated to this menu.
        apply_menu_settings(defaults);
        save_pending = true;
        save_failed = false;
        }
      else if(changed)
        {
        apply_menu_settings(s);
        save_pending = true;
        save_failed = false;
        }
      if(save) save_settings();
      ImGui::TextDisabled("%s", save_failed ? "Save failed. Check INI access." :
                                 save_pending ? "Applied. Saved when the menu closes." : "Tab / arrows / Enter or mouse");
      ImGui::TextDisabled("Unavailable: rain, dust storms, lightning, sound");
      }
    ImGui::End();
    if(!menu.open && save_pending) save_settings();
    ImGui::PopStyleColor(9);
    ImGui::PopStyleVar();
    }
  }
