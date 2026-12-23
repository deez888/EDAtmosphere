#include "settings_menu.h"

#include <backends/imgui_impl_dx11.h>
#include <imgui_internal.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <cstdio>

namespace edworld
  {
  // Synthetic UI test. All input goes directly to ImGui.
  static settings_t current;
  static settings_t const defaults;
  static unsigned assertion_failures{};
  auto acquire_settings() noexcept -> settings_t const & { return current; }
  auto start_fields() noexcept -> settings_t const & { return defaults; }
  auto settings_menu_key() noexcept -> std::uint32_t { return current.menu_key; }
  auto apply_menu_settings(settings_t const & s) -> void { current = s; }
  auto save_menu_settings(settings_t const &) noexcept -> bool { return true; }
  auto imgui_check_failed(char const * what, char const *, int) noexcept -> void
    {
    std::printf("ImGui assertion: %s\n", what);
    ++assertion_failures;
    }
  }

int main()
  {
  using Microsoft::WRL::ComPtr;
  ComPtr<ID3D11Device> device;
  ComPtr<ID3D11DeviceContext> ctx;
  if(FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
                              device.GetAddressOf(), nullptr, ctx.GetAddressOf())))
    return 1;
  D3D11_TEXTURE2D_DESC desc{};
  desc.Width = 800;
  desc.Height = 600;
  desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
  desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  desc.BindFlags = D3D11_BIND_RENDER_TARGET;
  ComPtr<ID3D11Texture2D> target, staging, white;
  ComPtr<ID3D11RenderTargetView> view;
  if(FAILED(device->CreateTexture2D(&desc, nullptr, target.GetAddressOf())) ||
     FAILED(device->CreateRenderTargetView(target.Get(), nullptr, view.GetAddressOf())))
    return 1;
  desc.BindFlags = 0;
  desc.Usage = D3D11_USAGE_STAGING;
  desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
  if(FAILED(device->CreateTexture2D(&desc, nullptr, staging.GetAddressOf()))) return 1;
  desc.Width = desc.Height = 1;
  desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
  desc.Usage = D3D11_USAGE_IMMUTABLE;
  desc.CPUAccessFlags = 0;
  unsigned const opaque = 0xffffffffu;
  D3D11_SUBRESOURCE_DATA const init{&opaque, sizeof(opaque), 0};
  ComPtr<ID3D11ShaderResourceView> gate;
  if(FAILED(device->CreateTexture2D(&desc, &init, white.GetAddressOf())) ||
     FAILED(device->CreateShaderResourceView(white.Get(), nullptr, gate.GetAddressOf())))
    return 1;

  ImGui::CreateContext();
  auto & io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = {800.f, 600.f};
  if(!ImGui_ImplDX11_Init(device.Get(), ctx.Get()))
    {
    ImGui::DestroyContext();
    return 1;
    }
  bool ok = true;
  auto frame = [&] {
    ImGui_ImplDX11_NewFrame();
    ImGui::NewFrame();
    edworld::draw_settings_menu(800, 600);
    ImGui::Render();
    ok &= ImGui::GetDrawData()->TotalVtxCount > 0;
    ctx->OMSetRenderTargets(1, view.GetAddressOf(), nullptr);
    ctx->PSSetShaderResources(1, 1, gate.GetAddressOf());
    float const black[4]{};
    ctx->ClearRenderTargetView(view.Get(), black);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    };
  frame();
  frame();
  auto const * window = ImGui::FindWindowByName("EDPlanetaryFX");
  if(window)
    {
    auto const pos = window->DC.CursorStartPos;
    io.AddMousePosEvent(pos.x + 8.f, pos.y + 8.f);
    frame();
    for(unsigned i{}; i < 32u; ++i)
      {
      io.AddMouseButtonEvent(0, true);
      frame();
      io.AddMouseButtonEvent(0, false);
      frame();
      ok &= edworld::current.atmosphere_enabled == ((i % 2u) == 1u);
      }
    }
  else ok = false;

  ctx->CopyResource(staging.Get(), target.Get());
  D3D11_MAPPED_SUBRESOURCE mapped{};
  if(SUCCEEDED(ctx->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
    {
    auto const * row = static_cast<unsigned char const *>(mapped.pData) + 35u * mapped.RowPitch;
    ok &= row[40u * 4u] > 16u;
    ctx->Unmap(staging.Get(), 0);
    }
  else ok = false;
  ImGui_ImplDX11_Shutdown();
  ImGui::DestroyContext();
  ctx->ClearState();
  ok &= edworld::assertion_failures == 0;
  std::printf("%s: settings menu rendered on WARP and handled 32 master switch clicks\n", ok ? "PASSED" : "FAIL");
  return ok ? 0 : 1;
  }
