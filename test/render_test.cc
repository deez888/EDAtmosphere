// edworld render test (2026-11-18, Artur: flying to planets to check each change costs too much): the clouds' volume
// shader (shaders/clouds3d.hlsl) drawn with the system d3d11 into a float target for scenes of several atmospheres -
// from orbit by day and by night (the aurora), at the limb, inside the layer, on the ground (the snow) - its buffer
// made by clouds_values (src/clouds_values.h), the same as the game's draw. Checked by numbers that do not depend on
// the driver (no NaN, clouds on the disc, the aurora at night only and stronger in a storm, no jump between two frames)
// and against reference pictures (test/data/render/*.png, made again on purpose with --update).
// Usage: render_test.exe <out dir> [<reference dir>] [--update] [--shaders <dir>] [--size <w> <h>]; exit 0 when all checks pass
#include <windows.h>
#include <psapi.h>
#include "test_driver.h"
#include <d3d11.h>
#include <dxgi.h>
#include <wincodec.h>

#include "blue_noise.h"
#include "clouds_values.h"
#include "snow.h"

#include "clouds3d_ps.h"
#include "clouds3d_vs.h"
#include "clouds_up_ps.h"
#include "clouds_up_vs.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <numeric>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace
  {
  using namespace edworld;

  UINT width{320u};
  UINT height{160u};
  int failures{};

  auto check(bool ok, char const * what) -> void
    {
    std::printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if(not ok)
      ++failures;
    }

  struct vec_t
    {
    float x, y, z;
    };

  auto operator-(vec_t a, vec_t b) -> vec_t { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
  auto operator*(vec_t a, float s) -> vec_t { return {a.x * s, a.y * s, a.z * s}; }
  auto dot(vec_t a, vec_t b) -> float { return a.x * b.x + a.y * b.y + a.z * b.z; }
  auto cross(vec_t a, vec_t b) -> vec_t { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
  auto normalized(vec_t a) -> vec_t { return a * (1.f / std::sqrt(dot(a, a))); }

  ///\brief one picture: the planet (its frame the world's axes, at the origin), the eye, where it looks, the star
  struct scene_t
    {
    std::string name;
    atmosphere_kind_e kind;
    float radius;      ///< metres
    vec_t eye;         ///< in radii from the planet's centre
    vec_t look;        ///< the point looked at, in radii
    vec_t sun{1.f, 0.f, 0.f};  ///< towards the star
    float activity{-1.f};      ///< aurora_activity, -1 = by the time
    float field{-1.f};         ///< aurora_field
    bool aurora{true};
    bool snow{};
    float seconds{1000.f};
    float day_fade{1.f};
    float show{1.f};  ///< the picture's brightness (the night's: the aurora seen)
    float upper{1.f};
    float haze{1.f};
    float entry{};
    planet_scan_t scan{};
    float scatter{};  ///< extra scattering is off for the upstream reference pictures
    float weather{1.f};
    float opacity{0.75f};
    bool game_shell{};
    unsigned mode{};
    float steps{32.f};
    float max_steps{96.f};
    float game_shell_fade{1.f};
    float scan_weight{1.f};
    float profile_radius_offset{};
    vec_t star_rgb{480.f, 468.f, 440.f};
    float vertical_fov{1.0471976f}; // radians
    bool fixed_up{};
    bool cyclones{true};
    bool lower{true};
    float noise_phase{};
    };

  // The scanned ammonia moon has a high, thin cirrus layer. The local
  // skyline may dip below the reference sphere in a valley.
  auto hyades_horizon(float altitude) -> scene_t
    {
    scene_t s{.name="hyades", .kind=atmosphere_kind_e::ammonia, .radius=1259270.5f,
              .eye={1.f + altitude / 1259270.5f,0.f,0.f}, .look={}, .sun={0.65f,0.2f,0.8f}, .aurora=false};
    s.scan = parse_planet_scan(
      R"({"event":"Scan","BodyName":"Hyades","AtmosphereType":"Ammonia","Radius":1259270.5,"SurfaceTemperature":172.706894,"SurfaceGravity":1.524685,"SurfacePressure":141.920258,"AtmosphereComposition":[{"Name":"Ammonia","Percent":100}]})",
      "Hyades", s.radius);
    s.look = {s.eye.x - std::sqrt(std::max(0.f,s.eye.x*s.eye.x-1.f)),0.f,1.f};
    s.vertical_fov=0.34f;
    s.game_shell=true;
    s.scatter=0.45f;
    return s;
    }

  struct gpu_t
    {
    ID3D11Device * device{};
    ID3D11DeviceContext * ctx{};
    ID3D11VertexShader * vs{};
    ID3D11PixelShader * ps{};
    ID3D11InputLayout * layout{};
    ID3D11Buffer * vb{};
    ID3D11Buffer * ib{};
    UINT index_count{};
    ID3D11Buffer * object{};
    ID3D11Buffer * frame{};
    ID3D11Buffer * clouds{};
    ID3D11ShaderResourceView * depth{};
    ID3D11ShaderResourceView * noise{};
    ID3D11Texture2D * target{};
    ID3D11RenderTargetView * rtv{};
    ID3D11Texture2D * staging{};
    ID3D11RasterizerState * raster{};
    ID3D11DepthStencilState * no_depth{};
    };

  auto make_buffer(ID3D11Device * device, UINT bytes, UINT bind, void const * data = nullptr) -> ID3D11Buffer *
    {
    D3D11_BUFFER_DESC d{};
    d.ByteWidth = bytes;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = bind;
    D3D11_SUBRESOURCE_DATA init{};
    init.pSysMem = data;
    ID3D11Buffer * b{};
    device->CreateBuffer(&d, data ? &init : nullptr, &b);
    return b;
    }

  auto read_file(std::string const & path) -> std::vector<std::uint8_t>
    {
    std::vector<std::uint8_t> bytes;
    if(FILE * const f{std::fopen(path.c_str(), "rb")})
      {
      std::uint8_t buf[65536];
      for(std::size_t n; (n = std::fread(buf, 1, sizeof buf, f)) != 0;)
        bytes.insert(bytes.end(), buf, buf + n);
      std::fclose(f);
      }
    return bytes;
    }

  ///\brief shaders: edworld's own (built in), or another's from <dir>\clouds3d_vs.cso and clouds3d_ps.cso (an older
  /// build's, to compare)
  auto make_gpu(std::string const & shaders) -> gpu_t
    {
    gpu_t g{};
    std::vector<std::uint8_t> vs_code(g_clouds3d_vs, g_clouds3d_vs + sizeof g_clouds3d_vs);
    std::vector<std::uint8_t> ps_code(g_clouds3d_ps, g_clouds3d_ps + sizeof g_clouds3d_ps);
    if(not shaders.empty())
      {
      vs_code = read_file(shaders + "\\clouds3d_vs.cso");
      ps_code = read_file(shaders + "\\clouds3d_ps.cso");
      }
    D3D_FEATURE_LEVEL level{};
    HRESULT hr{D3D11CreateDevice(nullptr, test_driver(), nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g.device, &level, &g.ctx)};
    if(FAILED(hr))
      {
      std::printf("render: hardware unavailable (0x%08lX), trying WARP\n", static_cast<unsigned long>(hr));
      hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g.device, &level, &g.ctx);
      }
    if(FAILED(hr))
      {
      std::printf("render: D3D11 device failed (0x%08lX)\n", static_cast<unsigned long>(hr));
      return g;
      }
    if(vs_code.empty() or ps_code.empty())
      return g;
    g.device->CreateVertexShader(vs_code.data(), vs_code.size(), nullptr, &g.vs);
    g.device->CreatePixelShader(ps_code.data(), ps_code.size(), nullptr, &g.ps);
    D3D11_INPUT_ELEMENT_DESC const element{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0};
    g.device->CreateInputLayout(&element, 1, vs_code.data(), vs_code.size(), &g.layout);
    // a unit sphere, as the game's shell
    constexpr int rings{48}, sectors{96};
    std::vector<float> vertices;
    std::vector<std::uint32_t> indices;
    for(int r{}; r <= rings; ++r)
      for(int s{}; s <= sectors; ++s)
        {
        float const theta{3.14159265f * static_cast<float>(r) / rings};
        float const phi{6.2831853f * static_cast<float>(s) / sectors};
        vertices.insert(vertices.end(), {std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)});
        }
    for(int r{}; r != rings; ++r)
      for(int s{}; s != sectors; ++s)
        {
        std::uint32_t const a{static_cast<std::uint32_t>(r * (sectors + 1) + s)}, b{a + sectors + 1u};
        indices.insert(indices.end(), {a, b, a + 1u, a + 1u, b, b + 1u});
        }
    g.index_count = static_cast<UINT>(indices.size());
    g.vb = make_buffer(g.device, static_cast<UINT>(vertices.size() * sizeof(float)), D3D11_BIND_VERTEX_BUFFER, vertices.data());
    g.ib = make_buffer(g.device, static_cast<UINT>(indices.size() * sizeof(std::uint32_t)), D3D11_BIND_INDEX_BUFFER, indices.data());
    g.object = make_buffer(g.device, 13u * 16u, D3D11_BIND_CONSTANT_BUFFER);
    g.frame = make_buffer(g.device, clouds_frame_rows * 16u, D3D11_BIND_CONSTANT_BUFFER);
    g.clouds = make_buffer(g.device, static_cast<UINT>(clouds_value_count * sizeof(float)), D3D11_BIND_CONSTANT_BUFFER);
    // the scene's depth: nothing in front (reversed depth, 0 = far)
    {
    D3D11_TEXTURE2D_DESC t{};
    t.Width = width;
    t.Height = height;
    t.MipLevels = t.ArraySize = 1;
    t.Format = DXGI_FORMAT_R32_FLOAT;
    t.SampleDesc.Count = 1;
    t.Usage = D3D11_USAGE_DEFAULT;
    t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    std::vector<float> zero(width * height, 0.f);
    D3D11_SUBRESOURCE_DATA init{zero.data(), static_cast<UINT>(width * sizeof(float)), 0};
    ID3D11Texture2D * tex{};
    g.device->CreateTexture2D(&t, &init, &tex);
    if(tex)
      {
      g.device->CreateShaderResourceView(tex, nullptr, &g.depth);
      tex->Release();
      }
    }
    // the blue noise, as edworld makes it
    {
    auto const ranks{blue_noise_ranks(64)};
    std::vector<std::uint16_t> texels(ranks.size());
    for(std::size_t i{}; i != ranks.size(); ++i)
      texels[i] = static_cast<std::uint16_t>(ranks[i] * 65535u / (ranks.size() - 1u));
    D3D11_TEXTURE2D_DESC t{};
    t.Width = t.Height = 64;
    t.MipLevels = t.ArraySize = 1;
    t.Format = DXGI_FORMAT_R16_UNORM;
    t.SampleDesc.Count = 1;
    t.Usage = D3D11_USAGE_IMMUTABLE;
    t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA init{texels.data(), 64u * sizeof(std::uint16_t), 0};
    ID3D11Texture2D * tex{};
    g.device->CreateTexture2D(&t, &init, &tex);
    if(tex)
      {
      g.device->CreateShaderResourceView(tex, nullptr, &g.noise);
      tex->Release();
      }
    }
    D3D11_TEXTURE2D_DESC t{};
    t.Width = width;
    t.Height = height;
    t.MipLevels = t.ArraySize = 1;
    t.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    t.SampleDesc.Count = 1;
    t.Usage = D3D11_USAGE_DEFAULT;
    t.BindFlags = D3D11_BIND_RENDER_TARGET;
    g.device->CreateTexture2D(&t, nullptr, &g.target);
    if(g.target)
      g.device->CreateRenderTargetView(g.target, nullptr, &g.rtv);
    t.Usage = D3D11_USAGE_STAGING;
    t.BindFlags = 0;
    t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    g.device->CreateTexture2D(&t, nullptr, &g.staging);
    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_NONE;
    g.device->CreateRasterizerState(&raster, &g.raster);
    D3D11_DEPTH_STENCIL_DESC depth{};
    depth.DepthEnable = FALSE;
    g.device->CreateDepthStencilState(&depth, &g.no_depth);
    return g;
    }

  ///\brief the scene's constants written and the volume's pipeline bound, for a picture view_w x view_h (pixel: 2
  /// when the volume is drawn at half size, as in the game); the target, the viewport and t0 are the caller's
  auto set_scene(gpu_t const & g, scene_t const & s, UINT view_w, UINT view_h, float pixel) -> void
    {
    float const r{s.radius};
    vec_t const eye{s.eye * r};
    vec_t const forward{normalized(s.look * r - eye)};
    // the up of the picture: the planet's y from afar, the local up near the ground (the horizon level)
    bool const near_ground{!s.fixed_up && dot(s.eye, s.eye) < 1.2f * 1.2f};
    vec_t const up_hint{near_ground ? normalized(s.eye)
                                    : std::fabs(forward.y) > 0.95f ? vec_t{0.f, 0.f, 1.f} : vec_t{0.f, 1.f, 0.f}};
    vec_t const right{normalized(cross(up_hint, forward))};
    vec_t const up{cross(forward, right)};
    float const sy{1.f / std::tan(0.5f * s.vertical_fov)};
    float const sx{sy * static_cast<float>(view_h) / static_cast<float>(view_w)};

    // the game's object constants: rows 9..11 the sphere turned (none here), scaled to the radius and placed from the eye
    std::array<float, 13 * 4> object{};
    vec_t const centre{vec_t{0.f, 0.f, 0.f} - eye};
    float const rows[3][4]{{r, 0.f, 0.f, centre.x}, {0.f, r, 0.f, centre.y}, {0.f, 0.f, r, centre.z}};
    for(int i{}; i != 3; ++i)
      for(int k{}; k != 4; ++k)
        object[(9 + i) * 4 + k] = rows[i][k];
    // the frame's: 269..272 the projection (reversed depth, from the eye's axes), 290 the light's way, 292 its colour
    // (a G star), 90 y the exposure, 126 the radius and the game's fade
    std::vector<float> frame(clouds_frame_rows * 4, 0.f);
    float const rx[3]{right.x, right.y, right.z}, ux[3]{up.x, up.y, up.z}, fx[3]{forward.x, forward.y, forward.z};
    for(int i{}; i != 3; ++i)
      {
      frame[(269 + i) * 4 + 0] = sx * rx[i];
      frame[(269 + i) * 4 + 1] = sy * ux[i];
      frame[(269 + i) * 4 + 2] = 0.f;
      frame[(269 + i) * 4 + 3] = fx[i];
      }
    frame[272 * 4 + 2] = 1.f;
    vec_t const sun{normalized(s.sun)};
    frame[290 * 4 + 0] = -sun.x;
    frame[290 * 4 + 1] = -sun.y;
    frame[290 * 4 + 2] = -sun.z;
    frame[292 * 4 + 0] = s.star_rgb.x;
    frame[292 * 4 + 1] = s.star_rgb.y;
    frame[292 * 4 + 2] = s.star_rgb.z;
    frame[90 * 4 + 1] = 0.004f;
    frame[126 * 4 + 0] = r;
    frame[126 * 4 + 2] = s.game_shell_fade;

    settings_t settings{};
    settings.aurora = s.aurora;
    settings.lower_clouds = s.lower;
    settings.clouds_weather = s.weather;
    settings.clouds_cyclones = s.cyclones;
    settings.clouds_opacity = s.opacity;
    settings.clouds_mode = s.mode;
    settings.clouds_steps = s.steps;
    settings.clouds_max_steps = s.max_steps;
    settings.atmosphere_scatter = s.scatter;
    settings.upper_clouds = s.upper;
    settings.haze_strength = s.haze;
    settings.aurora_activity = s.activity;
    settings.aurora_field = s.field;
    clouds_planet_t planet{};
    planet.kind = s.kind;
    planet.radius = r + s.profile_radius_offset;
    planet.kind_weight = 1.f;
    planet.day_s = 30.f * 3600.f;
    planet.day_fade = s.day_fade;
    planet.spin = -1.f;
    planet.light_rg = 480.f / 468.f;
    planet.light_bg = 440.f / 468.f;
    planet.light_g = 468.f;
    planet.utc_s = 1.8e9;
    clouds_frame_t now{};
    now.seconds = s.seconds;
    now.flicker_s = s.seconds;
    now.port_width = static_cast<float>(view_w);
    now.port_height = static_cast<float>(view_h);
    now.scan = s.scan;
    now.scan_weight = s.scan_weight;
    now.game_atmosphere_shell = s.game_shell;
    now.entry = s.entry;
    now.entry_radius = r;
    now.pixel = pixel;
    now.noise_shift = s.noise_phase;
    if(s.snow)
      {
      // on foot, under the clouds: the crystals of the kind, the eye still at its reference
      snow_t const snow{snow_of(s.kind, false)};
      now.snow[0] = snow.under_clouds * snow_most;
      now.snow[1] = snow.clear * snow_most;
      now.snow[2] = snow_fall_speed(1.3, snow.air_density);
      now.snow[9] = snow_parts_all + 4.f;
      }
    std::array<float, clouds_value_count> values{};
    thread_local clouds_solver_cache_t profile_cache{};
    (void)flight_clouds_values(settings, settings, planet, now, values, &profile_cache);

    g.ctx->UpdateSubresource(g.object, 0, nullptr, object.data(), 0, 0);
    g.ctx->UpdateSubresource(g.frame, 0, nullptr, frame.data(), 0, 0);
    g.ctx->UpdateSubresource(g.clouds, 0, nullptr, values.data(), 0, 0);
    g.ctx->RSSetState(g.raster);
    g.ctx->OMSetDepthStencilState(g.no_depth, 0);
    g.ctx->OMSetBlendState(nullptr, nullptr, 0xffffffffu);
    UINT const stride{12u}, offset{0u};
    g.ctx->IASetVertexBuffers(0, 1, &g.vb, &stride, &offset);
    g.ctx->IASetIndexBuffer(g.ib, DXGI_FORMAT_R32_UINT, 0);
    g.ctx->IASetInputLayout(g.layout);
    g.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g.ctx->VSSetShader(g.vs, nullptr, 0);
    g.ctx->PSSetShader(g.ps, nullptr, 0);
    ID3D11Buffer * const buffers[2]{g.object, g.frame};
    g.ctx->VSSetConstantBuffers(0, 2, buffers);
    g.ctx->PSSetConstantBuffers(0, 2, buffers);
    g.ctx->VSSetConstantBuffers(4, 1, &g.clouds);
    g.ctx->PSSetConstantBuffers(4, 1, &g.clouds);
    g.ctx->PSSetShaderResources(2, 1, &g.noise);
    }

  ///\brief the scene drawn: premultiplied colour and cover, width x height x 4 floats
  auto draw(gpu_t const & g, scene_t const & s) -> std::vector<float>
    {
    set_scene(g, s, width, height, 1.f);
    float const clear[4]{};
    g.ctx->ClearRenderTargetView(g.rtv, clear);
    g.ctx->OMSetRenderTargets(1, &g.rtv, nullptr);
    D3D11_VIEWPORT const port{0.f, 0.f, static_cast<float>(width), static_cast<float>(height), 0.f, 1.f};
    g.ctx->RSSetViewports(1, &port);
    g.ctx->PSSetShaderResources(0, 1, &g.depth);
    g.ctx->DrawIndexed(g.index_count, 0, 0);
    g.ctx->CopyResource(g.staging, g.target);
    std::vector<float> out(width * height * 4u, 0.f);
    D3D11_MAPPED_SUBRESOURCE m{};
    if(SUCCEEDED(g.ctx->Map(g.staging, 0, D3D11_MAP_READ, 0, &m)))
      {
      for(UINT y{}; y != height; ++y)
        std::memcpy(out.data() + y * width * 4u, static_cast<std::uint8_t const *>(m.pData) + y * m.RowPitch, width * 16u);
      g.ctx->Unmap(g.staging, 0);
      }
    return out;
    }

  struct measure_t
    {
    bool finite{true};
    double cover{};  ///< the mean cover
    double light{};  ///< the mean of r + g + b
    };

  auto measure(std::vector<float> const & p) -> measure_t
    {
    measure_t m{};
    for(std::size_t i{}; i != p.size(); i += 4u)
      {
      for(std::size_t k{}; k != 4u; ++k)
        if(not std::isfinite(p[i + k]))
          m.finite = false;
      m.cover += p[i + 3];
      m.light += p[i] + p[i + 1] + p[i + 2];
      }
    double const n{static_cast<double>(p.size() / 4u)};
    m.cover /= n;
    m.light /= n;
    return m;
    }

  auto mean_difference(std::vector<float> const & a, std::vector<float> const & b) -> double
    {
    double sum{};
    for(std::size_t i{}; i != a.size(); ++i)
      sum += std::fabs(a[i] - b[i]);
    return sum / static_cast<double>(a.size());
    }

  ///\brief the picture as 8 bits a channel over black (premultiplied), the colour brought up so it is seen
  auto to_rgb8(std::vector<float> const & p, float show) -> std::vector<std::uint8_t>
    {
    std::vector<std::uint8_t> out(width * height * 3u);
    for(std::size_t i{}, o{}; i != p.size(); i += 4u, o += 3u)
      for(std::size_t k{}; k != 3u; ++k)
        {
        float const v{std::sqrt(std::max(p[i + k] * show, 0.f))};  // a gamma of 2
        out[o + k] = static_cast<std::uint8_t>(std::lround(std::min(v, 1.f) * 255.f));
        }
    return out;
    }

  auto wic() -> IWICImagingFactory *
    {
    static IWICImagingFactory * factory{[]
                                          {
                                            IWICImagingFactory * f{};
                                            CoInitializeEx(nullptr, COINIT_MULTITHREADED);
                                            CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                                             IID_PPV_ARGS(&f));
                                            return f;
                                          }()};
    return factory;
    }

  auto write_png(std::wstring const & path, std::vector<std::uint8_t> const & rgb) -> bool
    {
    IWICImagingFactory * const f{wic()};
    if(not f)
      return false;
    IWICStream * stream{};
    IWICBitmapEncoder * encoder{};
    IWICBitmapFrameEncode * frame{};
    bool ok{SUCCEEDED(f->CreateStream(&stream)) and SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE))
            and SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder))
            and SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache))
            and SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) and SUCCEEDED(frame->Initialize(nullptr))
            and SUCCEEDED(frame->SetSize(width, height))};
    // PNG's encoder takes blue first
    WICPixelFormatGUID format{GUID_WICPixelFormat24bppBGR};
    ok = ok and SUCCEEDED(frame->SetPixelFormat(&format)) and IsEqualGUID(format, GUID_WICPixelFormat24bppBGR);
    std::vector<std::uint8_t> row_major{rgb};
    for(std::size_t i{}; i + 2u < row_major.size(); i += 3u)
      std::swap(row_major[i], row_major[i + 2u]);
    ok = ok and SUCCEEDED(frame->WritePixels(height, width * 3u, static_cast<UINT>(row_major.size()), row_major.data()))
         and SUCCEEDED(frame->Commit()) and SUCCEEDED(encoder->Commit());
    for(IUnknown * u: std::initializer_list<IUnknown *>{frame, encoder, stream})
      if(u)
        u->Release();
    return ok;
    }

  auto read_png(std::wstring const & path, std::vector<std::uint8_t> & rgb) -> bool
    {
    IWICImagingFactory * const f{wic()};
    if(not f)
      return false;
    IWICBitmapDecoder * decoder{};
    IWICBitmapFrameDecode * frame{};
    IWICFormatConverter * converter{};
    UINT w{}, h{};
    bool ok{SUCCEEDED(f->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder))
            and SUCCEEDED(decoder->GetFrame(0, &frame)) and SUCCEEDED(frame->GetSize(&w, &h)) and w == width and h == height
            and SUCCEEDED(f->CreateFormatConverter(&converter))
            and SUCCEEDED(converter->Initialize(frame, GUID_WICPixelFormat24bppBGR, WICBitmapDitherTypeNone, nullptr, 0.,
                                                WICBitmapPaletteTypeCustom))};
    rgb.assign(width * height * 3u, 0u);
    ok = ok and SUCCEEDED(converter->CopyPixels(nullptr, width * 3u, static_cast<UINT>(rgb.size()), rgb.data()));
    for(std::size_t i{}; i + 2u < rgb.size(); i += 3u)
      std::swap(rgb[i], rgb[i + 2u]);
    for(IUnknown * u: std::initializer_list<IUnknown *>{converter, frame, decoder})
      if(u)
        u->Release();
    return ok;
    }


  ///\brief the time on the graphics card of the clouds as the game's draw does them (hooks.cc draw_volume): the copy
  /// of the picture's depth, the volume at half size into a cleared target, then laid over the picture full size; the
  /// median over `frames` after a few unmeasured, in ms, and the volume pass's pixels (millions), as `clouds gpu 5s`
  struct bench_t
    {
    double median_ms{}, min_ms{}, mean_ms{}, p95_ms{}, p99_ms{}, cpu_ms{}, cpu_p95_ms{}, cpu_p99_ms{}, megapixels{};
    std::size_t samples{}, mod_bytes{};
    };

  auto bench(gpu_t const & g, scene_t const & s, UINT full_w, UINT full_h, int frames, bool enabled = true) -> bench_t
    {
    bench_t result{};
    UINT const half_w{full_w / 2u}, half_h{full_h / 2u};
    auto const texture{[&](UINT w, UINT h, DXGI_FORMAT f, UINT bind) -> ID3D11Texture2D *
                         {
                           D3D11_TEXTURE2D_DESC d{};
                           d.Width = w;
                           d.Height = h;
                           d.MipLevels = d.ArraySize = 1;
                           d.Format = f;
                           d.SampleDesc.Count = 1;
                           d.BindFlags = bind;
                           ID3D11Texture2D * tex{};
                           g.device->CreateTexture2D(&d, nullptr, &tex);
                           return tex;
                         }};
    // the picture's depth: nothing in front (reversed depth, 0 = far), as the render test's
    ID3D11Texture2D * depth_src{};
    {
    D3D11_TEXTURE2D_DESC d{};
    d.Width = full_w;
    d.Height = full_h;
    d.MipLevels = d.ArraySize = 1;
    d.Format = DXGI_FORMAT_R32_FLOAT;
    d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    std::vector<float> zero(static_cast<std::size_t>(full_w) * full_h, 0.f);
    D3D11_SUBRESOURCE_DATA init{zero.data(), static_cast<UINT>(full_w * sizeof(float)), 0};
    g.device->CreateTexture2D(&d, &init, &depth_src);
    }
    ID3D11Texture2D * const depth_copy{texture(full_w, full_h, DXGI_FORMAT_R32_FLOAT, D3D11_BIND_SHADER_RESOURCE)};
    ID3D11Texture2D * const half{texture(half_w, half_h, DXGI_FORMAT_R16G16B16A16_FLOAT, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE)};
    ID3D11Texture2D * const full{texture(full_w, full_h, DXGI_FORMAT_R16G16B16A16_FLOAT, D3D11_BIND_RENDER_TARGET)};
    ID3D11ShaderResourceView * depth_view{};
    ID3D11ShaderResourceView * half_view{};
    ID3D11RenderTargetView * half_rtv{};
    ID3D11RenderTargetView * full_rtv{};
    ID3D11VertexShader * up_vs{};
    ID3D11PixelShader * up_ps{};
    ID3D11BlendState * over{};
    if(depth_copy)
      g.device->CreateShaderResourceView(depth_copy, nullptr, &depth_view);
    if(half)
      {
      g.device->CreateShaderResourceView(half, nullptr, &half_view);
      g.device->CreateRenderTargetView(half, nullptr, &half_rtv);
      }
    if(full)
      g.device->CreateRenderTargetView(full, nullptr, &full_rtv);
    g.device->CreateVertexShader(g_clouds_up_vs, sizeof g_clouds_up_vs, nullptr, &up_vs);
    g.device->CreatePixelShader(g_clouds_up_ps, sizeof g_clouds_up_ps, nullptr, &up_ps);
    D3D11_BLEND_DESC blend{};
    blend.RenderTarget[0].BlendEnable = TRUE;
    blend.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    blend.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blend.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
    blend.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    blend.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    g.device->CreateBlendState(&blend, &over);
    ID3D11Query * disjoint{};
    ID3D11Query * begin{};
    ID3D11Query * end{};
    ID3D11Query * stats{};
    D3D11_QUERY_DESC q{};
    q.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
    g.device->CreateQuery(&q, &disjoint);
    q.Query = D3D11_QUERY_TIMESTAMP;
    g.device->CreateQuery(&q, &begin);
    g.device->CreateQuery(&q, &end);
    q.Query = D3D11_QUERY_PIPELINE_STATISTICS;
    g.device->CreateQuery(&q, &stats);
    bool const ready{depth_src and depth_view and half_rtv and half_view and full_rtv and up_vs and up_ps and over and disjoint and begin
                     and end and stats};
    using clock = std::chrono::steady_clock;
    auto ready_query = [&](ID3D11Query * query, void * data, UINT size, clock::time_point deadline) {
      HRESULT hr{};
      do
        {
        hr = g.ctx->GetData(query, data, size, D3D11_ASYNC_GETDATA_DONOTFLUSH);
        if(hr != S_FALSE)
          return hr == S_OK;
        Sleep(0);
        } while(clock::now() < deadline);
      return false;
      };
    std::vector<double> times, cpu_times;
    times.reserve(frames);
    cpu_times.reserve(frames);
    result.mod_bytes = enabled ? static_cast<std::size_t>(full_w) * full_h * 4u +
                                 static_cast<std::size_t>(half_w) * half_h * 8u : 0u;
    for(int i{}; ready and i != frames + 10; ++i)
      {
      auto const submit_begin = clock::now();
      g.ctx->Begin(disjoint);
      g.ctx->End(begin);
      if(enabled)
        {
        // the volume: the depth copied, the half target cleared and marched into
        g.ctx->CopyResource(depth_copy, depth_src);
        float const clear[4]{};
        g.ctx->ClearRenderTargetView(half_rtv, clear);
        set_scene(g, s, full_w, full_h, 2.f);
        g.ctx->OMSetRenderTargets(1, &half_rtv, nullptr);
        D3D11_VIEWPORT const half_port{0.f, 0.f, static_cast<float>(half_w), static_cast<float>(half_h), 0.f, 1.f};
        g.ctx->RSSetViewports(1, &half_port);
        g.ctx->PSSetShaderResources(0, 1, &depth_view);
        g.ctx->Begin(stats);
        g.ctx->DrawIndexed(g.index_count, 0, 0);
        g.ctx->End(stats);
        // then over the picture: one triangle from the vertex's number
        g.ctx->OMSetRenderTargets(1, &full_rtv, nullptr);
        D3D11_VIEWPORT const full_port{0.f, 0.f, static_cast<float>(full_w), static_cast<float>(full_h), 0.f, 1.f};
        g.ctx->RSSetViewports(1, &full_port);
        g.ctx->IASetInputLayout(nullptr);
        g.ctx->VSSetShader(up_vs, nullptr, 0);
        g.ctx->PSSetShader(up_ps, nullptr, 0);
        g.ctx->PSSetShaderResources(1, 1, &half_view);
        g.ctx->OMSetBlendState(over, nullptr, 0xffffffffu);
        g.ctx->Draw(3, 0);
        ID3D11ShaderResourceView * const none[2]{};
        g.ctx->PSSetShaderResources(0, 2, none);
        }
      g.ctx->End(end);
      g.ctx->End(disjoint);
      auto const submit_end = clock::now();
      // Flush once for this deliberately serialized microbenchmark. The
      // measured CPU span excludes the flush and all waits.
      g.ctx->Flush();
      auto const deadline = clock::now() + std::chrono::seconds(5);
      D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj{};
      UINT64 a{}, b{};
      D3D11_QUERY_DATA_PIPELINE_STATISTICS ps{};
      if(!ready_query(disjoint, &dj, sizeof dj, deadline) ||
         !ready_query(begin, &a, sizeof a, deadline) || !ready_query(end, &b, sizeof b, deadline) ||
         (enabled && !ready_query(stats, &ps, sizeof ps, deadline)))
        {
        std::puts("FAIL: GPU query timed out or the device was removed");
        ++failures;
        break;
        }
      if(i >= 10 and not dj.Disjoint and dj.Frequency and b >= a)
        {
        times.push_back(static_cast<double>(b - a) * 1000. / static_cast<double>(dj.Frequency));
        cpu_times.push_back(std::chrono::duration<double, std::milli>(submit_end - submit_begin).count());
        result.megapixels = static_cast<double>(ps.PSInvocations) / 1e6;
        }
      }
    if(not times.empty())
      {
      std::sort(times.begin(), times.end());
      result.median_ms = times[times.size() / 2u];
      result.min_ms = times.front();
      result.samples = times.size();
      result.mean_ms = std::accumulate(times.begin(), times.end(), 0.) / times.size();
      auto percentile = [](std::vector<double> const & sorted, double p) {
        return sorted[static_cast<std::size_t>(std::ceil(p * sorted.size())) - 1u];
        };
      result.p95_ms = percentile(times, 0.95);
      result.p99_ms = percentile(times, 0.99);
      std::sort(cpu_times.begin(), cpu_times.end());
      result.cpu_ms = std::accumulate(cpu_times.begin(), cpu_times.end(), 0.) / cpu_times.size();
      result.cpu_p95_ms = percentile(cpu_times, 0.95);
      result.cpu_p99_ms = percentile(cpu_times, 0.99);
      }
    for(IUnknown * u: std::initializer_list<IUnknown *>{stats, end, begin, disjoint, over, up_ps, up_vs, full_rtv, half_rtv, half_view,
                                                         depth_view, full, half, depth_copy, depth_src})
      if(u)
        u->Release();
    return result;
    }

  auto widen(std::string const & s) -> std::wstring { return std::wstring(s.begin(), s.end()); }
  }  // namespace

auto main(int argc, char ** argv) -> int
  {
  std::vector<std::string> plain;
  bool update{};
  std::string shaders, comparison_shaders;
  UINT bench_w{}, bench_h{};
  for(int i{1}; i < argc; ++i)
    {
    std::string const a{argv[i]};
    if(a == "--update")
      update = true;
    else if(a == "--shaders" and i + 1 < argc)
      shaders = argv[++i];
    else if(a == "--compare-shaders" and i + 1 < argc)
      comparison_shaders = argv[++i];
    else if(a == "--size" and i + 2 < argc)
      {
      width = static_cast<UINT>(std::atoi(argv[++i]));
      height = static_cast<UINT>(std::atoi(argv[++i]));
      if(width < 160u || height < 80u || width > 1920u || height > 1080u)
        return 2;
      }
    else if(a == "--bench" and i + 2 < argc)
      {
      bench_w = static_cast<UINT>(std::atoi(argv[++i]));
      bench_h = static_cast<UINT>(std::atoi(argv[++i]));
      }
    else
      plain.push_back(a);
    }
  if(plain.empty())
    {
    std::printf("usage: render_test.exe <out dir> [<reference dir>] [--update] [--shaders <dir>] [--size <w> <h>]\n");
    return 2;
    }
  std::string const out_dir{plain[0]};
  std::string const reference_dir{plain.size() > 1u ? plain[1] : ""};
  CreateDirectoryA(out_dir.c_str(), nullptr);
  gpu_t const g{make_gpu(shaders)};
  check(g.device and g.vs and g.ps and g.layout and g.rtv and g.staging and g.depth and g.noise and g.frame and g.object and g.clouds and g.vb and g.ib and g.raster and g.no_depth, "render: the device, the shaders and the targets made");
  if(failures)
    return 1;

  if(bench_w and bench_h)
    {
    scene_t hip{.name="hip", .kind=atmosphere_kind_e::carbon_dioxide, .radius=1079012.625f,
                .eye={1.0001f,0.f,0.f}, .look={1.28f,0.f,1.f}, .sun={0.75f,0.2f,0.6f}, .aurora=false,
                .scan={1079012.625,181.729492,1.246973,3026.60083,true}, .scatter=0.45f};
    if(plain.size()>1u && plain[1]=="constants")
      {
      settings_t settings{};
      clouds_planet_t const planet{.kind=atmosphere_kind_e::water, .radius=4728825.f, .kind_weight=1.f,
                                   .day_s=108000.f, .day_fade=1.f};
      clouds_frame_t frame{};
      frame.scan=parse_planet_scan(
        R"({"event":"Scan","BodyName":"Nandhis","Radius":4728825,"SurfaceTemperature":305,"SurfaceGravity":4.29,"SurfacePressure":6058,"AtmosphereComposition":[{"Name":"Argon","Percent":92},{"Name":"Water","Percent":8}]})",
        "Nandhis", planet.radius);
      frame.scan_weight=1.f;
      clouds_solver_cache_t cache{};
      std::array<float, clouds_value_count> direct{}, memoized{};
      constexpr int iterations=200000;
      using clock=std::chrono::steady_clock;
      for(bool use_cache : {false,true,false,true})
        {
        double clock_checksum=0.;
        auto const start=clock::now();
        for(int i=0; i<iterations; ++i)
          {
          auto next=planet;
          frame.seconds=i*0.016f;
          flight_clouds_values(settings,settings,next,frame,memoized,use_cache ? &cache : nullptr);
          clock_checksum+=memoized[15] + memoized[136] + memoized[84];
          }
        auto const elapsed=std::chrono::duration<double,std::micro>(clock::now()-start).count();
        std::printf("cloud constants %s: %.3f us, checksum %.4f\n",use_cache ? "cached" : "direct",elapsed/iterations,clock_checksum);
        }
      auto next=planet;
      flight_clouds_values(settings,settings,next,frame,direct);
      check(direct==memoized,"cached and direct cloud constants match");
      // Change pressure and rotation to make both entries miss the cache.
      frame.scan.pressure *= 2.;
      next=planet;
      next.spin=1.f;
      flight_clouds_values(settings,settings,next,frame,direct);
      next=planet;
      next.spin=1.f;
      flight_clouds_values(settings,settings,next,frame,memoized,&cache);
      check(direct==memoized,"planet cache follows pressure and spin changes");
      return failures ? 1 : 0;
      }
    if(plain.size()>1u && plain[1]=="suite")
      {
      auto orbit = hip;
      orbit.name="orbit";
      orbit.eye={2.f,0.3f,0.2f};
      orbit.look={0.f,0.f,0.f};
      auto space=orbit;
      space.name="space";
      space.look={2.f,0.3f,1.f};
      auto descent=hip;
      descent.name="descent";
      descent.eye={1.16f,0.f,0.f};
      descent.look={0.75f,0.f,1.f};
      auto dense=hip;
      dense.name="dense";
      dense.kind=atmosphere_kind_e::water;
      dense.radius=5110670.5f;
      dense.scan={};
      dense.eye={1.03f,0.f,0.f};
      dense.look={1.01f,0.10f,0.8f};
      dense.weather=1.6f;
      dense.opacity=1.f;
      auto dusk=hip;
      dusk.name="dusk";
      dusk.sun={0.10f,0.f,1.f};
      auto snow=hip;
      snow.name="snow";
      snow.kind=atmosphere_kind_e::ammonia;
      snow.snow=true;
      snow.scan={};
      auto night=orbit;
      night.name="night-aurora";
      night.eye={-1.7f,1.0f,0.2f};
      night.look={0.f,0.2f,0.f};
      night.aurora=true;
      night.activity=7.f;
      night.field=1.f;
      auto clouds=hip;
      clouds.name="lower-clouds";
      clouds.upper=0.f;
      clouds.scatter=0.f;
      auto upper=hip;
      upper.name="cloud-decks";
      upper.scatter=0.f;
      auto air=hip;
      air.name="atmosphere";
      air.opacity=0.f;
      air.upper=0.f;
      auto haze=air;
      haze.name="aerosol-haze";
      haze.kind=atmosphere_kind_e::silicate_vapour;
      haze.scan={};
      haze.haze=2.f;
      auto disabled=hip;
      disabled.name="disabled";
      auto low=hip;
      low.name="surface-low";
      low.mode=2u;
      low.steps=20.f;
      low.max_steps=48.f;
      auto medium=hip;
      medium.name="surface-medium";
      medium.steps=24.f;
      medium.max_steps=72.f;
      auto ultra=hip;
      ultra.name="surface-ultra";
      ultra.steps=40.f;
      ultra.max_steps=128.f;
      auto aurora=night;
      aurora.name="aurora-only";
      aurora.opacity=0.f;
      aurora.upper=0.f;
      aurora.scatter=0.f;
      auto crystals=snow;
      crystals.name="snow-only";
      crystals.opacity=0.f;
      crystals.upper=0.f;
      crystals.scatter=0.f;
      hip.name="surface";
      auto baseline = g;
      bool const paired = !comparison_shaders.empty();
      if(paired)
        {
        baseline.vs = nullptr;
        baseline.ps = nullptr;
        auto const vs = read_file(comparison_shaders + "\\clouds3d_vs.cso");
        auto const ps = read_file(comparison_shaders + "\\clouds3d_ps.cso");
        if(vs.empty() || ps.empty() ||
           FAILED(g.device->CreateVertexShader(vs.data(), vs.size(), nullptr, &baseline.vs)) ||
           FAILED(g.device->CreatePixelShader(ps.data(), ps.size(), nullptr, &baseline.ps)))
          {
          if(baseline.vs) baseline.vs->Release();
          if(baseline.ps) baseline.ps->Release();
          return 1;
          }
        }
      std::puts("variant,scene,width,height,samples,gpu_mean_ms,gpu_p50_ms,gpu_p95_ms,gpu_p99_ms,cpu_submit_mean_ms,cpu_submit_p95_ms,cpu_submit_p99_ms,mod_texture_bytes");
      auto run = [&](gpu_t const & renderer, char const * label, scene_t const & scene) {
        auto const b = bench(renderer,scene,bench_w,bench_h,120,scene.name!="disabled");
        std::printf("%s,%s,%u,%u,%zu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%zu\n",
                    label,scene.name.c_str(),bench_w,bench_h,b.samples,b.mean_ms,b.median_ms,b.p95_ms,b.p99_ms,
                    b.cpu_ms,b.cpu_p95_ms,b.cpu_p99_ms,b.mod_bytes);
        std::fflush(stdout);
        if(b.samples < 100) ++failures;
        };
      unsigned number{};
      for(auto const & scene : {disabled,space,orbit,descent,dense,hip,hyades_horizon(100.f),clouds,upper,air,haze,dusk,night,snow,aurora,crystals})
        {
        bool const baseline_first = paired && (++number % 2u != 0u);
        if(baseline_first) run(baseline,"before",scene);
        run(g,"after",scene);
        if(paired && !baseline_first) run(baseline,"before",scene);
        }
      for(auto const & profile : {low,medium,ultra})
        run(g,"after",profile);
      if(paired)
        {
        baseline.ps->Release();
        baseline.vs->Release();
        }
      PROCESS_MEMORY_COUNTERS memory{};
      if(K32GetProcessMemoryInfo(GetCurrentProcess(), &memory, sizeof memory))
        std::printf("peak_test_process_working_set_bytes=%zu\n", memory.PeakWorkingSetSize);
      return failures ? 1 : 0;
      }
    auto const result{bench(g,hip,bench_w,bench_h,60)};
    std::printf("HIP test: %ux%u median %.3f ms\n",bench_w,bench_h,result.median_ms);
    if(plain.size()>1u && plain[1]=="hip")
      {
      hip.scatter=0.f;
      auto const clouds_only{bench(g,hip,bench_w,bench_h,60)};
      hip.opacity=0.f;
      hip.upper=0.f;
      hip.scatter=0.45f;
      auto const atmosphere_only{bench(g,hip,bench_w,bench_h,60)};
      std::printf("HIP clouds only %.3f ms, atmosphere only %.3f ms\n",
                  clouds_only.median_ms, atmosphere_only.median_ms);
      return result.median_ms > 0. && atmosphere_only.median_ms > 0. ? 0 : 1;
      }
    // tools/bench.sh: the scenes of the two planets the game's numbers are taken at (Sjona's, 2026-11-18), by day from
    // orbit, by night (the aurora at K 7), inside the layer by day; the game's picture's size
    struct planet_t
      {
      char const * name;
      atmosphere_kind_e kind;
      float radius;
      };
    IDXGIDevice * dxgi{};
    IDXGIAdapter * adapter{};
    DXGI_ADAPTER_DESC desc{};
    if(SUCCEEDED(g.device->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void **>(&dxgi))) and dxgi
       and SUCCEEDED(dxgi->GetAdapter(&adapter)) and adapter)
      adapter->GetDesc(&desc);
    std::printf("bench gpu: card %ls (vendor %04X device %04X)\n", desc.Description, desc.VendorId, desc.DeviceId);
    if(adapter)
      adapter->Release();
    if(dxgi)
      dxgi->Release();
    planet_t const planets[]{{"IY-B_c16-6_1_co2", atmosphere_kind_e::carbon_dioxide, 3687046.f},
                             {"PW-D_b32-6_2_argon", atmosphere_kind_e::argon, 2329626.f}};
    for(planet_t const & p: planets)
      {
      atmosphere_clouds_t const c{atmosphere_clouds(p.kind, 1.f)};
      float const inside_h{1.f + 0.5f * (c.bottom + c.top)};
      // inside the aurora (the game's 2026-11-18 scene): by night at 63 degrees, where the oval lies at K 7, halfway up
      // its curtains (the layer towering on a planet with storms), looking along the ground towards the pole
      aurora_height_t const band{aurora_height(p.kind, p.radius, 2.f)};
      float const up{1.f + 0.5f * (band.floor + band.ceiling)};
      float const lat{63.f * 0.017453293f};
      vec_t const in_aurora{-std::cos(lat) * up, std::sin(lat) * up, 0.f};
      vec_t const ahead{-std::cos(lat) * up + 0.3f * std::sin(lat), std::sin(lat) * up + 0.3f * std::cos(lat), 0.f};
      scene_t const scenes[]{
        {.name = "orbit_day_2R", .kind = p.kind, .radius = p.radius, .eye = {2.f, 0.3f, 0.2f}, .look = {0.f, 0.f, 0.f}, .activity = 7.f},
        {.name = "orbit_night_2R_k7", .kind = p.kind, .radius = p.radius, .eye = {-1.7f, 1.0f, 0.2f}, .look = {0.f, 0.2f, 0.f}, .activity = 7.f},
        {.name = "inside_day", .kind = p.kind, .radius = p.radius, .eye = {inside_h, 0.f, 0.f}, .look = {inside_h, 0.05f, 0.3f}, .activity = 7.f},
        {.name = "orbit_day_2R_no_aurora", .kind = p.kind, .radius = p.radius, .eye = {2.f, 0.3f, 0.2f}, .look = {0.f, 0.f, 0.f}, .aurora = false},
        {.name = "orbit_night_2R_no_aurora", .kind = p.kind, .radius = p.radius, .eye = {-1.7f, 1.0f, 0.2f}, .look = {0.f, 0.2f, 0.f}, .aurora = false},
        {.name = "inside_aurora_k7", .kind = p.kind, .radius = p.radius, .eye = in_aurora, .look = ahead, .activity = 7.f, .field = 1.f},
        {.name = "inside_aurora_no_aurora", .kind = p.kind, .radius = p.radius, .eye = in_aurora, .look = ahead, .aurora = false},
      };
      for(scene_t const & s: scenes)
        {
        bench_t const b{bench(g, s, bench_w, bench_h, 100)};
        std::printf("bench gpu: %s %s %ux%u: median %.3f ms, min %.3f ms, %.2f M pixels in the volume pass\n", p.name, s.name.c_str(),
                    bench_w, bench_h, b.median_ms, b.min_ms, b.megapixels);
        }
      }
    return 0;
    }

  struct kind_t
    {
    atmosphere_kind_e kind;
    char const * name;
    bool snow;
    };
  kind_t const kinds[]{
    {atmosphere_kind_e::neon, "neon", false},
    {atmosphere_kind_e::ammonia, "ammonia", true},
    {atmosphere_kind_e::carbon_dioxide, "co2", false},
    {atmosphere_kind_e::argon, "argon", false},
    {atmosphere_kind_e::methane, "methane", true},
    {atmosphere_kind_e::water, "water", false},
  };
  int pictures{}, compared{}, differed{};
  auto const picture{[&](scene_t const & s, std::vector<float> const & p)
                       {
                         std::vector<std::uint8_t> const rgb{to_rgb8(p, s.show)};
                         std::string const file{s.name + ".png"};
                         if(not write_png(widen(out_dir + "\\" + file), rgb))
                           {
                           std::printf("FAIL: render: %s not written\n", file.c_str());
                           ++failures;
                           }
                         ++pictures;
                         if(reference_dir.empty())
                           return;
                         if(update)
                           {
                           write_png(widen(reference_dir + "\\" + file), rgb);
                           return;
                           }
                         std::vector<std::uint8_t> ref;
                         if(not read_png(widen(reference_dir + "\\" + file), ref))
                           {
                           std::printf("note: no reference %s\n", file.c_str());
                           return;
                           }
                         // the driver may round a little differently: a mean under 1.5 of 255 and few pixels off by more than 24
                         double sum{};
                         std::size_t off{};
                         for(std::size_t i{}; i != rgb.size(); ++i)
                           {
                           int const d{std::abs(int{rgb[i]} - int{ref[i]})};
                           sum += d;
                           if(d > 24)
                             ++off;
                           }
                         double const mean{sum / static_cast<double>(rgb.size())};
                         double const share{static_cast<double>(off) / static_cast<double>(rgb.size())};
                         ++compared;
                         bool const same{mean < 1.5 and share < 0.005};
                         if(not same)
                           ++differed;
                         std::printf("%s: render: %s like its reference (mean difference %.2f, %.2f%% of channels off by more than 24)\n",
                                     same ? "ok  " : "FAIL", file.c_str(), mean, share * 100.);
                         if(not same)
                           ++failures;
                       }};

  auto isolated = hyades_horizon(500.f);
  isolated.scatter = 0.f;
  isolated.weather = 0.f;
  isolated.lower = false;
  auto const cirrus = measure(draw(g, isolated));
  isolated.upper = 0.f;
  auto const neither = measure(draw(g, isolated));
  isolated.lower = true;
  auto const lower = measure(draw(g, isolated));
  std::printf("Menu layers: cirrus %.6f, lower %.6f, both off %.6f RGB / %.6f alpha\n",
              cirrus.light, lower.light, neither.light, neither.cover);
  check(cirrus.finite && cirrus.light > 1e-5 && neither.light == 0. && neither.cover == 0. && lower.light > 1e-5,
        "menu: each cloud layer can render without the other on D3D11");
  // The repeated on/off draw finishes with exactly the same bindings and
  // the same COM reference counts as the warm draw.
  auto refs = [](IUnknown * object) {
    object->AddRef();
    return object->Release();
    };
  auto const refs_before = std::array{refs(g.rtv), refs(g.depth), refs(g.clouds), refs(g.noise), refs(g.ps)};
  for(unsigned i{}; i < 32u; ++i)
    {
    isolated.lower = (i % 2u) == 1u;
    isolated.upper = isolated.lower ? 0.f : 1.f;
    (void)draw(g, isolated);
    }
  check(refs_before == std::array{refs(g.rtv), refs(g.depth), refs(g.clouds), refs(g.noise), refs(g.ps)},
        "menu: 32 D3D11 layer switches keep resource reference counts stable");

  // Isolate the two decks at the geometric tangent. A clear sample below
  // the datum must not behave like an opaque scene hit in the foreground.
  auto moon = hyades_horizon(0.f);
  std::printf("Hyades deck %.0f..%.0f cirrus %.0f m\n",moon.scan.cloud_base_m,moon.scan.cloud_top_m,moon.scan.cirrus_base_m);
  moon.scatter=0.f;
  moon.weather=0.f;
  for(float upper : {0.f,1.f})
    {
    moon.upper=upper;
    moon.name=upper>0.f ? "hyades_both" : "hyades_lower";
    auto const layer=draw(g,moon);
    picture(moon,layer);
    auto row_alpha = [&](UINT y) {
      double sum{};
      for(UINT x=0;x<width;++x)
        sum+=layer[4u*(y*width+x)+3u];
      return sum/width;
      };
    UINT const mid=height/2;
    std::printf("Hyades upper %.0f alpha %.6f %.6f %.6f %.6f %.6f %.6f\n",upper,
                row_alpha(mid-height/5),row_alpha(mid-height/12),row_alpha(mid-1),row_alpha(mid),
                row_alpha(mid+height/16),row_alpha(mid+height/7));
    check(measure(layer).finite && row_alpha(mid)>0.0001 &&
          std::abs(row_alpha(mid-1)-row_alpha(mid))<0.03,
          "clouds remain continuous across the nominal tangent in clear depth");
    }
  // A low ridge crosses the otherwise empty strip below the reference
  // tangent. Isolate cloud alpha so daylight haze cannot hide a failure.
  ID3D11Resource * ridge_depth{};
  g.depth->GetResource(&ridge_depth);
  std::vector<float> ridge(width*height,0.f);
  UINT const ridge_y=height/2 + height/12;
  for(UINT y=0;y<height;++y)
    for(UINT x=0;x<width;++x)
      {
      if(y>=ridge_y) ridge[y*width+x]=1.f/18000.f;
      if(x<width/8) ridge[y*width+x]=1.f/3.f;
      }
  g.ctx->UpdateSubresource(ridge_depth,0,nullptr,ridge.data(),width*sizeof(float),0);
  auto const occluded=draw(g,moon);
  double gap_alpha{}, blocked_alpha{};
  float max_alpha{};
  for(UINT y=0;y<height;++y)
    for(UINT x=0;x<width;++x)
      {
      float const alpha=occluded[4u*(y*width+x)+3u];
      if(y>=ridge_y || x<width/8) blocked_alpha+=std::abs(alpha);
      else if(y>=height/2)
        {
        gap_alpha+=alpha;
        max_alpha=std::max(max_alpha,alpha);
        }
      }
  gap_alpha/=double((ridge_y-height/2)*(width-width/8));
  std::printf("Hyades gap mean %.6f peak %.6f, blocked %.6f\n",gap_alpha,max_alpha,blocked_alpha);
  check(measure(occluded).finite && gap_alpha>0.001 && max_alpha<0.6f && blocked_alpha==0.,
        "cloud detail continues to the ridge without an opaque band or cockpit leakage");
  std::fill(ridge.begin(),ridge.end(),0.f);
  g.ctx->UpdateSubresource(ridge_depth,0,nullptr,ridge.data(),width*sizeof(float),0);
  ridge_depth->Release();

  std::vector<float> prior_limb;
  double limb_step{};
  bool limb_finite=true;
  for(unsigned i=0;i<64u;++i)
    {
    float const u=1.f-static_cast<float>(i)/63.f;
    auto view=hyades_horizon(12000.f*u*u);
    view.sun={0.025f,0.16f,1.f};
    auto frame=draw(g,view);
    limb_finite &= measure(frame).finite;
    if(i>0u) limb_step=std::max(limb_step,mean_difference(frame,prior_limb));
    prior_limb=std::move(frame);
    }
  std::printf("Hyades dawn descent: peak RGBA step %.6f\n",limb_step);
  check(limb_finite && limb_step<0.04,"dawn descent follows the curved horizon continuously");
  for(float altitude : {0.f,500.f,3000.f,12000.f})
    for(bool dawn : {false,true})
      {
      auto view=hyades_horizon(altitude);
      if(dawn) view.sun={0.025f,0.16f,1.f};
      view.name=std::string{"hyades_"}+(dawn ? "dawn_" : "day_")+std::to_string(int(altitude));
      auto const image=draw(g,view);
      picture(view,image);
      check(measure(image).finite,"Hyades grazing view stays finite");
      }

  // The same ordinary deck and camera with the star on opposite sides.
  // Disable the upper deck and aurora to isolate the lower layer.
  scene_t side_light{.name="cloud_light_left", .kind=atmosphere_kind_e::carbon_dioxide,
                     .radius=1079012.625f, .eye={1.04f,0.f,0.f}, .look={0.96f,0.f,0.3f},
                     .sun={0.55f,0.82f,0.f}, .aurora=false};
  side_light.upper=0.f;
  side_light.weather=0.f;
  auto const left=draw(g,side_light);
  picture(side_light,left);
  side_light.name="cloud_light_right";
  side_light.sun={0.55f,-0.82f,0.f};
  auto const right=draw(g,side_light);
  picture(side_light,right);
  auto const left_stats=measure(left), right_stats=measure(right);
  std::printf("Star test: covers %.6f/%.6f, light %.6f/%.6f, difference %.6f\n",
              left_stats.cover,right_stats.cover,left_stats.light,right_stats.light,mean_difference(left,right));
  check(left_stats.cover>0.003 && std::abs(left_stats.cover-right_stats.cover)<0.0001 &&
        mean_difference(left,right)>0.00005,
        "moving the star changes cloud lighting without changing opacity");
  side_light.sun={-1.f,0.f,0.f};
  check(measure(draw(g,side_light)).light < 0.02*left_stats.light,
        "planet blocks direct starlight from the night-side deck");

  // The ground view must contain substantial transparent sky as well as solid
  // cores. Exclude the horizon and terrain when measuring the gaps.
  scene_t gaps{.name="cumulus_ground_gaps", .kind=atmosphere_kind_e::water,
              .radius=5110670.5f, .eye={1.0001f,0.f,0.f}, .look={1.48f,0.2f,1.f},
              .sun={0.45f,0.85f,0.2f}, .aurora=false};
  gaps.upper=0.f;
  auto const gap_pixels=draw(g,gaps);
  picture(gaps,gap_pixels);
  unsigned clear_sky{}, cloud_cores{};
  for(UINT y=0;y<height/2;++y)
    for(UINT x=0;x<width;++x)
      {
      float const coverage=gap_pixels[4u*(y*width+x)+3u];
      clear_sky += coverage < 0.025f;
      cloud_cores += coverage > 0.16f;
      }
  unsigned const sky_pixels=(height/2)*width;
  std::printf("Cumulus sky: %u clear pixels, %u dense pixels of %u\n",clear_sky,cloud_cores,sky_pixels);
  check(clear_sky>sky_pixels/12 && cloud_cores>sky_pixels/12,
        "ground view has both clear gaps and dense cloud cores");

  auto backlit = gaps;
  backlit.name = "cumulus_ground_backlit";
  backlit.sun = {0.37f, 0.14f, 0.92f};
  picture(backlit, draw(g,backlit));

  auto overhead = gaps;
  overhead.name = "cumulus_from_above";
  overhead.eye = {1.048f, 0.f, 0.f};
  overhead.look = {0.980f, 0.02f, 0.090f};
  overhead.sun = {0.81f, -0.5f, 0.28f};
  picture(overhead, draw(g,overhead));

  // Track the same patch of the cirrus layer while matching its apparent size.
  // With the old altitude-dependent frequency it changes even after registration.
  auto registered = gaps;
  registered.fixed_up = true;
  registered.cyclones = false;
  registered.upper = 1.f;
  registered.opacity = 0.60f;
  auto const layer = atmosphere_clouds(registered.kind, 1.f);
  float const upper_height = (layer.top + 0.40f * (layer.top - layer.bottom)) * registered.radius;
  auto registered_view = [&](float range, std::string name) {
    registered.name = std::move(name);
    registered.eye = {1.f + (upper_height + range) / registered.radius, 0.f, 0.f};
    registered.look = {1.f + upper_height / registered.radius, 0.f, 0.f};
    registered.vertical_fov = 2.f * std::atan(32000.f / range);
    auto view = draw(g, registered);
    picture(registered, view);
    return view;
    };
  auto cirrus_only = [&](float range, std::string const & name) {
    registered.upper = 1.f;
    auto combined = registered_view(range, name);
    registered.upper = 0.f;
    auto const lower = draw(g, registered);
    // Undo premultiplied over on alpha. This isolates cirrus while retaining
    // the kind opacity used by the runtime for both decks.
    for(std::size_t i = 3u; i < combined.size(); i += 4u)
      combined[i] = (combined[i] - lower[i]) / std::max(1.f - lower[i], 1e-5f);
    return combined;
    };
  auto const orbital_patch = cirrus_only(1500000.f, "descent_cirrus_registered_far");
  auto const near_patch = cirrus_only(65000.f, "descent_cirrus_registered_near");
  double patch_delta{}, patch_reference{};
  for(UINT y = height / 4; y < 3 * height / 4; ++y)
    for(UINT x = width / 4; x < 3 * width / 4; ++x)
      {
      auto const idx = 4u * (y * width + x) + 3u;
      patch_delta += std::abs(near_patch[idx] - orbital_patch[idx]);
      patch_reference += std::max(near_patch[idx], orbital_patch[idx]);
      }
  double const patch_change = patch_delta / std::max(1e-6, patch_reference);
  std::printf("Registered cirrus patch change %.3f (coverage %.3f)\n", patch_change, patch_reference);
  check(patch_reference > 0.1 && patch_change < 0.28, "registered cirrus does not change frequency during approach");

  auto descent = gaps;
  descent.fixed_up = true;
  descent.upper = 1.f;
  descent.sun = {0.74f, 0.63f, 0.23f};
  descent.game_shell = true;
  bool descent_finite = true;
  double peak_step{};
  unsigned peak_frame{};
  std::vector<float> previous;
  constexpr unsigned descent_frames{240u};
  for(unsigned i = 0; i < descent_frames; ++i)
    {
    float const t = static_cast<float>(i) / (descent_frames - 1u);
    float const altitude = 0.63f * std::exp(std::log(0.0007f / 0.63f) * t);
    descent.eye = {0.f, 1.f + altitude, 0.f};
    descent.look = {0.03f, descent.eye.y + std::lerp(-0.49f, 0.12f, t), 1.f};
    descent.game_shell_fade = 1.f - std::clamp(3.f * t - 0.85f, 0.f, 1.f);
    auto current = draw(g, descent);
    descent_finite &= measure(current).finite;
    if(!previous.empty())
      {
      double const difference = mean_difference(current, previous);
      if(difference > peak_step)
        {
        peak_step = difference;
        peak_frame = i;
        }
      }
    previous = std::move(current);
    if(i % (descent_frames / 4u) == 0u || i + 1u == descent_frames)
      {
      descent.name = "descent_frame_" + std::to_string(i);
      picture(descent, previous);
      }
    }
  std::printf("Continuous descent: %u frames, greatest RGBA step %.6f at %u\n",
              descent_frames, peak_step, peak_frame);
  check(descent_finite && peak_step < 0.04, "continuous descent crosses LODs and cloud decks smoothly");

  // At a fixed world-space camera, rotating the sampling phase may change
  // the grain, but should not appreciably pulse the entire cloud deck.
  auto jittered = gaps;
  auto const fixed = draw(g, jittered);
  auto const fixed_cover = measure(fixed).cover;
  double phase_delta{};
  double phase_cover{};
  bool phase_finite = true;
  for(unsigned frame = 1u; frame <= 8u; ++frame)
    {
    jittered.noise_phase = clouds_noise_shift(2u, -1, frame);
    auto const rotated = draw(g, jittered);
    auto const metrics = measure(rotated);
    phase_finite &= metrics.finite;
    phase_delta = std::max(phase_delta, mean_difference(fixed, rotated));
    phase_cover = std::max(phase_cover, std::abs(metrics.cover - fixed_cover));
    }
  std::printf("Stationary sampling phase: RGBA delta %.6f, cover delta %.6f\n", phase_delta, phase_cover);
  check(phase_finite && phase_delta < 0.016 && phase_cover < 0.004,
        "temporal sampling changes grain without pulsing cloud cover");

  // Compare compositions at the same pressure, gravity, light and camera.
  scene_t spectral{.name="sky_argon_water", .kind=atmosphere_kind_e::unknown,
                  .radius=5110670.5f, .eye={1.00001f,0.f,0.f}, .look={1.85f,0.f,0.60f},
                  .sun={0.75f,0.6f,0.3f}, .aurora=false};
  spectral.opacity=0.f;
  spectral.scatter=0.45f;
  spectral.game_shell=true;
  spectral.upper=0.f;
  spectral.scan=parse_planet_scan(R"({"event":"Scan","BodyName":"HIP 37825 4","AtmosphereType":"WaterRich","Radius":5110670.5,"SurfaceTemperature":235.705582,"SurfaceGravity":4.428272,"SurfacePressure":6623.988281,"AtmosphereComposition":[{"Name":"Argon","Percent":93.321129},{"Name":"Water","Percent":6.623863}]})","HIP 37825 4",spectral.radius);
  auto const mixed_sky=draw(g,spectral);
  picture(spectral,mixed_sky);
  check(spectral.scan.optics.molar>0.038 && spectral.scan.optics.molar<0.040 &&
        measure(mixed_sky).finite && measure(mixed_sky).cover>0.18 &&
        measure(mixed_sky).light>0.01,
        "measured mixture lights and veils the clear sky even with an unknown rendered hue");
  spectral.name="sky_methane";
  spectral.scan=parse_planet_scan(R"({"event":"Scan","BodyName":"Test methane","AtmosphereType":"Methane","Radius":5110670.5,"SurfaceTemperature":235.705582,"SurfaceGravity":4.428272,"SurfacePressure":6623.988281,"AtmosphereComposition":[{"Name":"Methane","Percent":100}]})","Test methane",spectral.radius);
  auto const methane_sky=draw(g,spectral);
  picture(spectral,methane_sky);
  check(spectral.scan.optics.methane==1. && mean_difference(mixed_sky,methane_sky)>0.02,
        "different compositions change the sky with the same weather and lighting");
  spectral.sun={-1.f,0.f,0.f};
  check(measure(methane_sky).cover > measure(draw(g,spectral)).cover + 0.1,
        "daylight suppresses background stars more than night");
  check(measure(draw(g,spectral)).light<0.07*measure(methane_sky).light,
        "night-side sky receives little or no scattered daylight");

  // Same body geometry, camera and star for every composition.
  scene_t comparison{.name="physical_sky", .kind=atmosphere_kind_e::unknown, .radius=3400000.f,
                     .eye={1.0001f, 0.f, 0.f}, .look={1.28f, 0.f, 1.f},
                     .sun={0.75f, -0.5f, 0.18f}, .aurora=false};
  comparison.opacity=0.f;
  comparison.upper=0.f;
  comparison.scatter=0.45f;
  comparison.game_shell=true;
  comparison.star_rgb={468.f, 468.f, 468.f};
  auto scan_for = [&](std::string const & gas, double pressure) {
    auto const json = std::string(R"({"event":"Scan","BodyName":"Optics test","Radius":3400000,"SurfaceGravity":3.5,"SurfaceTemperature":240,"SurfacePressure":)") +
                      std::to_string(pressure) + R"(,"AtmosphereComposition":[{"Name":")" + gas + R"(","Percent":100}]})";
    return parse_planet_scan(json, "Optics test", comparison.radius);
    };
  auto sky_tint = [](std::vector<float> const & pixels) {
    std::array<double, 3> color{};
    for(unsigned y=height/12; y<height/3; ++y)
      for(unsigned x=width/3; x<2*width/3; ++x)
        for(unsigned c=0; c<3; ++c)
          color[c] += pixels[4u*(y*width+x)+c];
    return color;
    };
  std::array<double, 3> nitrogen{}, methane{}, dust{};
  for(auto const gas : {"Nitrogen", "Oxygen", "CarbonDioxide", "Methane", "Ammonia", "Argon", "Neon", "Helium", "Water",
                       "SulphurDioxide", "SilicateVapour"})
    {
    comparison.scan = scan_for(gas, 18000.);
    comparison.name = std::string("physical_") + gas;
    auto const pixels = draw(g, comparison);
    picture(comparison, pixels);
    check(measure(pixels).finite && measure(pixels).light > 0., gas);
    auto const color = sky_tint(pixels);
    if(comparison.name == "physical_Nitrogen") nitrogen = color;
    if(comparison.name == "physical_Methane") methane = color;
    if(comparison.name == "physical_SilicateVapour") dust = color;
    }
  check(nitrogen[2] > 1.45 * nitrogen[0] && methane[0] / methane[2] < 0.90 * nitrogen[0] / nitrogen[2] &&
        dust[0] / dust[2] > 1.2 * nitrogen[0] / nitrogen[2], "measured gases and aerosol priors change the daylight tint");
  auto vacuum_sky = comparison;
  vacuum_sky.scan = scan_for("Nitrogen", 0.);
  auto thin_sky = comparison;
  thin_sky.scan = scan_for("Nitrogen", 0.01);
  auto const vacuum_pixels = draw(g, vacuum_sky);
  auto const thin_pixels = draw(g, thin_sky);
  check(measure(vacuum_pixels).cover == 0. && measure(vacuum_pixels).light == 0. &&
        measure(thin_pixels).finite && measure(thin_pixels).cover < 0.001, "vacuum and very low pressure remain transparent");
  auto bright_haze = comparison;
  bright_haze.scan = scan_for("SilicateVapour", 101325.);
  bright_haze.sun={0.45f,0.f,1.f};
  bright_haze.haze=2.f;
  bright_haze.name="physical_high_haze";
  auto const haze_pixels=draw(g, bright_haze);
  picture(bright_haze, haze_pixels);
  float glare_peak=0.f;
  for(std::size_t i=0; i<haze_pixels.size(); i+=4)
    for(unsigned c=0; c<3; ++c)
      glare_peak=std::max(glare_peak, haze_pixels[i+c]);
  check(measure(haze_pixels).finite && glare_peak < 0.72f, "aerosol aureole remains below the HDR shoulder");
  auto phase = comparison;
  phase.scan=scan_for("Nitrogen", 18000.);
  phase.sun={0.10f,0.f,1.f};
  phase.name="physical_Nitrogen_twilight";
  auto const sunset=draw(g,phase);
  picture(phase,sunset);
  phase.sun={-1.f,0.f,0.f};
  phase.name="physical_Nitrogen_night";
  auto const no_sun=draw(g,phase);
  picture(phase,no_sun);
  check(measure(sunset).finite && measure(sunset).light > 5. * measure(no_sun).light,
        "twilight scatters starlight while the night side is shadowed");
  auto warm_star = comparison;
  warm_star.scan=scan_for("Nitrogen", 18000.);
  warm_star.star_rgb={620.f, 440.f, 230.f};
  warm_star.name="physical_Nitrogen_warm_star";
  auto const warm_pixels=draw(g,warm_star);
  picture(warm_star,warm_pixels);
  auto const warm_color=sky_tint(warm_pixels);
  check(warm_color[0] / warm_color[2] > 1.5 * nitrogen[0] / nitrogen[2], "stellar RGB affects the same gas profile");

  // Real scan of Nandhis B 1 on the night side, with no oxygen airglow.
  scene_t rim{.name="nandhis_argon_orbital_rim", .kind=atmosphere_kind_e::unknown,
              .radius=4728825.f, .eye={1.20f,0.f,0.f}, .look={0.85f,0.f,0.5f},
              .sun={-1.f,0.f,0.f}, .aurora=false};
  rim.scatter=0.45f;
  rim.opacity=0.f;
  rim.upper=0.f;
  rim.scan=parse_planet_scan(R"({"event":"Scan","BodyName":"Nandhis B 1","AtmosphereType":"WaterRich","Radius":4728825,"SurfaceTemperature":305.673645,"SurfaceGravity":4.29014,"SurfacePressure":6058.376953,"AtmosphereComposition":[{"Name":"Argon","Percent":92.27626},{"Name":"Water","Percent":7.723743}]})","Nandhis B 1",rim.radius);
  auto const argon_rim=draw(g,rim);
  picture(rim,argon_rim);
  auto rim_peak=[](auto const & pixels) {
    std::array<float,3> bright{};
    for(std::size_t i=0;i<pixels.size();i+=4)
      if(pixels[i]+pixels[i+1]+pixels[i+2]>bright[0]+bright[1]+bright[2])
        bright={pixels[i],pixels[i+1],pixels[i+2]};
    return bright;
    };
  auto const argon_peak=rim_peak(argon_rim);
  check(rim.scan.optics.oxygen==0. && measure(argon_rim).finite && argon_peak[0]<0.001f,
        "Nandhis: the shaded argon limb does not emit a false glow");
  auto daylight = rim;
  daylight.name = "nandhis_day_201km";
  daylight.eye.x = 1.f + 201000.f / daylight.radius;
  daylight.look = {daylight.eye.x - 0.29f,0.f,1.f};
  daylight.sun = {0.72f,0.5f,0.44f};
  auto daylight_pixels = draw(g, daylight);
  picture(daylight,daylight_pixels);
  auto daylight_peak = rim_peak(daylight_pixels);
  check(daylight_peak[2] > 0.005f && daylight_peak[2] > daylight_peak[0], "daylight argon scattering at 201 km");
  auto const arrival = arrival_system(R"({"event":"Location","StarSystem":"Nandhis"})");
  constexpr auto distant_scan = R"({"event":"Scan","BodyName":"Nandhis B 1","StarSystem":"Nandhis","Radius":4728825,"SurfaceTemperature":305,"SurfaceGravity":4.29,"SurfacePressure":6058,"AtmosphereComposition":[{"Name":"Argon","Percent":100}]})";
  check(arrival=="Nandhis" && arrival_system(R"({"event":"FSDTarget","StarSystem":"Other"})").empty() &&
        parse_planet_scan(distant_scan,{},rim.radius,arrival).optics.molar>0. &&
        !parse_planet_scan(distant_scan,{},rim.radius,"Other").radius &&
        !parse_planet_scan(distant_scan,{},rim.radius+10.,arrival).radius &&
        !parse_planet_scan(distant_scan,{},rim.radius,{}).radius,
        "distant scan requires the current system and shell radius without Status BodyName");
  auto receding=rim;
  receding.game_shell=true;
  receding.sun={0.75f,0.5f,0.44f};
  receding.game_shell_fade=0.f;
  receding.profile_radius_offset=2300.f; // atmosphere census may still point at an earlier body
  for(float distance : {1.35f, 1.65f, 3.2f, 9.0f})
    {
    receding.eye={distance,0.f,0.f};
    receding.look={0.f,0.f,distance>3.f ? 0.f : 0.60f};
    receding.name="nandhis_rim_" + std::to_string(distance) + "R";
    auto approaching=receding;
    approaching.scan={};
    auto const first=draw(g,approaching);
    auto const neutral=rim_peak(first);
    std::printf("first approach %.2f R: blue %.5f\n",distance,neutral[2]);
    check(measure(first).finite && neutral[2]>0.0002f && neutral[2]>neutral[0],
          "first approach has a visible neutral rim without a journal or native fade");
    auto const distant_rim=draw(g,receding);
    if(distance==9.f)
      {
      approaching.scan=rim.scan;
      approaching.scan_weight=0.5f;
      auto const mid=rim_peak(draw(g,approaching));
      check(std::isfinite(mid[2]) && mid[2] > 0.f && mean_difference(first, distant_rim) > 1e-6,
            "a matched scan changes the neutral orbital profile despite stale census");
      }
    picture(receding,distant_rim);
    auto const distant_peak=rim_peak(distant_rim);
    std::printf("Nandhis at %.2f radii: RGB %.5f %.5f %.5f\n",distance,distant_peak[0],distant_peak[1],distant_peak[2]);
    check(measure(distant_rim).finite && distant_peak[2]>0.0002f && distant_peak[2]>distant_peak[0],
          "orbital rim keeps the scanned colour with zero shell fade and stale render census");
    }

  auto twilight=rim;
  twilight.name="nandhis_orbital_twilight";
  twilight.eye={1.44f,0.f,0.f};
  twilight.look={0.f,0.f,0.f};
  twilight.sun={0.06f,0.99f,0.04f};
  auto const twilight_pixels=draw(g,twilight);
  picture(twilight,twilight_pixels);
  // Inspect the atmospheric gradient, omitting the geometric outline of
  // the solid body where an abrupt change in the depth buffer is expected.
  double twilight_peak=0., greatest_step=0.;
  unsigned gradient_samples=0u;
  auto luma = [&](unsigned x, unsigned y) {
    auto const i=4u*(y*width+x);
    return 0.2126*twilight_pixels[i]+0.7152*twilight_pixels[i+1]+0.0722*twilight_pixels[i+2];
    };
  for(unsigned y=height/6;y<5*height/6;++y)
    for(unsigned x=width/4;x<3*width/4;++x)
      {
      auto const i=4u*(y*width+x)+3u;
      if(twilight_pixels[i]<0.002f || twilight_pixels[i-4u*width]<0.002f || twilight_pixels[i+4u*width]<0.002f)
        continue;
      double const v=luma(x,y);
      twilight_peak=std::max(twilight_peak,v);
      greatest_step=std::max(greatest_step,std::abs(luma(x,y-1)-2.*v+luma(x,y+1)));
      ++gradient_samples;
      }
  std::printf("Orbital twilight: %u samples, peak %.6f, greatest step %.6f\n",
              gradient_samples,twilight_peak,greatest_step);
  check(measure(twilight_pixels).finite && gradient_samples>100u && twilight_peak>0.001 &&
        greatest_step < 0.04*twilight_peak,
        "orbital twilight has a visible gradient without discrete shadow bands");
  // The planet mesh can supply very distant depth in a narrow strip
  // between the terrain and the sky. Reproduce that seam at 1.74 km AGL.
  auto horizon = twilight;
  horizon.name = "nandhis_horizon_depth_seam";
  horizon.eye = {1.f + 1740.f / horizon.radius, 0.f, 0.f};
  horizon.look = {horizon.eye.x - 0.0271f, 0.f, 1.f};
  horizon.sun = {0.58f, 0.36f, 0.73f};
  horizon.game_shell = true;
  horizon.opacity = 0.f;
  horizon.upper = 0.f;
  auto const open_horizon = draw(g, horizon);
  ID3D11Resource * horizon_depth{};
  g.depth->GetResource(&horizon_depth);
  std::vector<float> depths(width * height, 0.f);
  for(unsigned y = height/2 - 4; y < height/2; ++y)
    for(unsigned x = 0; x < width; ++x)
      depths[y * width + x] = 1.f / 145000.f;
  g.ctx->UpdateSubresource(horizon_depth, 0, nullptr, depths.data(), width * sizeof(float), 0);
  auto const with_depth_seam = draw(g, horizon);
  picture(horizon, with_depth_seam);
  std::fill(depths.begin(), depths.end(), 0.f);
  g.ctx->UpdateSubresource(horizon_depth, 0, nullptr, depths.data(), width * sizeof(float), 0);
  horizon_depth->Release();
  double open_green{}, seam_green{};
  for(unsigned y = height/2 - 4; y < height/2; ++y)
    for(unsigned x = width/3; x < 2 * width/3; ++x)
      {
      auto const green = 4u * (y * width + x) + 1u;
      open_green += open_horizon[green];
      seam_green += with_depth_seam[green];
      }
  double const seam_contrast = std::abs(open_green - seam_green) / std::max(open_green, 1e-6);
  std::printf("Nandhis horizon seam: %.2f%% brightness change\n", 100. * seam_contrast);
  check(measure(with_depth_seam).finite && open_green > 0.1 && seam_contrast < 0.14,
        "distant depth does not cut a dark band through daylight haze");

  // Over a black native horizon strip, residual backdrop contrast is 1-alpha.
  for(float altitude : {2.f, 500.f, 1740.f, 2230.f, 8000.f})
    {
    horizon.eye.x = 1.f + altitude / horizon.radius;
    horizon.look.x = horizon.eye.x - std::sqrt(horizon.eye.x * horizon.eye.x - 1.f);
    auto pixels = draw(g, horizon);
    float min_cover = 1.f;
    for(unsigned y = height/2 - 2; y <= height/2 + 2; ++y)
      {
      auto i = 4u * (y * width + width/2);
      min_cover = std::min(min_cover, pixels[i+3]);
      check(pixels[i+1] > 0.01f, "daylight tangent has positive radiance");
      }
    std::printf("Horizon at %.0f m: cover %.3f\n", altitude, min_cover);
    check(min_cover > 0.95f, "daylight tangent hides native backdrop discontinuities");
    }
  rim.name="methane_orbital_rim";
  rim.scan=parse_planet_scan(R"({"event":"Scan","BodyName":"Test methane","AtmosphereType":"Methane","Radius":4728825,"SurfaceTemperature":305.673645,"SurfaceGravity":4.29014,"SurfacePressure":6058.376953,"AtmosphereComposition":[{"Name":"Methane","Percent":100}]})","Test methane",rim.radius);
  check(rim.scan.clear_cloud_decks, "warm low-pressure methane stays gaseous");
  check(cloud_candidate("Methane", 0.05, 93., 150000.), "cold methane can condense aloft");
  check(!cloud_candidate("Argon", 1., 305., 6058.), "warm pure argon has clear decks");
  check(cloud_candidate("Water", 0.07723743, 305.67, 6058.), "minor water component can form clouds on Nandhis");
  check(!cloud_candidate("Water", 1e-12, 305.67, 6058.), "trace water stays below saturation");
  auto airless = parse_planet_scan(R"({"event":"Scan","BodyName":"Dry","Radius":200000,"Atmosphere":"","SurfacePressure":0})","Dry",200000.);
  check(airless.clear_cloud_decks, "explicit airless scan suppresses clouds");
  check(!parse_planet_scan(R"({"event":"Scan","BodyName":"Dry","Radius":200000,"Atmosphere":""})","Dry",200000.).clear_cloud_decks,
        "missing pressure is not an airless measurement");
  auto dry = horizon;
  dry.scan = rim.scan;
  dry.opacity = 1.f;
  dry.upper = 1.f;
  auto dry_pixels = draw(g, dry);
  dry.opacity = 0.f;
  // Keep the same shell dimensions; zero opacity suppresses both layers.
  check(dry_pixels == draw(g, dry), "unsaturated scan suppresses both cloud layers");
  auto const & profile = horizon.scan;
  std::printf("Nandhis heights (m): %.1f %.1f %.1f\n", profile.cloud_base_m, profile.cloud_top_m, profile.cirrus_base_m);
  check(profile.cloud_base_m > 5000. && profile.cloud_top_m > profile.cloud_base_m &&
        profile.cirrus_base_m > profile.cloud_top_m, "Nandhis condenses above the surface with separate decks");
  check(rim.scan.cloud_top_m == 0., "dry methane has no condensation altitude");
  auto water_scan = [](double gravity, double pressure) {
    auto line = std::string(R"({"event":"Scan","BodyName":"Wet","Radius":5000000,"AtmosphereType":"Water","SurfaceTemperature":300,"AtmosphereComposition":[{"Name":"Water","Percent":100}],"SurfaceGravity":)") +
                std::to_string(gravity) + ",\"SurfacePressure\":" + std::to_string(pressure) + "}";
    return parse_planet_scan(line, "Wet", 5000000.);
    };
  auto wet = water_scan(5., 1000.);
  check(wet.cloud_base_m > 0. && std::abs(wet.cloud_base_m - 2. * water_scan(10.,1000.).cloud_base_m) < 0.01 &&
        water_scan(5.,2000.).cloud_base_m < wet.cloud_base_m && water_scan(5.,5000.).cloud_base_m == 0.,
        "gravity and partial pressure control base including surface saturation");
  auto physical = horizon;
  physical.opacity = 1.f;
  physical.upper = 1.f;
  physical.name = "nandhis_physical_heights";
  auto flight_pixels = draw(g,physical);
  picture(physical,flight_pixels);
  auto contrast_view = physical;
  contrast_view.name = "nandhis_day_cumulus";
  contrast_view.eye = {1.00001f,0.f,0.f};
  contrast_view.look = {1.55f,0.2f,1.f};
  contrast_view.weather = 0.f;
  contrast_view.upper = 0.f;
  contrast_view.scatter = 0.45f;
  auto cloudy_day = draw(g, contrast_view);
  picture(contrast_view, cloudy_day);
  contrast_view.upper = 1.f;
  contrast_view.name = "nandhis_cirrus_day";
  auto with_cirrus = draw(g,contrast_view);
  picture(contrast_view,with_cirrus);
  check(mean_difference(with_cirrus,cloudy_day) > 0.001, "cirrus visible from below on scanned low decks");
  contrast_view.upper = 0.f;
  contrast_view.opacity = 0.f;
  auto clear_day = draw(g, contrast_view);
  check(measure(cloudy_day).finite && mean_difference(cloudy_day, clear_day) > 0.001,
        "cumulus stands out above the scanned daylight sky");
  contrast_view.opacity = 1.f;
  contrast_view.name = "nandhis_above_cumulus";
  contrast_view.eye.x = 1.0036f;
  contrast_view.look.x = 0.55f;
  picture(contrast_view, draw(g, contrast_view));
  physical.scan.cloud_top_m = 0.;
  check(measure(flight_pixels).finite && mean_difference(flight_pixels,draw(g,physical)) > 1e-6,
        "scanned heights reach the flight renderer");
  rim.sun=daylight.sun;
  rim.eye=daylight.eye;
  rim.look=daylight.look;
  auto const other_rim=draw(g,rim);
  picture(rim,other_rim);
  auto const methane_peak=rim_peak(other_rim);
  check(methane_peak[2]>0.005f && methane_peak[2]>1.45f*methane_peak[0],
        "a methane rim differs from an argon rim at the same pressure and light");
  rim.scan={};
  check(measure(draw(g,rim)).light<1e-8,"no rim without atmosphere evidence");
  rim.game_shell=true;
  rim.game_shell_fade=0.f;
  check(rim_peak(draw(g,rim))[2]>0.0002f,"unscanned atmosphere keeps a neutral rim through the shell LOD fade");

  // Leucos A 3 e from 440 km, looking towards the limb: the view of aie1123's report (edworld PR #6). The frame
  // constants are the test's own, so this checks the clouds seen in that view, not the game's layout of b1
  scene_t const leucos{.name = "leucos_a3e_440km", .kind = atmosphere_kind_e::carbon_dioxide, .radius = 1255458.f,
                       .eye = {1.f + 440000.f / 1255458.f, 0.f, 0.f}, .look = {0.6f, 0.f, 0.8f}, .aurora = false};
  measure_t const leucos_m{measure(draw(g, leucos))};
  std::printf("Leucos A 3 e from 440 km: cover %.5f, light %.5f\n", leucos_m.cover, leucos_m.light);
  check(leucos_m.finite and leucos_m.cover > 0.0005 and leucos_m.light > 0.0,
        "clouds seen over Leucos A 3 e from 440 km");

  // Test a scanned, low-gravity CO2 body. A flat depth target with known
  // distances checks aerial perspective independently of the cloud textures.
  if(shaders.empty())
    {
    scene_t surface{.name="co2_surface_scan", .kind=atmosphere_kind_e::carbon_dioxide, .radius=1079012.625f,
                    .eye={1.0001f,0.f,0.f}, .look={1.28f,0.f,1.f}, .sun={0.75f,0.2f,0.6f}, .aurora=false,
                    .scan={1079012.625,181.729492,1.246973,3026.60083,true}, .scatter=0.45f};
    picture(surface,draw(g,surface));
    scene_t sky{surface};
    sky.name="co2_cloud_base";
    sky.look={1.87f,0.12f,0.52f};
    picture(sky,draw(g,sky));
    scene_t night_air{surface};
    night_air.sun={-1.f,0.f,0.f};
    check(measure(draw(g,night_air)).light < 0.1 * measure(draw(g,surface)).light,"planetary shadow suppresses night haze");
    scene_t glide{surface};
    glide.name="co2_glide_scan";
    glide.eye={1.021f,0.f,0.f};
    glide.look={0.7f,0.f,1.f};
    glide.entry=1.f;
    picture(glide,draw(g,glide));
    // Fixed weather, eye pitch and time. Cross the two decks in both
    // directions while the native LOD fade drops all the way to zero.
    auto transit = surface;
    transit.game_shell = true;
    transit.day_fade = 0.f;
    auto const layer = atmosphere_clouds(transit.kind, 1.f);
    float const span = layer.top - layer.bottom;
    auto frame_at = [&](float altitude, float fade) {
      transit.eye = {1.f + altitude,0.f,0.f};
      transit.look = {transit.eye.x - 0.1f,0.f,1.f};
      transit.game_shell_fade = fade;
      return draw(g,transit);
      };
    double jump = 0., reversal = 0.;
    bool finite_path = true;
    for(float level : {layer.bottom, layer.bottom + 0.25f * span, layer.top,
                       layer.top + 0.35f * span, layer.top + 0.85f * span, 0.10f, 0.25f, 0.50f})
      {
      auto const above = frame_at(level + 0.00001f,1.f);
      auto const crossing = frame_at(level,0.f);
      auto const below = frame_at(level - 0.00001f,1.f);
      auto const ascent = frame_at(level,1.f);
      finite_path = finite_path && measure(above).finite && measure(crossing).finite &&
                    measure(below).finite && measure(ascent).finite;
      jump = std::max({jump,mean_difference(above,crossing),mean_difference(crossing,below)});
      reversal = std::max(reversal,mean_difference(crossing,ascent));
      }
    std::printf("transit: maximum mean step %.7f, LOD reversal %.7f\n",jump,reversal);
    check(finite_path && jump < 0.005 && reversal < 1e-6,
          "continuous transit through deck boundaries and native LOD changes");
    transit.scan.journal_kind = atmosphere_kind_e::water;
    transit.scan_weight = 0.99999f;
    auto const pending = frame_at(0.018f,1.f);
    transit.scan_weight = 1.f;
    auto const resolved = frame_at(0.018f,1.f);
    transit.kind = atmosphere_kind_e::unknown;
    auto const lost_hue = frame_at(0.018f,0.f);
    check(mean_difference(pending,resolved) < 0.001 && mean_difference(resolved,lost_hue) < 1e-6,
          "confirmed deck survives late scan and loss of native atmosphere hue");
    ID3D11Resource *depth{};
    g.depth->GetResource(&depth);
    auto plane = [&](float z) {
      std::vector<float> d(width*height,z > 0.f ? 1.f/z : 0.f);
      g.ctx->UpdateSubresource(depth,0,nullptr,d.data(),width*sizeof(float),0);
    };
    plane(5.f);
    auto const near_m{measure(draw(g,surface))};
    auto const blocked{measure(draw(g,glide))};
    plane(7500.f);
    auto const far_m{measure(draw(g,surface))};
    surface.haze=0.f;
    auto const dry{measure(draw(g,surface))};
    check(near_m.finite && far_m.finite && near_m.cover < 0.001 && far_m.cover > near_m.cover + 0.015
          && far_m.cover > dry.cover && blocked.light < 0.001, "depth clips glow and clouds, distant terrain loses contrast");
    std::printf("scan plane cover: 5 m %.6f, 7500 m %.6f, no aerosols %.6f\n",near_m.cover,far_m.cover,dry.cover);
    plane(0.f);
    depth->Release();
    }

  for(kind_t const & k: kinds)
    {
    float const r{atmosphere_physics_table[static_cast<std::size_t>(k.kind) - 1u].radius_km * 1000.f};
    std::string const n{k.name};
    // by day from orbit: clouds on the lit disc, no aurora there
    scene_t day{.name = n + "_orbit_day", .kind = k.kind, .radius = r, .eye = {3.f, 0.9f, 0.6f}, .look = {0.f, 0.f, 0.f},
                .activity = 7.f, .field = 1.f};
    std::vector<float> const day_p{draw(g, day)};
    measure_t const day_m{measure(day_p)};
    scene_t day_no_aurora{day};
    day_no_aurora.aurora = false;
    measure_t const day_plain{measure(draw(g, day_no_aurora))};
    picture(day, day_p);
    // the next frame, 1/60 s on: nothing jumps
    scene_t next{day};
    next.seconds += 1.f / 60.f;
    double const step{mean_difference(day_p, draw(g, next))};
    // by night from orbit over the north, a storm (K 7) on a planet with a field of its own, then K 3, then none
    scene_t night{.name = n + "_orbit_night_k7", .kind = k.kind, .radius = r, .eye = {-2.2f, 1.3f, 0.3f}, .look = {0.f, 0.3f, 0.f},
                  .activity = 7.f, .field = 1.f, .show = 40.f};
    std::vector<float> const night_p{draw(g, night)};
    picture(night, night_p);
    scene_t quiet{night};
    quiet.name = n + "_orbit_night_k3";
    quiet.activity = 3.f;
    std::vector<float> const quiet_p{draw(g, quiet)};
    picture(quiet, quiet_p);
    scene_t dark{night};
    dark.aurora = false;
    measure_t const night_m{measure(night_p)}, quiet_m{measure(quiet_p)}, dark_m{measure(draw(g, dark))};
    scene_t nofield{night};
    nofield.name = n + "_orbit_night_nofield";
    nofield.field = 0.f;
    std::vector<float> const nofield_p{draw(g, nofield)};
    picture(nofield, nofield_p);
    // the limb by day, the layer edge on
    scene_t limb{.name = n + "_limb", .kind = k.kind, .radius = r, .eye = {1.25f, 0.05f, 0.f}, .look = {0.6f, 0.f, 0.8f},
                 .activity = 3.f, .field = 1.f};
    std::vector<float> const limb_p{draw(g, limb)};
    picture(limb, limb_p);
    // inside the layer by day, looking along it
    atmosphere_clouds_t const c{atmosphere_clouds(k.kind, 1.f)};
    float const inside_h{1.f + 0.5f * (c.bottom + c.top)};
    scene_t inside{.name = n + "_inside", .kind = k.kind, .radius = r, .eye = {inside_h, 0.f, 0.f}, .look = {inside_h, 0.05f, 0.3f},
                   .activity = 3.f, .field = 1.f};
    std::vector<float> const inside_p{draw(g, inside)};
    picture(inside, inside_p);
    // the weather and the storms as the day is just read (they come in over 4 s): drawn, nothing broken
    scene_t early{day};
    early.day_fade = 0.f;
    measure_t const early_m{measure(draw(g, early))};

    std::string const what{n + ": "};
    scene_t no_high{day_no_aurora};
    no_high.upper = 0.f;
    check(mean_difference(draw(g, day_no_aurora), draw(g, no_high)) > 1e-8, (what + "independent high clouds are visible").c_str());
    scene_t entry{inside};
    entry.entry = 1.f;
    std::vector<float> const entry_p{draw(g, entry)};
    check(measure(entry_p).finite and mean_difference(entry_p, inside_p) > 1e-8,
          (what + "glide glow is finite and visible").c_str());
    // The added atmospheric term should be finite, visible on the day side, and switchable.
    scene_t air{day_no_aurora};
    air.name = n + "_atmosphere";
    air.scatter = 0.35f;
    std::vector<float> const air_p{draw(g, air)};
    check(measure(air_p).finite and mean_difference(air_p, draw(g, day_no_aurora)) > 1e-8,
          (what + "additional atmospheric scattering is finite and visible").c_str());
    picture(air, air_p);

    check(day_m.finite and night_m.finite and quiet_m.finite and measure(limb_p).finite and measure(inside_p).finite
            and measure(nofield_p).finite and early_m.finite,
          (what + "no NaN or infinity in any picture").c_str());
    // over the whole picture, the disc a fifth of it: a thin haze (neon) 0.001, a deck (water) 0.02 (2026-11-18)
    check(day_m.cover > 0.0005 and day_m.light > 0.0, (what + "clouds on the lit disc from orbit").c_str());
    check(std::fabs(day_m.light - day_plain.light) <= 0.05 * day_m.light + 1e-6,
          (what + "by day no aurora to speak of").c_str());
    // Also retain the original contrast test for the single-deck baseline.
    scene_t baseline{night};
    baseline.upper = 0.f;
    auto const bright{measure(draw(g,baseline))};
    baseline.aurora = false;
    // Estimate the added light separately from the native daylight limb,
    // whose thin geometry covers a different number of pixels at each size.
    auto const single_deck_background = measure(draw(g,baseline));
    check(bright.light - single_deck_background.light > 1e-5,
          (what + "single-deck aurora contrast").c_str());
    check(night_m.light > dark_m.light + 1e-6, (what + "the aurora by night with a field of its own (K 7)").c_str());
    check(night_m.light > quiet_m.light, (what + "the aurora stronger at K 7 than at K 3").c_str());
    check(step < 0.02 * (day_m.light + day_m.cover) + 1e-6, (what + "the next frame differs a little only").c_str());
    std::printf("      %s cover %.4f light %.5f | night k7 %.6f k3 %.6f none %.6f | step %.6f | inside cover %.4f | limb cover %.4f\n",
                n.c_str(), day_m.cover, day_m.light, night_m.light, quiet_m.light, dark_m.light, step, measure(inside_p).cover,
                measure(limb_p).cover);

    if(k.snow)
      {
      // on the ground under the clouds, looking a little up: the crystals near the eye
      float const ground{1.f + 2.f / r};
      scene_t snow{.name = n + "_ground_snow", .kind = k.kind, .radius = r, .eye = {ground, 0.f, 0.f},
                   .look = {ground + 0.2f / r, 0.f, 1.f / r}, .activity = 3.f, .field = 1.f, .snow = true};
      std::vector<float> const snow_p{draw(g, snow)};
      picture(snow, snow_p);
      scene_t no_snow{snow};
      no_snow.snow = false;
      measure_t const snow_m{measure(snow_p)};
      check(snow_m.finite and mean_difference(snow_p, draw(g, no_snow)) > 0.0, (what + "the snow on the ground").c_str());
      }
    }
  std::printf("render: %d picture(s) in %s; %d compared with a reference, %d different%s\n", pictures, out_dir.c_str(), compared,
              differed, update ? " (references made again)" : "");
  std::printf(failures ? "FAILED (%d failure(s))\n" : "PASSED (%d failure(s))\n", failures);
  return failures ? 1 : 0;
  }
