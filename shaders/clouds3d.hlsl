// edworld (PoC, volumetric clouds): the clouds as a volume between two spheres over the planet, marched along the ray
// of each pixel. Drawn after the game's shell of the atmosphere, with what that draw has bound (see clouds.hlsl). The
// sphere drawn only gives every pixel of the planet's neighbourhood one ray: it stands above the layer and only its far
// half is kept, which a ray meets once whether the camera is outside it or inside. t0 is a copy of the scene's depth,
// reversed as the game keeps it, so a ray ends at the ground or at the ship.
cbuffer object : register(b0)
  {
  float4 object_rows[13];  // fits.h clouds_object_rows: the game's window must hold these
  };

cbuffer frame : register(b1)
  {
  float4 frame_rows[293];  // fits.h clouds_frame_rows
  };

cbuffer clouds : register(b4)
  {
  float cloud_bottom;  // over the surface, as a part of the planet's radius
  float cloud_top;
  float cloud_cover;   // 0 clear to 1 overcast
  float cloud_light;   // how much of the sun they give back
  float cloud_steps;
  float cloud_density;
  float cloud_opacity; // the most they cover what is behind them
  float cloud_top_gain; // how much lighter they are seen from above, against a light ground
  float cloud_min_light; // the star's light they get at least, in the game's units; its hue stays
  float cloud_under_gain; // how much lighter they are seen from under the layer, against a day's sky
  float cloud_detail;       // how much the fine shape near the eye cuts the clouds, 0 = none
  float cloud_detail_size;  // its largest lumps, in metres
  float cloud_detail_range; // how far from the eye it reaches, in metres
  float cloud_detail_edge;  // how sharp a cloud's edge is near the eye
  float cloud_detail_gap;   // how much clear sky it opens near the eye
  float cloud_wind_seconds; // since the first cloud of this game
  float cloud_wind_low;     // m/s at the layer's floor
  float cloud_wind_high;    // m/s at its top
  float cloud_pixel;        // pixels of the picture to a pixel drawn: 2 when the clouds are drawn at half size
  float cloud_game_fade;    // 1: they fade with the game's own atmosphere's shell, 0: never
  float cloud_mode;         // 0 near or far by the eye's height, 1 always near, 2 always far
  float cloud_far_steps;    // the steps from afar: the same shape, fewer of them
  float cloud_near_from;    // all near under this height of the eye over the surface, as a part of the planet's radius
  float cloud_near_to;      // all far over this one, a blend between
  float cloud_debug;        // 1: each pixel worked out painted magenta, 2: the game's fade, green at 1, red at 0
  float cloud_view_width;   // the picture's width in pixels
  float cloud_hide_px;      // no clouds while the planet is narrower on the screen than this, all of them from the next
  float cloud_full_px;
  float cloud_max_steps;    // the most steps a ray takes, where its way through the layer is long
  float cloud_edge_hide_px; // none out of the planet's edge while the layer is thinner on the screen than this, all from the next
  float cloud_edge_full_px;
  float cloud_edge_band_px; // on the disc the same within this many pixels of the edge, all further in
  float cloud_haze;         // from under the layer and in it, a cloud this far from the eye covers e times less, as a part
                            // of the planet's radius; 0 = never less
  // the atmosphere's kind (edworld_eht): the planet whose kind is known, its clouds, how far they have come in
  float cloud_kind_radius;  // that planet's radius in metres; 0 = none, every planet the clouds above
  float cloud_kind_weight;  // 0 the clouds above .. 1 the kind's
  float cloud_kind_bottom;
  float cloud_kind_top;
  float cloud_kind_cover;
  float cloud_kind_opacity;
  float cloud_kind_detail;
  float cloud_tint_r;       // the kind's tint, times the star's light
  float cloud_tint_g;
  float cloud_tint_b;
  float cloud_size_var;     // the lumps' size noised by region: their scale times 1 +- this; 0 = the same everywhere
  // the storms (edworld_eht) of that planet: each its centre on the unit sphere in the planet's frame and its size (an
  // angle), then the twists at their middles (radians), four to a row, then how many
  float4 cyclone_at[8];  // cyclones_most below
  float4 cyclone_twist[2];
  float cyclone_count;
  float cyclone_tower;      // how many times the layer's height the storms reach, the rest keeping its lower part
  // the lumps by the layer's thickness and the weather (edworld_eht, design v2) of that planet
  float cloud_kind_scale;   // the shape's scale on the unit sphere, 0 = 7 as before
  float cloud_kind_detail_size; // the fine shape's largest lumps in metres, 0 = cloud_detail_size
  float cloud_kind_lean;    // how high the lumps reach, 0.55 flat sheets .. 1 towers; 0 = all the layer as before
  float cloud_weather;      // how far the weather moves a cloud's edge at most, 0 = no weather
  float cloud_kind_rossby;  // the planet's R/L, which the weather follows
  float aurora_flicker_phase; // the flicker's phase 0..2 pi, wound on the CPU in double (float seconds lose it after hours)
  // the aurora (design v1, 2026-11-15) of that planet, over the clouds on its night side; strength 0 = none
  float aurora_strength;    // the kind's yield times aurora_gain and the substorm's brightness, changing over minutes
  float aurora_level;       // how stormy, 0..9 as the Kp index
  float aurora_dance;       // how much it moves in seconds, 0..2
  float aurora_shift;       // the oval's boundary moved by the substorm, degrees
  float3 aurora_low;        // the light low in a curtain
  float aurora_flicker;     // 1: small patches flicker a few times a second
  float3 aurora_high;       // and high in it
  float aurora_field;       // 1: the planet has a field of its own, 0: a faint glow over the night side only
  float3 aurora_axis;       // the dipole, in the planet's frame
  float aurora_floor;       // the shell's floor and ceiling over the surface, as parts of the radius
  float aurora_ceiling;
  float3 aurora_edge;       // nitrogen's pink lower edge, 0 = none
  // the snow (PoC, src/snow.h) near the ground, on foot or in a craft: crystals under a full cloud and in a clear sky
  // (0 = none), how fast they fall (m/s), where the cells stand up, east and north (the eye's way since a reference fix,
  // the fall and the wind's drift, all worked out on the CPU in double and wrapped to snow_wrap_m), then how fast the eye
  // goes east, north and up (m/s), then the parts drawn: the crystals 1, the haze 2 (both 3), then the wind's drift (m/s)
  float snow_under;
  float snow_clear;
  float snow_fall;
  float snow_up;
  float snow_east;
  float snow_north;
  float snow_v_east;
  float snow_v_north;
  float snow_v_up;
  float snow_parts;
  float snow_drift_east;
  float snow_drift_north;
  // the weather's R/L before the planet's day was read (the kind's median) and how far the day's R/L has come in, 0..1
  float cloud_rossby_before;
  float cloud_weather_fade;
  float cloud_noise_shift;  // the steps' start moved each frame (clouds_noise_time), 0..1
  float atmosphere_scatter; // extra single scattering, 0 disables it
  float upper_clouds;       // opacity of the independent high layer
  float haze_strength;      // distant aerial perspective
  float entry_glow;         // smoothed glide effect
  float cloud_view_height;
  float scale_height_ratio; // H / radius from the CPU ideal-gas estimate
  float aerosol_dust_fraction;
  float surface_density;
  float cover_factor;
  float3 rayleigh_vertical; // RGB optical depths from the surface to space
  float airglow_oxygen;
  float3 absorption_vertical; // molecular absorption, separate from scattering
  float violet_vertical; // narrow SO2 absorption window within the blue channel
  float3 aerosol_vertical;
  float native_atmosphere;
  float optical_radius;
  float optical_height_ratio;
  float clear_cloud_radius;
  float cirrus_gap; // fraction of planet radius
  float lower_clouds_off;
  };

Texture2D<float> scene_depth : register(t0);
Texture2D<float> blue_noise : register(t2);  // 64x64, repeated: where each pixel's steps start

struct vs_in
  {
  float3 pos : POSITION;
  };

struct ps_in
  {
  float4 pos : SV_POSITION;
  float3 view : TEXCOORD0;  // from the camera to this point of the sphere
  };

float atmosphere_height(float planet)
  {
  return abs(planet - optical_radius) < 4.f ? optical_height_ratio : 0.0025f * native_atmosphere;
  }

ps_in vs_main(vs_in input)
  {
  ps_in output;
  float shell = max(max(cloud_top, cloud_kind_top), aurora_strength > 0.f ? aurora_ceiling : 0.f);
  if(upper_clouds > 0.f && cloud_kind_weight > 0.f)
    shell = max(shell, cloud_kind_top + cirrus_gap + max(cloud_kind_top - cloud_kind_bottom, 0.f) * 0.10f);
  float planet = frame_rows[126].x;
  if(atmosphere_scatter > 0.f)
    {
    float h = atmosphere_height(planet);
    shell = max(shell, min((airglow_oxygen > 0.f ? 12.f : 8.f) * h, 0.20f));
    }
  float scale = planet * (1.f + shell) * 1.01f / length(object_rows[9].xyz);
  float4 p = float4(input.pos * scale, 1.f);
  precise float x = dot(object_rows[9], p);
  precise float y = dot(object_rows[10], p);
  precise float z = dot(object_rows[11], p);
  output.pos = frame_rows[269] * x + frame_rows[270] * y + frame_rows[271] * z + frame_rows[272];
  output.view = float3(x, y, z);
  return output;
  }

// around the planet's Y axis, the way the clouds drift
float3 blown(float3 d, float angle)
  {
  float c = cos(angle);
  float s = sin(angle);
  return float3(c * d.x - s * d.z, d.y, s * d.x + c * d.z);
  }

float hash(float3 p)
  {
  p = frac(p * 0.3183099f + 0.1f);
  p *= 17.f;
  return frac(p.x * p.y * p.z * (p.x + p.y + p.z));
  }

float noise(float3 p)
  {
  float3 i = floor(p);
  float3 f = frac(p);
  f = f * f * (3.f - 2.f * f);
  // The eight corners have only two hash coordinates per axis.
  // Share the fractional coordinates and the four xy terms between z planes.
  float3 low = frac(i * 0.3183099f + 0.1f) * 17.f;
  float3 high = frac((i + 1.f) * 0.3183099f + 0.1f) * 17.f;
  float4 x = float4(low.x, high.x, low.x, high.x);
  float4 y = float4(low.y, low.y, high.y, high.y);
  float4 xy = x * y;
  float4 sums = x + y;
  float4 bottom = frac(xy * low.z * (sums + low.z));
  float4 top = frac(xy * high.z * (sums + high.z));
  return lerp(lerp(lerp(bottom.x, bottom.y, f.x), lerp(bottom.z, bottom.w, f.x), f.y),
              lerp(lerp(top.x, top.y, f.x), lerp(top.z, top.w, f.x), f.y), f.z);
  }

// fbm(p, 5) in two parts: the first two octaves, then the last three. The last three add less than 0.21875 (noise is
// under 1), so a point whose first two leave it that far under a cloud's edge is clear and needs no more
float fbm_head(inout float3 p)
  {
  float sum = 0.5f * noise(p);
  p = p * 2.03f + 7.1f;
  sum += 0.25f * noise(p);
  p = p * 2.03f + 7.1f;
  return sum;
  }

float fbm_tail(float3 p, float sum)
  {
  sum += 0.125f * noise(p);
  p = p * 2.03f + 7.1f;
  sum += 0.0625f * noise(p);
  p = p * 2.03f + 7.1f;
  sum += 0.03125f * noise(p);
  return sum;
  }

float fbm(float3 p, int octaves)
  {
  float sum = 0.f;
  float amplitude = 0.5f;
  [loop]
  for(int i = 0; i != octaves; ++i)
    {
    sum += amplitude * noise(p);
    p = p * 2.03f + 7.1f;
    amplitude *= 0.5f;
    }
  return sum;
  }

// the storms (v1.2b, 2026-11-10): d turned about each storm's centre as a Rankine vortex - the core out to 0.35 of the
// storm's size turns as one, so the clouds are not drawn out there, and the turn falls as 1/x^2 past it, where the
// clouds come curving in; the sample turned back the way the storm turns them. eye: how much of the clouds is left at
// d (a small clear eye, its edge uneven), wall: what the dense disc of clouds around the eye adds to the shape, inner:
// how far into a storm d is, for its finer texture. v1.4s/v1.5 (2026-11-11): the eye a funnel, half as wide at the
// layer's floor as at its middle and 1.4 times at its top (height 0..1), with a dense eyewall at its edge all the way
// down; wallness: how much d is in that wall, inward: the way to the eye's middle there (both for its light). mask: the
// storms to look at, a bit each (storms_near_ray: those a ray passes; all_storms elsewhere)
static const uint all_storms = 0xffu;
// the storms' loops end at the array's size whatever cyclone_count says (edworld holds it to 8, atmosphere_kind.h)
static const int cyclones_most = 8;
// the most steps of the clouds' march, as edworld holds the settings (fits.h clouds_steps_most): a value with no
// upper bound gave a loop the graphics card could not end in time
static const int march_steps_most = 256;

float3 storms(float3 d, float weight, float height, inout float eye, inout float wall, inout float inner,
              inout float wallness, inout float3 inward, uint mask)
  {
  if(weight <= 0.f || mask == 0u)
    return d;
  [loop]
  for(int i = 0; i < min((int)cyclone_count, cyclones_most); ++i)
    {
    if(((mask >> i) & 1u) == 0u)
      continue;
    float4 c = cyclone_at[i];
    float apart = length(d - c.xyz) / c.w;  // the chord over the size: about the angle's share for a small storm
    if(apart > 2.5f)
      continue;
    float profile = (apart < 0.35f ? 1.f : (0.35f * 0.35f) / (apart * apart)) * saturate((2.5f - apart) * 2.f);
    float twist = -cyclone_twist[i >> 2][i & 3] * weight * profile;
    float s = sin(twist);
    float co = cos(twist);
    d = d * co + cross(c.xyz, d) * s + c.xyz * dot(c.xyz, d) * (1.f - co);
    if(apart < 0.4f)
      {
      float grow = 0.5f + 0.9f * height;
      float seen = apart * (1.f + 0.4f * (fbm(d * 40.f + 5.3f, 2) - 0.375f));
      eye = min(eye, lerp(1.f, smoothstep(0.06f * grow, 0.10f * grow, seen), weight));
      float ring = (seen - 0.115f * grow) / 0.07f;
      float in_wall = weight * exp(-ring * ring);
      wall = max(wall, 0.35f * in_wall);
      if(in_wall > wallness)
        {
        wallness = in_wall;
        inward = normalize(c.xyz - d * dot(d, c.xyz) + 1e-6f);
        }
      }
    float rise = smoothstep(0.12f, 0.2f, apart);
    float fall = smoothstep(0.45f, 0.7f, apart);
    wall = max(wall, 0.45f * weight * rise * (1.f - fall));
    if(apart > 0.13f && apart < 1.65f)
      {
      // The warped azimuth makes two curved rainbands outside the eye.
      // Fade them out before the cyclone merges into the nearby weather.
      float3 axis = abs(c.y) < 0.9f ? float3(0.f, 1.f, 0.f) : float3(1.f, 0.f, 0.f);
      float3 east = normalize(cross(axis, c.xyz));
      float2 azimuth = float2(dot(d, east), dot(d, cross(c.xyz, east)));
      float2 bearing = azimuth * rsqrt(max(dot(azimuth, azimuth), 1e-10f));
      float arm = smoothstep(0.39f, 0.91f, bearing.x * bearing.x - bearing.y * bearing.y);
      float band = smoothstep(0.13f, 0.32f, apart) * (1.f - smoothstep(0.92f, 1.65f, apart));
      wall = max(wall, 0.33f * weight * arm * band);
      }
    inner = max(inner, weight * exp(-apart * apart));
    }
  return d;
  }

// the storms a ray through the layer may meet (D2, 2026-11-18), worked out once for the ray instead of each step
// looking at all of them: its places on the unit sphere lie on the great circle's arc from first to last; a storm
// is kept when that arc comes within its reach (2.5 sizes, as in storms()) plus how far the storms kept before it
// may have moved a place (a turn about a storm's centre moves a place within its reach at most twice that far)
uint storms_near_ray(float3 first, float3 last)
  {
  uint mask = 0u;
  float moved = 0.f;
  float3 across = cross(first, last);
  float wide = length(across);
  float3 n = wide > 1e-6f ? across / wide : 0.f;
  [loop]
  for(int i = 0; i < min((int)cyclone_count, cyclones_most); ++i)
    {
    float4 c = cyclone_at[i];
    float nearest = min(length(first - c.xyz), length(last - c.xyz));
    if(wide > 1e-6f)
      {
      float3 onto = c.xyz - n * dot(c.xyz, n);
      float on = length(onto);
      if(on > 1e-6f)
        {
        float3 q = onto / on;
        if(dot(cross(first, q), n) >= 0.f && dot(cross(q, last), n) >= 0.f)
          nearest = min(nearest, length(q - c.xyz));
        }
      }
    if(nearest < 2.5f * c.w + moved)
      {
      mask |= 1u << i;
      moved += 5.f * c.w;
      }
    }
  return mask;
  }

float3 storm_place(float3 dir, float height, float wind_angle, float scale, float3 seed)
  {
  float3 region = blown(dir, wind_angle * (cloud_wind_low + cloud_wind_high) * 0.5f);
  float3 q = region * 3.f + seed;
  float3 warp = float3(fbm(q, 4), fbm(q + 11.f, 4), fbm(q + 23.f, 4));
  float grow = 1.f + cloud_size_var * (fbm(region * 1.5f + seed + 31.f, 2) - 0.375f) / 0.375f;
  return blown(dir, wind_angle * lerp(cloud_wind_low, cloud_wind_high, height)) *
         (scale * grow) + seed + warp * 3.5f + float3(0.f, height * 0.4f, 0.f);
  }

// a storm's cloud at p (from the planet's centre, the world's axes) by its large shape alone, for the shadow it casts:
// what the step's density is, in two octaves instead of five
float storm_density(float3 p, float bottom, float top, float kind, float tower, float3 seed, float edge,
                    float wind_angle, float scale, float weather_shift)
  {
  float distance_to_centre = length(p);
  if(distance_to_centre < bottom || distance_to_centre > top)
    return 0.f;
  float height = (distance_to_centre - bottom) / (top - bottom);
  float3 d = normalize(object_rows[9].xyz * p.x + object_rows[10].xyz * p.y + object_rows[11].xyz * p.z);
  float eye = 1.f, wall = 0.f, inner = 0.f, wallness = 0.f;
  float3 inward = 0.f;
  d = storms(d, kind, height, eye, wall, inner, wallness, inward, all_storms);
  if(height * tower >= 1.f && inner < 0.3f)
    return 0.f;
  float3 place = storm_place(d, height, wind_angle, scale, seed);
  float stormy = saturate(inner * 1.5f);
  float shape = fbm_head(place) + 0.11f - (edge + weather_shift * stormy) + wall;  // the last three octaves' mean
  float low = min(height * tower, 1.f);
  float h = lerp(low, height, stormy);
  float density = saturate(shape * 2.5f);
  return density * density * saturate(h * 5.f) * saturate((1.f - h) * 2.5f) * eye;
  }

// the clouds along the ray, premultiplied; none (0) where the ray misses them, so the aurora may still be drawn
// the weather (design v2) at a place of the planet: -1 clear .. 1 overcast. A slow turn for the planet's size (R/L
// under 0.3): clouds over the day side about the point under the star, held to the ground (ground_dir); a faster one:
// bands by latitude and patches drifting with the wind (middle_dir, the place blown)
float weather_for(float rossby, float3 ground_dir, float3 middle_dir, float3 seed, float3 sun_model)
  {
  if(rossby < 0.3f)
    return 2.f * smoothstep(-0.2f, 0.8f, dot(ground_dir, sun_model)) - 1.f;
  float latitude = degrees(asin(clamp(middle_dir.y, -1.f, 1.f)));
  float period = rossby <= 4.f ? 50.f : 100.f / (rossby * 0.5f);
  float band = cos(latitude / period * 6.2831853f) * (1.f - 0.7f * smoothstep(60.f, 85.f, abs(latitude)));
  float patch = (fbm(middle_dir * max(rossby * 1.5f, 1.5f) + seed + 57.f, 2) - 0.375f) / 0.375f;
  return clamp(0.5f * band + 0.5f * patch, -1.f, 1.f);
  }

// the weather by the planet's R/L; once its day is read, the pattern of the R/L from the kind's median goes over into
// the day's over 4 s (C19, 2026-11-18), as the storms come in
float weather_at(float3 ground_dir, float3 middle_dir, float3 seed, float3 sun_model)
  {
  float now = weather_for(cloud_kind_rossby, ground_dir, middle_dir, seed, sun_model);
  if(cloud_weather_fade >= 1.f)
    return now;
  return lerp(weather_for(cloud_rossby_before, ground_dir, middle_dir, seed, sun_model), now, cloud_weather_fade);
  }

// Reconstruct distance once, before marching. A valid scene hit takes
// precedence over the mean sphere, including in valleys below datum.
float scene_limit(float depth, float3 ray, float3 centre, float planet)
  {
  float4 dir = frame_rows[269] * ray.x + frame_rows[270] * ray.y + frame_rows[271] * ray.z;
  float denom = dir.z - depth * dir.w;
  if(depth > 0.f && abs(denom) > 1e-12f)
    {
    float hit = (depth * frame_rows[272].w - frame_rows[272].z) / denom;
    if(hit > 0.f) return hit;
    }
  float along = dot(ray, centre);
  float3 aside = centre - ray * along;
  float chord2 = planet * planet - dot(aside, aside);
  if(along > 0.f && chord2 >= 0.f)
    return max(0.f, along - sqrt(chord2));
  return 1e18f;
  }

// The mean-radius sphere is a fallback occluder, not a terrain depth.
// A clear pixel can see past its tangent into the sky above a valley.
// Only the receding half of a cloud shell needs this correction.
struct cloud_limb
  {
  float limit;
  float far_visibility;
  float grazing;
  };

cloud_limb cloud_horizon(float3 ray, float3 centre, float planet, float depth, float limit)
  {
  cloud_limb limb = {limit, 1.f, 0.f};
  float eye = length(centre);
  float low = 1.f - smoothstep(0.008f, 0.035f, (eye - planet) / planet);
  if(low <= 0.f) return limb;

  float tangent2 = max((eye - planet) * (eye + planet), 0.f);
  float tangent = sqrt(tangent2);
  float elevation = (tangent - dot(ray, centre)) / max(eye, 1.f);
  // Bound the uncertainty of the datum by a small relief envelope.
  // Its angular size shrinks with altitude. Never override a depth hit.
  float relief = min(0.0025f * planet, 3500.f);
  float margin = (sqrt(tangent2 + relief * (2.f * planet - relief)) - tangent) / planet;
  float grace = max(1e-6f, low * margin);
  if(depth == 0.f && elevation > -grace)
    {
    limb.limit = 1e18f;
    limb.far_visibility = smoothstep(-grace, 0.f, elevation);
    }
  limb.grazing = low * (1.f - smoothstep(0.f, 0.17f, elevation));
  return limb;
  }

// Signed sine of the star's elevation above the curved horizon.
// Smooth over the finite stellar disk and the angular footprint of one
// march step so individual sample points cannot stencil hard shadow bands.
float solar_visibility(float sun_mu, float sample_radius, float planet, float step_m)
  {
  float ratio = saturate(planet / max(sample_radius, 1.f));
  float horizon = sqrt(max(1.f - ratio * ratio, 0.f));
  float penumbra = max(0.018f, min(0.16f, 0.9f * step_m / max(sample_radius, 1.f)));
  return smoothstep(-penumbra, penumbra, sun_mu + horizon);
  }

// Two staggered grids. The second mixes small fragments with additional
// clouds. Bounds are softened inside each cell so their faces stay invisible.
float cumulus_lobe(float3 position, float3 up, float height, float threshold, float gathering, bool secondary)
  {
  float3 key = floor(position);
  float pick = hash(key + 11.7f);
  float occupancy = pick - threshold + (gathering - 0.5f) * 0.44f;
  if(occupancy <= 0.f)
    return 0.f;

  float growth = hash(key + 73.1f);
  float tower = smoothstep(0.55f, 0.89f, growth);
  float peak = lerp(0.42f, 1.f, sqrt(growth) * (0.82f + 0.18f * gathering));
  float width = lerp(0.46f, 0.32f, tower) * lerp(0.83f, 1.23f, hash(key + 35.1f));
  float fragment = secondary ? smoothstep(0.48f, 0.85f, growth) : 0.f;
  width *= lerp(1.f, 0.57f, fragment);
  peak *= lerp(1.f, 0.43f, fragment);
  if(height > peak)
    return 0.f;

  float3 drift = frac(growth * float3(7.7f, 19.3f, 31.7f)) * 2.f - 1.f;
  float3 tangent = drift - dot(drift, up) * up;
  tangent *= rsqrt(max(dot(tangent, tangent), 0.12f));
  float3 local = frac(position) - 0.5f;
  float z = height / peak;
  float3 relative = local - drift * 0.076f - tangent * (0.10f * z * growth);
  // A shared condensation base feeds several asymmetric rising turrets.
  // Shape ratios are artistic, following WMO Cumulus morphology.
  float3 q = relative / width;
  float axial = dot(q, tangent);
  float basal = max(0.f, z - 0.13f) / lerp(0.52f, 0.35f, tower);
  float body = 1.f - dot(q, q) + 0.32f * axial * axial - basal * basal;
  float3 crosswind = cross(up, tangent);
  float3 apex = q - tangent * (0.28f * growth) + crosswind * (0.32f * (pick - 0.5f));
  float rise = (z - 0.52f) / 0.48f;
  float plume = 1.f - dot(apex, apex) * lerp(1.65f, 2.45f, tower) - rise * rise;
  body = max(body, plume);
  float3 shoulder = q + tangent * 0.60f - crosswind * 0.21f;
  float side_z = (z - 0.31f) / (0.31f + 0.23f * pick);
  body = max(body, 1.f - 3.2f * dot(shoulder, shoulder) - side_z * side_z);
  float3 bud = q - crosswind * 0.53f - tangent * 0.16f;
  float bud_z = (z - 0.36f) / (0.23f + 0.19f * growth);
  body = max(body, 1.f - 4.6f * dot(bud, bud) - bud_z * bud_z);

  float from_face = 0.5f - max(abs(local.x), max(abs(local.y), abs(local.z)));
  float boundary = smoothstep(0.f, 0.07f, from_face);
  float mass = lerp(0.65f, 1.f, smoothstep(0.18f, 0.72f, growth));
  return max(0.f, min(body, occupancy * 2.8f)) * boundary * mass;
  }

float cumulus_density(float3 cell, float3 up, float height, float height_scale, float threshold, float detail, float footprint)
  {
  if(height <= 0.f || height >= height_scale)
    return 0.f;
  float z = height / height_scale;
  cell += 0.67f * sin(cell.yzx * 0.73f + float3(1.7f, 4.f, 7.3f))
        + 0.32f * sin(cell.zxy * 1.31f + float3(4.2f, 2.f, 8.f));
  float gathering = noise(cell * 0.24f + 8.3f);
  // Coherent turbulence deforms the same world-space cell at every LOD.
  // Only erosion and edge filtering below depend on the ray footprint.
  float3 curl = cell * 3.8f + up * (z * 2.5f);
  cell += (float3(noise(curl), noise(curl + 14.3f), noise(curl + 32.1f)) - 0.5f) * 0.32f;
  float hull = max(cumulus_lobe(cell, up, z, threshold, gathering, false),
                   cumulus_lobe(cell + 0.5f, up, z, threshold + 0.10f, gathering, true));
  if(hull <= 0.f)
    return 0.f;
  // Erode the outer volume at two scales. Preserve the dense interior and
  // fade the finer scale when the projected footprint can no longer resolve it.
  float3 shape = cell + z * float3(0.48f, 1.1f, 0.36f);
  float lobes = noise(shape * 3.4f + float3(13.4f, 2.6f, 6.7f));
  float fine_weight = 1.f - smoothstep(0.032f, 0.095f, footprint);
  float small = fine_weight > 0.f ? noise(shape * 8.8f + 29.f) : 0.5f;
  float erosion = 0.085f + detail * (0.48f * (1.f - lobes) + 0.46f * fine_weight * (0.5f - small));
  if(footprint < 0.04f)
    erosion += detail * 0.24f * (0.5f - noise(shape * 23.f)) * (1.f - smoothstep(0.012f, 0.04f, footprint));
  float feather = lerp(0.16f, 0.39f, smoothstep(0.033f, 0.17f, footprint));
  return smoothstep(0.f, feather, hull - erosion) * smoothstep(0.006f, 0.032f, z);
  }

// Weather systems are sampled in the planet's rotating frame. Integer
// harmonics close the bands across the longitude seam.
float3 cloud_regions(float3 region, float3 seed, float weather)
  {
  float3 offset = seed * 0.19f;
  float moisture = 0.74f * noise(region * 3.8f + offset)
                 + 0.26f * noise(region * 11.f + offset + 27.f) + 0.08f * weather;
  if(moisture <= 0.30f) return 0.f;
  float overcast = 0.82f * smoothstep(0.57f, 0.77f, moisture);
  float cumulus = smoothstep(0.39f, 0.66f, moisture);
  float lat = region.y;
  // Even the widest band cannot reach these latitudes.
  if(abs(lat) > 0.8281f) return float3(overcast, 0.f, cumulus);
  float phase = atan2(region.z, region.x + 1e-8f) + seed.y * 0.21f + (lat < 0.f ? seed.z * 0.23f : 0.f);
  float band_lat = 0.42f + 0.20f * sin(2.f * phase + 1.4f * sin(3.f * phase)) + 0.058f * sin(8.f * phase);
  float separation = abs(abs(lat) - band_lat);
  float width = lerp(0.064f, 0.15f, noise(region * 8.f + offset + 12.f));
  float front = (1.f - smoothstep(0.017f, width, separation))
              * smoothstep(0.30f, 0.53f, moisture);
  return float3(overcast, front, cumulus);
  }

float sheet_density(float3 cell, float height, float layer_height, float front, float scale, float footprint)
  {
  if(height <= 0.f || height >= layer_height)
    return 0.f;
  float z = height / layer_height;
  float3 stretch = float3(0.80f, lerp(1.0f, 2.8f, front), 0.80f);
  float3 weather_cell = cell * scale * stretch;
  float coarse = noise(weather_cell * 0.50f + float3(9.f, z * 1.6f, 13.f));
  float detail = noise(weather_cell * 1.35f + float3(23.f, 3.5f * z, 17.f));
  // Local holes break the broad deck when viewed from nearby.
  float breakup = noise(cell * 0.27f * stretch + 95.f);
  float resolved = 1.f - smoothstep(0.12f, 0.55f, footprint);
  float mass = smoothstep(0.34f, 0.67f, coarse * 0.77f + detail * 0.23f + 0.16f * front);
  mass *= lerp(0.72f, smoothstep(0.36f, 0.65f, breakup), resolved);
  return mass * smoothstep(0.01f, 0.17f, z) * (1.f - smoothstep(0.62f, 1.f, z));
  }

float deck_density(float3 cell, float3 up, float height, float cumulus_height, float cutoff, float detail,
                   float sheet_weight, float sheet_height, float front, float sheet_scale, float footprint)
  {
  float puffs = sheet_weight < 1.f ? cumulus_density(cell, up, height, cumulus_height, cutoff, detail, footprint) : 0.f;
  float sheet = sheet_weight > 0.f ? sheet_density(cell, height, sheet_height, front, sheet_scale, footprint) : 0.f;
  return lerp(puffs, sheet, sheet_weight);
  }

float4 clouds_along(ps_in input, float3 ray, float3 centre, cloud_limb limb)
  {
  if(lower_clouds_off > 0.5f) return 0.f;
  float limit = limb.limit;
  float planet = frame_rows[126].x;
  if(clear_cloud_radius > 0.f && abs(planet - clear_cloud_radius) < 4.f) return 0.f;
  // this planet's kind known: its clouds, coming in over cloud_kind_weight; any other planet the clouds above
  float kind = abs(planet - cloud_kind_radius) < 4.f ? cloud_kind_weight : 0.f;
  float layer_cover = lerp(cloud_cover, cloud_kind_cover, kind);
  float layer_opacity = lerp(cloud_opacity, cloud_kind_opacity, kind);
  float layer_detail = lerp(cloud_detail, cloud_kind_detail, kind);
  float3 tint = lerp(float3(1.f, 1.f, 1.f), float3(cloud_tint_r, cloud_tint_g, cloud_tint_b), kind);
  float bottom = planet * (1.f + lerp(cloud_bottom, cloud_kind_bottom, kind));
  float top = planet * (1.f + lerp(cloud_top, cloud_kind_top, kind));

  if(top <= bottom || layer_opacity <= 0.f || limit <= 8.f) return 0.f;
  float along = dot(ray, centre);
  float3 aside = centre - ray * along;
  float miss = dot(aside, aside);
  if(miss >= top * top)
    return 0.f;
  float half_top = sqrt(top * top - miss);
  float enter = max(along - half_top, 0.f);
  float leave = min(along + half_top, limit);
  if(leave <= enter) return 0.f;
  float inner_chord = sqrt(max(bottom * bottom - miss, 0.f));

  float x_scale = length(float3(frame_rows[269].x, frame_rows[270].x, frame_rows[271].x));
  float across = 2.f * planet / max(length(centre), planet) * x_scale * cloud_view_width * 0.5f;
  float shown = smoothstep(cloud_hide_px, cloud_full_px, across);
  // out of the edge the layer stands as thin as its height on the screen, a pixel or two of the half size picture whose
  // lumps flickered as the ship moved, while the disc's middle stayed still (2026-11-08): none there while it is that thin,
  // and on the disc less near the edge, where the rays go through the layer edge on
  float pixels_a_metre = across / (2.f * planet);
  float edge_kept = smoothstep(cloud_edge_hide_px, cloud_edge_full_px, (top - bottom) * pixels_a_metre);
  float from_edge = (bottom - sqrt(miss)) * pixels_a_metre;
  shown *= lerp(edge_kept, 1.f, saturate(from_edge / cloud_edge_band_px));
  if(shown <= 0.f)
    return 0.f;
  // the game's own fade of its atmosphere's shell: on the way in the clouds faded out for a moment with it, where the
  // game changes the planet's detail (2026-11-08, about 8.3 Mm out)
  float game_fade = cloud_game_fade >= 0.5f ? frame_rows[126].z : 1.f;
  if(cloud_debug >= 1.5f)
    return float4(0.8f * (1.f - saturate(frame_rows[126].z)), 0.8f * saturate(frame_rows[126].z), 0.f, 0.8f);
  if(cloud_debug >= 0.5f)
    return float4(0.6f, 0.f, 0.6f, 0.6f);

  // near and far are the same shape: from afar only fewer steps and no fine shape, which is out of its reach there
  // anyway, so nothing jumps where they meet. Whole steps: a blend of their count changes the grain, not the clouds
  float eye_height = length(centre) / planet - 1.f;
  float near_weight = cloud_mode >= 1.5f ? 0.f : cloud_mode >= 0.5f ? 1.f : 1.f - smoothstep(cloud_near_from, cloud_near_to, eye_height);
  float3 seed = frac(planet / float3(977.f, 1543.f, 2111.f)) * 50.f;
  float inverse_square = 1.f / dot(object_rows[9].xyz, object_rows[9].xyz);
  float3 sun = -frame_rows[290].xyz;
  float edge = 0.62f - 0.3f * layer_cover;

  float wind_angle = (seed.x > 25.f ? 1.f : -1.f) * cloud_wind_seconds / planet;
  float mean_angle = wind_angle * (cloud_wind_low + cloud_wind_high) * 0.5f;
  float tower = cyclone_count > 0.5f && kind > 0.f ? max(cyclone_tower, 1.f) : 1.f;
  float3 sun_model = object_rows[9].xyz * sun.x + object_rows[10].xyz * sun.y + object_rows[11].xyz * sun.z;
  sun_model *= rsqrt(max(dot(sun_model, sun_model), 1e-12f));
  float shape_scale = lerp(7.f, cloud_kind_scale > 0.f ? cloud_kind_scale : 7.f, kind);
  float depth_m = (top - bottom) / tower;
  float cell_size = max(100.f, min(cloud_detail_size, 0.22f * (cloud_top - cloud_bottom) * planet));
  // Keep the horizontal footprint proportional to the resolved deck depth.
  // Limit frequency for grazing rays and retain the original large-deck scale.
  float legacy_scale = clamp(planet / (8.5f * cell_size), 18.f, 185.f);
  float cumulus_scale = max(legacy_scale, min(planet / (1.62f * depth_m), 1024.f));
  float cumulus_height = clamp(0.73f * planet / (cumulus_scale * (top - bottom)), 0.14f, 1.f);
  float dome = cloud_kind_lean > 0.f ? kind : 0.f;  // how much the lumps' own heights have come in
  float regional = saturate(cloud_weather * 5.f);
  float sheet_scale = min(1.f, 68.f / cumulus_scale);

  // along the ray the place on the screen and the place in the planet's frame change in proportion to t: worked out
  // once for the ray, each step only adds
  float3 turned_ray = (object_rows[9].xyz * ray.x + object_rows[10].xyz * ray.y + object_rows[11].xyz * ray.z) * inverse_square;
  float3 turned_centre = (object_rows[9].xyz * centre.x + object_rows[10].xyz * centre.y + object_rows[11].xyz * centre.z) * inverse_square;
  uint near_storms = kind > 0.f ? storms_near_ray(normalize(turned_ray * enter - turned_centre), normalize(turned_ray * leave - turned_centre)) : 0u;
  // Cull only against the world-space maximum of the occupied layer.
  // The local weather can vary anywhere along this ray.
  if(near_storms == 0u)
    {
    float crown = lerp(bottom, top, max(cumulus_height, 0.57f * step(1e-5f, regional)));
    if(miss >= crown * crown)
      return 0.f;
    half_top = sqrt(crown * crown - miss);
    enter = max(enter, along - half_top);
    leave = min(leave, along + half_top);
    if(leave <= enter)
      return 0.f;
    }

  float relative_end = leave - along;
  float end_coord = min(relative_end + inner_chord, 0.f) + max(relative_end - inner_chord, 0.f);
  float half_path = max(half_top - inner_chord, 0.01f);
  float least_steps = max(1.f, cloud_mode >= 1.5f ? cloud_far_steps : 1.45f * cloud_steps);
  float cells_crossed = half_path * cumulus_scale / planet;
  float extra = cloud_mode >= 1.5f ? 0.f : 0.65f * smoothstep(3.f, 14.f, cells_crossed);
  float budget = min((float)march_steps_most, max(cloud_max_steps * (1.f + extra), least_steps + 2.f));
  float cell_step = 0.32f * planet / max(cumulus_scale, shape_scale * 3.f);
  float halves = 2.f - smoothstep(0.f, 0.65f * depth_m, planet - sqrt(miss));
  // A clear valley ray can cross both halves even below mean datum.
  if(enter < along - inner_chord && leave > along + inner_chord)
    halves = 2.f;
  float stride = max(min(half_path / least_steps, cell_step), halves * half_path / max(budget - 2.f, 1.f));
  // the air between: from under the layer a ray low over the horizon went through clouds 100 km and more away as dense
  // as those overhead, and ended at the outline of the game's hazy far ground in a sharp line (2026-11-09). Far ones
  // cover less, as in the game's own haze; from a layer's height over it up the same as before, and from orbit
  float height_of_eye = (length(centre) - bottom) / (top - bottom);
  float hazed = cloud_haze > 0.f ? 1.f - smoothstep(0.75f, 2.4f, height_of_eye) : 0.f;
  float haze_length = max(cloud_haze, 1e-6f) * planet * lerp(1.f, 0.83f, near_weight);
  // Below the deck the first occupied point is on the receding side.
  // Relax sampling smoothly only when even the nearest cloud loses over
  // 90% of its contrast. Keep the lattice origin and world field fixed.
  float base_distance = max(0.f, along + inner_chord);
  float obscured = smoothstep(2.4f, 4.8f, base_distance / haze_length) *
                   smoothstep(0.f, 0.25f, -height_of_eye) * hazed * limb.grazing;
  if(near_storms == 0u)
    stride = max(stride, min(half_path / 14.f, stride * (1.f + 2.f * obscured)));
  // Remove the inner gap without resetting the lattice at the camera or
  // at scene depth. Zero is the inner boundary on both sides of the layer.
  float relative = enter - along;
  float start_coord = min(relative + inner_chord, 0.f) + max(relative - inner_chord, 0.f);
  if(end_coord <= start_coord) return 0.f;
  int first_bin = (int)floor(start_coord / stride);

  // a different start at each pixel turns the bands of the steps into a fine grain. Blue noise: a hash of the pixel's
  // place gave clumps of specks on a wide target, interleaved gradient noise fine slanting stripes where the steps are
  // long (2026-11-07, at the horizon), moved each frame they stayed without a temporal anti-aliasing, as in the game's own
  float start = frac(blue_noise.Load(int3(uint2(input.pos.xy) & 63u, 0)) + cloud_noise_shift);
  // Jitter is limited to a fixed bin; it never repositions the density field.
  const float jitter_strength = 0.52f;
  float3 light = 0.f;
  float clear = 1.f;
  float sheet_cover = 0.f;
  // a storm's own shadow (two looks toward the sun, each a storm_density with the storms in it) changes little from
  // one step to the next: looked at on every other cloudy step in a storm, held between (D2, 2026-11-18)
  float local_column = 0.f;
  float local_range = max(100.f, min(0.18f * depth_m, 2000.f));
  float own_held = 1.f;
  int own_age = 2;
  float cutoff_bias = 0.36f - 0.7f * 0.46f + 0.25f * (cloud_detail_gap - 0.14f);
  float3 cell_sun = blown(sun_model, mean_angle);
  float backlight = smoothstep(0.62f, 0.98f, dot(ray, sun * rsqrt(max(dot(sun, sun), 1e-12f))));
  float pixel_angle = 2.f * cloud_pixel / max(x_scale * cloud_view_width, 1.f);
  float sun_step = min(top - bottom, 1.6f * planet / cumulus_scale);

  [loop]
  for(int i = 0; i < march_steps_most; ++i)
    {
    int bin = first_bin + i;
    float bin_begin = bin * stride;
    if(bin_begin >= end_coord) break;
    float lo = max(start_coord, bin_begin);
    float hi = min(end_coord, bin_begin + stride);
    float step_length = max(hi - lo, 0.f);
    float through = step_length / (top - bottom);
    float fraction = lerp(0.5f, frac(start + 0.618034f * bin), jitter_strength);
    float sample_coord = clamp(bin_begin + stride * fraction, lo, hi);
    // Negative bins belong to the near half; no occupied sample spans the gap.
    float rel_t = sample_coord + (bin < 0 ? -inner_chord : inner_chord);
    float t = clamp(along + rel_t, enter, leave);
    float3 from_centre = ray * t - centre;
    float distance_to_centre = length(from_centre);
    float height = saturate((distance_to_centre - bottom) / (top - bottom));
    float3 ground_dir = normalize(turned_ray * t - turned_centre);
    float eye = 1.f;
    float wall = 0.f;
    float inner = 0.f;
    float wallness = 0.f;
    float3 inward = 0.f;
    float3 dir = storms(ground_dir, kind, height, eye, wall, inner, wallness, inward, near_storms);
    float stormy = saturate(inner * 1.5f);
    float storm_weight = smoothstep(0.06f, 0.27f, max(wall, 0.37f * inner));
    if(storm_weight <= 0.f && height >= max(cumulus_height, 0.57f * step(1e-5f, regional)))
      continue;
    // Evaluate the regional profile at the sample, never at the observer or
    // an intersection chosen per camera ray.
    float3 cell_dir = blown(dir, mean_angle);
    float weather = cloud_weather > 0.f && kind > 0.f ? weather_at(ground_dir, cell_dir, seed, sun_model) : 0.f;
    float weather_shift = cloud_weather * weather * kind;
    float3 regions = 0.f;
    [branch] if(regional > 0.f)
      regions = cloud_regions(cell_dir, seed, weather);
    float front = regions.y;
    float sheet_weight = saturate(max(regions.x, front) * 1.35f) * regional;
    float availability = lerp(1.f, max(0.70f * regions.z, max(regions.x, front)), regional);
    if(availability <= 0.f && storm_weight <= 0.f)
      continue;
    float sheet_height = lerp(0.31f, 0.57f, front);
    float deck_height = lerp(cumulus_height, sheet_height, sheet_weight);
    float cutoff = clamp(cutoff_bias + 0.7f * (edge - weather_shift), 0.23f, 0.62f);
    cutoff += regional * lerp(0.33f, 0.14f, regions.z);
    float3 cell = cell_dir * cumulus_scale + seed;
    float footprint = max(t * pixel_angle, stride * 0.28f) * cumulus_scale / planet;
    footprint = max(footprint, 0.095f * t / max(cloud_detail_range, 1.f));
    float density = 0.f;
    float profile_height = height / deck_height;
    if(storm_weight < 1.f)
      density = deck_density(cell, cell_dir, height, cumulus_height, cutoff, layer_detail, sheet_weight, sheet_height, front, sheet_scale, footprint);
    if(storm_weight > 0.f)
      {
      // Keep established storm structure, blending through its outer edge.
      float3 place = storm_place(dir, height, wind_angle, shape_scale, seed);
      float offset = -(edge - weather_shift * (1.f - stormy)) + wall;
      float head = fbm_head(place);
      float shape = 0.f;
      // The remaining octaves have known upper bounds. An empty sample
      // cannot affect density or the shape-dependent height below.
      [branch] if(head + 0.21875f + offset + 0.261f * inner > -1e-5f)
        {
        shape = fbm_tail(place, head) + offset;
        shape += (fbm(dir * 20.f + seed, 3) - 0.44f) * 0.6f * inner;
        }
      float sharpness = lerp(2.5f, cloud_detail_edge, 0.55f * layer_detail);
      float low = min(height * tower, 1.f);
      float reach = max(lerp(1.f, (0.3f + 0.7f * saturate(shape * 4.f)) * cloud_kind_lean,
                            dome * (1.f - stormy)), 1e-3f);
      profile_height = lerp(low, height, stormy) / reach;
      float profile = saturate(profile_height * 5.f) * saturate((1.f - profile_height) * 2.5f) / reach;
      if(tower > 1.f && height * tower >= 1.f && inner < 0.3f)
        profile = 0.f;
      float core = saturate(shape * sharpness);
      density = lerp(density, core * core * profile, storm_weight);
      }
    density *= eye;
    if(density > 0.001f)
      {
      // Scale the column by the actual depth of the compact cumulus, with
      // a cap so very shallow cells cannot become opaque sheets.
      float column_scale = lerp(lerp(1.12f, 1.35f, sheet_weight) / max(deck_height, 0.26f), lerp(tower, 1.f, stormy), storm_weight);
      float optical = lerp(availability, 1.f, storm_weight) * density * cloud_density * (1.28f + 1.05f * layer_detail) * through * column_scale;
      // Only nearby occupied samples soften visibility during a crossing.
      // Empty gaps at the same altitude remain clear.
      local_column += optical * (1.f - smoothstep(0.f, local_range, t));
      float taken = (1.f - exp(-optical)) * lerp(1.f, exp(-t / haze_length), hazed);
      if(bin >= 0) taken *= limb.far_visibility;
      float3 normal = from_centre / distance_to_centre;
      float sun_height = dot(normal, sun);
      float star_visible = solar_visibility(sun_height, distance_to_centre, planet, step_length);
      float day = saturate(sun_height * 0.85f + 0.15f) * star_visible;
      [branch] if(day > 0.f)
        {
        // the eyewall by the way it faces the sun: the far side of the eye bright, the near one shaded
        if(wallness > 0.001f)
          day *= 1.f - 0.5f * wallness + 0.8f * wallness * saturate(-dot(inward, sun_model) * 0.5f + 0.5f);
        // in a storm the clouds' own shadow: what lies toward the sun, a quarter and most of the layer's height along it
        float own = 1.f;
        if(inner > 0.05f)
          {
          if(own_age >= 2)
            {
            float span = top - bottom;
            float towards = storm_density(from_centre + sun * span * 0.25f, bottom, top, kind, tower, seed, edge - weather_shift, wind_angle, shape_scale, weather_shift) * 0.25f
                            + storm_density(from_centre + sun * span * 0.8f, bottom, top, kind, tower, seed, edge - weather_shift, wind_angle, shape_scale, weather_shift) * 0.55f;
            own_held = exp(-towards * 2.4f);
            own_age = 0;
            }
          ++own_age;
          own = lerp(1.f, own_held, saturate(inner * 4.f));
          }
        if(storm_weight < 1.f)
          {
          // Look up the same field toward the star, along its tangent
          // and through the cloud layer. Sampling every step avoids bands
          // from holding one shadow value across several density samples.
          float3 offset = (cell_sun - dot(cell_sun, cell_dir) * cell_dir) *
                          (sun_step * cumulus_scale / distance_to_centre);
          float dh = sun_step * sun_height / (top - bottom);
          float shadow_density = deck_density(cell + offset * 0.26f, cell_dir, height + dh * 0.26f,
                                             cumulus_height, cutoff, layer_detail, sheet_weight, sheet_height, front, sheet_scale, footprint);
          float cumulus = 1.f - sheet_weight;
          // A second probe catches the body behind a lit lobe.
          float farther = 0.f;
          if(cumulus > 0.01f && backlight > 0.01f)
            farther = cumulus_density(cell + offset * 0.64f, cell_dir, height + dh * 0.64f,
                                       cumulus_height, cutoff, layer_detail, footprint);
          float deck_shadow = exp(-6.3f * shadow_density - 3.5f * cumulus * backlight * farther);
          own = lerp(deck_shadow, own, storm_weight);
          }
        // Light reaching the base traverses more cloud than light at the rim.
        // Keep a cool diffuse floor and attenuate direct light on the underside.
        float base_shadow = (1.f - smoothstep(0.08f, 0.65f, profile_height)) *
                            smoothstep(0.04f, 0.42f, density);
        float below = 1.f - smoothstep(-0.2f, 0.20f, height_of_eye);
        float shade = lerp(0.53f, 1.35f, smoothstep(0.04f, 0.72f, profile_height));
        float base_fill = (1.f - sheet_weight) * (1.f - storm_weight) * below *
                          (1.f - smoothstep(0.05f, 0.32f, profile_height));
        shade = lerp(shade, 0.86f, base_fill);
        float transmitted = own * exp(-2.2f * base_shadow * lerp(0.65f, 1.f, below));
        float backlit_cumulus = backlight * (1.f - sheet_weight) * (1.f - storm_weight);
        float rim = 1.f + (0.62f + 1.35f * backlit_cumulus) *
                             (1.f - smoothstep(0.04f, 0.58f, density)) * transmitted;
        float3 diffuse = float3(0.095f, 0.135f, 0.205f) * (1.f - transmitted) *
                         lerp(1.f, 0.58f, backlit_cumulus);
        diffuse += (1.f - sheet_weight) * (1.f - storm_weight) * (1.f - transmitted) *
                   (float3(0.23f, 0.24f, 0.25f) + 0.08f * base_fill);
        light += clear * taken * day * shade * (transmitted * rim + diffuse);
        }
      else if(inner > 0.05f)
        {
        // Refresh as soon as the ray reaches the first lit sample.
        own_age = 2;
        }
      sheet_cover += clear * taken * sheet_weight;
      clear *= 1.f - taken;
      if(clear < 0.01f)
        break;
      }
    }

  // each gain comes in over a layer's height: from the floor up to the top none, above and under it the two
  float gain = lerp(lerp(cloud_under_gain, 1.f, smoothstep(0.f, 1.f, height_of_eye)), cloud_top_gain, smoothstep(1.f, 2.f, height_of_eye));
  float3 star = frame_rows[292].xyz;
  float strongest = max(max(star.r, star.g), max(star.b, 0.001f));
  star *= max(1.f, cloud_min_light / strongest);
  // Forward scattering makes cloud edges brighter when looking toward the star.
  // Limit the lobe to keep the result stable at the solar disc.
  float mu = clamp(dot(ray, sun * rsqrt(max(dot(sun,sun),1e-12f))), -1.f, 1.f);
  float g = 0.55f;
  float phase = (1.f - g * g) / pow(max(1.f + g * g - 2.f * g * mu, 0.1f), 1.5f);
  float silver = lerp(1.f, clamp(phase, 0.75f, 2.f), 0.5f * saturate(atmosphere_scatter));
  float3 colour = light * star * tint * cloud_light * frame_rows[90].y * gain * silver;
  // Suppress light leaking onto nearby cockpit geometry inside a deck.
  float foreground = smoothstep(8.f, 48.f, limit);
  float sheet_share = sheet_cover / max(1.f - clear, 1e-5f);
  float opacity = saturate(layer_opacity * (1.28f + 0.24f * (1.f - sheet_share)));
  float immersion = 1.f - exp(-3.f * local_column * opacity);
  float weight = foreground * game_fade * lerp(opacity, max(opacity, 0.94f), immersion) * shown;
  return float4(colour * weight, (1.f - clear) * weight);
  }

// the star's wind at the planet (aurora_star_wind in aurora.h): its activity by its class, read off the red and the
// blue over green of its light (one value per class in the game; a brown dwarf red or blue), times the light's level
// within 0.5..2 of 468. The storm's level already holds the wind's push (aurora_level, set on the CPU)
float aurora_star_wind()
  {
  float3 star = frame_rows[292].xyz;
  float red_over_green = star.r / max(star.g, 1e-6f);
  float blue_over_green = star.b / max(star.g, 1e-6f);
  float activity = red_over_green >= 1.5f || blue_over_green >= 1.3f ? 0.3f : red_over_green >= 1.038f ? 1.f
                   : red_over_green >= 1.022f ? 0.6f : red_over_green >= 1.0075f ? 0.5f : red_over_green >= 0.9925f ? 0.3f : 0.1f;
  return activity * clamp(sqrt(max(star.g, 0.f) / 468.f), 0.5f, 2.f);
  }

// one arc of curtains, across degrees from its middle (aurora_across), thick degrees thin (a few km: the sheet the
// particles come down in), its own brightness here 0..1: a bright part is wider and stands lower. Along it by u (the
// rays' scale, about 3 km a unit) dense rays, each arc its own (seed): one in each cell of two lattices, about 1 km
// and 2.5 km, somewhere in its cell and soft across. Each ray has its own strength, changing smoothly over 2..6 s and
// alike in its neighbours (a group about 10 km long changing in about 6 s); as strong as it is, a ray is brighter,
// reaches higher and comes down deeper, as harder particles do, so the curtain is uneven at its foot and at its top;
// above its foot it fades up and ends softly. Between them a faint sheet low down, as strong as the group
float aurora_arc(float across, float thick, float thick_least, float h, float bright, float u, float2 ring, float u_period, float seed,
                 float time)
  {
  // widened to the step across it (or a ray would miss it), it is as much dimmer: its light stays a thin curtain's
  // (before 2026-11-16 a far one gave tens of times too much, a bright smooth band seen from orbit)
  float sheet_thick = thick * (0.7f + 0.6f * bright);
  float wide = max(sheet_thick, thick_least);
  float conserve = sheet_thick / wide;
  float sheet_across = exp(-pow(across / wide, 2.f));
  if(sheet_across < 0.002f)
    return 0.f;
  // round the oval without a seam: the group's noise on the ring (u's circle), the cells' hashes by their number
  // wound round the oval's whole number of cells (u_period)
  float group = saturate((noise(float3(ring * 0.35f + seed, time * 0.15f)) - 0.3f) * 2.2f);
  float base = 0.06f + 0.08f * (1.f - bright);
  float length_scale = 0.6f * (0.7f + 0.6f * bright);
  float light = 0.f;
  [unroll]
  for(int lattice = 0; lattice != 2; ++lattice)
    {
    float cells = lattice == 0 ? 3.f : 1.2f;
    float weight = lattice == 0 ? 1.f : 0.6f;
    float own = seed + (lattice == 0 ? 0.f : 31.f);
    float x = u * cells;
    float first_cell = floor(x);
    [unroll]
    for(int d = -1; d != 2; ++d)
      {
      float cell = first_cell + d;
      float total = u_period * cells;
      float named = cell - total * floor(cell / total);  // the cell's number round the oval
      // one hash for the cell, its other values drawn from it
      float drawn = hash(float3(named, own, 1.f));
      float rate = 0.17f + 0.33f * frac(drawn * 7.13f);
      // the noise at a whole cell and seed: only along the time, between two of its values
      float when = time * rate;
      float at = floor(when);
      float f = when - at;
      float changing = lerp(hash(float3(named, own + 7.f, at)), hash(float3(named, own + 7.f, at + 1.f)), f * f * (3.f - 2.f * f));
      float strength = saturate(0.6f * saturate((changing - 0.3f) * 2.2f) + 0.65f * group - 0.1f);
      float middle = cell + 0.2f + 0.6f * drawn;
      float width = 0.4f + 0.3f * frac(drawn * 13.71f);
      float foot = base - 0.07f * strength + 0.04f * (frac(drawn * 29.37f) - 0.5f);
      float reach = length_scale * (0.15f + 1.1f * strength);
      float above = h - foot;
      float along = saturate(above / 0.02f) * exp(-max(above, 0.f) / (0.5f * reach)) * saturate((foot + reach - h) / (0.3f * reach));
      light += weight * exp(-pow((x - middle) / width, 2.f)) * along * (0.1f + strength);
      }
    }
  float sheet = saturate((h - base) / 0.03f) * exp(-max(h - base, 0.f) / 0.1f) * 0.12f * group;
  return conserve * sheet_across * (light * 0.45f + sheet);
  }

// how far across an arc whose middle lies at magnetic latitude centre the point at north is, degrees, with the arc's
// own local folds, each arc its own (seed): a fine wiggle across it, about 20 along the oval, changing in about two
// seconds and drifting along it, 1.5 times sway (degrees) at most; and curls, where the arc winds into an S about
// a vortex: one of 12 cells round the oval holds one at a time, about a third of them in a quiet sky to 70% in a
// substorm, each growing and fading over 16 seconds, at most 2.5 radians round within twice sway. dance
// 0 keeps the arc still
float aurora_across(float north, float centre, float angle, float seed, float sway, float time, float dance)
  {
  float n = north - centre;
  if(dance <= 0.f)
    return n;
  float amount = 0.5f + 0.5f * saturate(dance);
  // the wiggle drifts along the oval: its noise on the circle turned with the time, so it has no seam at noon
  float a = angle - time * 0.25f / 3.2f;
  n -= amount * 1.5f * sway * (noise(float3(float2(cos(a), sin(a)) * 3.2f, seed + time * 0.4f)) * 2.f - 1.f);
  // twelve cells round the oval from noon (atan2's seam, where nothing shows), numbered 0..11 round it
  float c = (angle + 3.141593f) * 1.90986f;
  float cell = floor(c);
  float named = cell - 12.f * floor(cell / 12.f);
  float when = time / 16.f + hash(float3(named, seed, 3.f));
  float3 k = float3(named, floor(when), seed);
  if(hash(k) > 0.25f + 0.45f * saturate(dance))
    return n;
  // the vortex's middle along the cell and across the arc; along in degrees on the sphere at the arc's colatitude
  float middle = (hash(k + 2.f) - 0.5f) * sway;
  float2 p = float2((c - cell - 0.3f - 0.4f * hash(k + 1.f)) / 1.90986f * sin(radians(90.f - centre)) * 57.29578f, n - middle);
  float r = 2.f * sway;
  float turn = (hash(k + 3.f) > 0.5f ? 1.f : -1.f) * (1.f + 1.5f * saturate(dance)) * amount * sin(3.14159f * frac(when))
               * exp(-dot(p, p) / (r * r));
  return p.x * sin(turn) + p.y * cos(turn) + middle;
  }

// where along the oval an arc lights at all, 0..1: parts of it go dark, more of them as gaps is higher (0.38 about a
// quarter, 0.52 about a half); each arc its own (seed), drifting over minutes, faster in a substorm
float aurora_lit(float2 circle, float seed, float gaps, float time, float dance)
  {
  return smoothstep(gaps, gaps + 0.12f, noise(float3(circle * 3.f + seed, time * (0.02f + 0.1f * dance))));
  }

// the aurora's light at dir (the planet's frame, unit) and h (0 the shell's floor .. 1 its ceiling): the oval about the
// dipole, lower on the night side and with the storm, one arc in a quiet sky, two from level 2..3 and a third toward the
// pole as a strong substorm expands (level 5..6), each broken where it does not light, its curtains folded, their rays, the waves
// running along them in a substorm, the diffuse glow beside them; per unit of the shell's height
float3 aurora_glow(float3 dir, float h, float level, float3 sun_model, float time, float thick_least, float planet)
  {
  float night = saturate((0.1f - dot(dir, sun_model)) / 0.25f);
  if(night <= 0.f)
    return 0.f;
  float vertical = saturate(h / 0.04f) * exp(-h / 0.28f);
  float up = saturate((h - 0.15f) / 0.45f);
  float3 colour = lerp(aurora_low, aurora_high, up);
  if(dot(aurora_edge, aurora_edge) > 0.f)
    colour = lerp(colour, aurora_edge, exp(-h / 0.03f));
  if(aurora_field < 0.5f)  // no field of its own: a faint patchy glow over all the night side
    return colour * (0.04f * (0.5f + 0.5f * noise(dir * 4.f + time * 0.02f)) * vertical * night);

  float north = abs(degrees(asin(clamp(dot(dir, aurora_axis), -1.f, 1.f))));
  float3 noon = normalize(sun_model - aurora_axis * dot(sun_model, aurora_axis) + float3(1e-6f, 0.f, 0.f));
  float3 dusk = cross(aurora_axis, noon);
  // about the dipole from midnight: the seam of what is noised along the angle falls at noon, where nothing shows
  float2 about = float2(-dot(dir, noon), dot(dir, dusk));
  float angle = atan2(about.y, about.x);
  float2 circle = about / max(length(about), 1e-4f);
  float to_noon = -circle.x;
  float boundary = 72.f - 1.5f * level + (5.f + 0.5f * level) * to_noon + aurora_shift;
  float width = 3.f + 0.6f * level;
  float dance = aurora_dance;
  // the folds: slow ones always, and in a substorm ones that move in seconds
  float fold = (1.f + 0.2f * level) * (noise(float3(circle * 3.f, time * 0.05f)) * 2.f - 1.f)
               + dance * (0.6f * (noise(float3(circle * 5.f + 13.f, time * 0.18f)) * 2.f - 1.f) + 0.8f * sin(angle * 5.f - time * 0.65f));
  float centre = boundary + width * 0.3f + fold;
  // the curtains 4 km thin (2.8..5.2 by their brightness, never thinner than half a step), sways and curls as wide
  // as the old, thicker arcs
  float km = degrees(1000.f / planet);
  float thick = 4.f * km;
  float sway = 0.35f + 0.15f * level / 9.f;
  // the second arc coming in from level 2, whole from 3; the third as a strong substorm expands (it dances most only
  // then), coming in from level 5, whole from 6
  float second = 0.6f * saturate(level - 2.f);
  float third = 0.5f * saturate((dance - 0.7f) / 0.25f) * saturate(level - 5.f);
  float diffuse = 0.02f * exp(-pow((north - (boundary + width * 0.5f)) / (width * 0.6f), 2.f));
  // far from every arc: no noise to work out
  float off = north - centre;
  float reach = 3.f * max(thick * 1.3f, thick_least) + abs(fold) + 4.f * sway;
  if((off < -reach || off > reach + width * (third > 0.f ? 0.85f : 0.45f)) && diffuse < 0.002f)
    return 0.f;
  // the waves of brightness running along the arc, a few times as bright here and less there; the aurora as a whole
  // changes only with aurora_strength, over minutes
  float waves = clamp(1.f + dance * (0.9f * sin(angle * 14.f - time * 2.1f) + 0.6f * sin(angle * 23.f + time * 3.4f)), 0.3f, 3.f);
  // the gaps: about half the arcs dark in a quiet sky, a quarter in a strong one, more again as a substorm recovers
  // (the oval still pushed poleward, the dance fading)
  float recovering = saturate(aurora_shift / 3.f) * saturate(1.f - dance);
  float gaps = 0.52f - 0.14f * saturate((level - 2.f) / 5.f) + 0.1f * recovering;
  // the rays' scale, about 3 km a unit along an oval at 70 degrees: fixed for the planet, so the rays stay where they are
  // as the arcs fold and the oval moves (counted from the arc's own place they ran along it at tens of km/s, C1); a
  // whole number of five units round the oval, so the lattices close on themselves
  float u_period = max(5.f * round(6.283185f * planet * 0.34202f / 3000.f / 5.f), 5.f);
  float angle_round = angle + 3.141593f;  // 0..2 pi from noon, where nothing shows
  float u = angle_round * u_period / 6.283185f;
  float2 ring = circle * (u_period / 6.283185f);
  // each arc: first how far across it the point is, and only near it (2.5 times its widest, where its curtain is
  // 0.002 of its middle) whether it lights there and its rays
  float arc = 0.f;
  float across1 = aurora_across(north, centre, angle, 0.f, sway, time, dance);
  if(abs(across1) < 2.5f * max(thick * 1.3f, thick_least))
    {
    float lit1 = aurora_lit(circle, 0.f, gaps, time, dance);
    if(lit1 > 0.f)
      arc += lit1 * aurora_arc(across1, thick, thick_least, h, saturate(lit1 * waves / 2.f), u, ring, u_period, 0.f, time);
    }
  if(second > 0.f)
    {
    float across2 = aurora_across(north, centre + width * 0.45f + 0.5f * fold, angle, 23.f, sway * 1.3f, time, dance);
    if(abs(across2) < 2.5f * max(thick * 1.69f, thick_least))
      {
      float lit2 = aurora_lit(circle, 23.f, gaps, time, dance);
      if(lit2 > 0.f)
        arc += second * lit2 * aurora_arc(across2, thick * 1.3f, thick_least, h, saturate(lit2 * waves / 2.f), u, ring, u_period, 23.f, time);
      }
    }
  if(third > 0.f)
    {
    float across3 = aurora_across(north, centre + width * 0.85f + 0.7f * fold, angle, 47.f, sway * 1.1f, time, dance);
    if(abs(across3) < 2.5f * max(thick * 1.43f, thick_least))
      {
      float lit3 = aurora_lit(circle, 47.f, gaps, time, dance);
      if(lit3 > 0.f)
        arc += third * lit3 * aurora_arc(across3, thick * 1.1f, thick_least, h, saturate(lit3 * waves / 2.f), u, ring, u_period, 47.f, time);
      }
    }
  if(arc < 0.002f && diffuse < 0.002f)
    return 0.f;
  float flicker = 1.f;
  if(aurora_flicker > 0.5f && dance > 0.f && noise(float3(circle * 30.f, time)) > 0.6f)
    flicker += min(dance, 1.f) * 0.15f * sin(aurora_flicker_phase + hash(float3(floor(angle_round * 120.f), 1.f, 2.f)) * 6.283f);
  return colour * ((arc * waves * flicker + diffuse * vertical) * night);
  }

// the aurora along the ray: its shell between the floor and the ceiling, the part before the floor and the part past
// it unless the planet stands between, marched in a few steps, ending at the scene
float3 aurora_along(ps_in input, float3 ray, float3 centre, out float eye_under)
  {
  eye_under = 0.f;
  if(aurora_strength <= 0.f)
    return 0.f;
  float planet = frame_rows[126].x;
  float kind = abs(planet - cloud_kind_radius) < 4.f ? cloud_kind_weight : 0.f;
  if(kind <= 0.f)
    return 0.f;
  float floor_r = planet * (1.f + aurora_floor);
  float ceiling_r = planet * (1.f + aurora_ceiling);
  float along = dot(ray, centre);
  float3 aside = centre - ray * along;
  float miss = dot(aside, aside);
  if(miss >= ceiling_r * ceiling_r)
    return 0.f;
  float x_scale = length(float3(frame_rows[269].x, frame_rows[270].x, frame_rows[271].x));
  float across = 2.f * planet / max(length(centre), planet) * x_scale * cloud_view_width * 0.5f;
  if(across < cloud_hide_px)
    return 0.f;
  float half_ceiling = sqrt(ceiling_r * ceiling_r - miss);
  float a0 = max(along - half_ceiling, 0.f);
  float a1 = along + half_ceiling;
  float b0 = a1, b1 = a1;
  if(miss < floor_r * floor_r)
    {
    float half_floor = sqrt(floor_r * floor_r - miss);
    b0 = max(a0, along + half_floor);
    a1 = min(a1, along - half_floor);
    // the far part hidden behind the planet when the ray meets the ground ahead
    if(miss < planet * planet && along - sqrt(planet * planet - miss) > 0.f)
      b1 = b0;
    }
  float length_a = max(a1 - a0, 0.f);
  float length_b = max(b1 - b0, 0.f);
  if(length_a + length_b <= 0.f)
    return 0.f;

  float eye_height = length(centre) / planet - 1.f;
  float deck_top = lerp(cloud_top, cloud_kind_top, kind);
  eye_under = 1.f - smoothstep(0.8f * deck_top, 1.2f * deck_top, eye_height);
  float3 sun = -frame_rows[290].xyz;
  float3 sun_model = object_rows[9].xyz * sun.x + object_rows[10].xyz * sun.y + object_rows[11].xyz * sun.z;
  sun_model *= rsqrt(max(dot(sun_model, sun_model), 1e-12f));
  float inverse_square = 1.f / dot(object_rows[9].xyz, object_rows[9].xyz);
  float3 turned_ray = (object_rows[9].xyz * ray.x + object_rows[10].xyz * ray.y + object_rows[11].xyz * ray.z) * inverse_square;
  float3 turned_centre = (object_rows[9].xyz * centre.x + object_rows[10].xyz * centre.y + object_rows[11].xyz * centre.z) * inverse_square;
  // from under the shell only a dark sky shows it: the eye's own night
  float eye_night = 1.f;
  if(eye_height < aurora_floor)
    eye_night = saturate((0.05f - dot(normalize(-turned_centre), sun_model)) / 0.2f);
  if(eye_night <= 0.f)
    return 0.f;
  // the storm's level holds the strong star's wind already (aurora_level_with_wind on the CPU, one level for the
  // substorms and the oval, C14)
  float wind = aurora_star_wind();
  float level = aurora_level;
  float time = cloud_wind_seconds;
  float4 clip_ray = frame_rows[269] * ray.x + frame_rows[270] * ray.y + frame_rows[271] * ray.z;
  float scene = scene_depth.Load(int3(input.pos.xy * cloud_pixel, 0));
  float start = frac(blue_noise.Load(int3(uint2(input.pos.xy) & 63u, 0)) + cloud_noise_shift);
  // more from in or near the shell, where the thin curtains stand close
  int steps = eye_height < aurora_ceiling * 1.5f ? 64 : 16;
  int steps_a = length_b <= 0.f ? steps : length_a <= 0.f ? 0 : clamp((int)round(steps * length_a / (length_a + length_b)), 1, steps - 1);
  float height = ceiling_r - floor_r;
  float3 light = 0.f;
  [loop]
  for(int i = 0; i != steps; ++i)
    {
    bool first = i < steps_a;
    float from = first ? a0 : b0;
    float span = first ? length_a : length_b;
    int n = first ? steps_a : steps - steps_a;
    float step_length = span / n;
    float t = from + step_length * ((first ? i : i - steps_a) + start);
    float4 clip = clip_ray * t + frame_rows[272];
    if(clip.z < scene * clip.w)  // the depth is reversed: the scene stands nearer
      {
      if(first)
        {
        i = steps_a - 1;  // on to the far part, which lies further still: none of it shows either
        continue;
        }
      break;
      }
    float3 p = turned_ray * t - turned_centre;
    float r = length(ray * t - centre);
    float h = (r - floor_r) / height;
    if(h < 0.f || h > 1.f)
      continue;
    // a curtain no thinner than the step across it, or it would flicker as the ship moves
    light += aurora_glow(normalize(p), h, level, sun_model, time, degrees(step_length / planet) * 0.5f, planet) * (step_length / height);
    }
  // the light in the game's units: 120 was what aurora_gain 3 gave over 40 at an F star, faint, and clear in the game
  // (2026-11-15, Dunkan from orbit); tuned by aurora_gain
  // without a field of its own the glow does not follow the storm (C15): the star's wind alone
  float storm = aurora_field < 0.5f ? 1.f : 0.3f + 0.7f * level / 9.f;
  float strength = aurora_strength * wind * storm * kind * eye_night;
  return light * strength * 120.f * frame_rows[90].y;
  }

// the snow (PoC, 2026-11-17): near the eye on foot or in a craft in the air, crystals of the air's own gas falling under the clouds, and the
// haze their many make further off. The space near the ground cut into cells of snow_cell metres, in the frame of the
// ground under the eye (east, north, up): in each cell one crystal or none, its place, size and turn from the cell's
// hash; the cells fall with the snow and drift with a slow wind, and move against the eye's way (Status.json), so the
// crystals stay in the air as the eye turns, walks and flies. The ray looks at snow_samples places from
// snow_near to snow_reach; at each, the crystal of that place's cell. Ice: translucent, giving back snow_albedo of the
// star's light in the colour of the kind's clouds, and flashing for a moment as it turns and a face catches the star
// (each its own beat, 1..5 a second; brighter towards the star); a speck of its own size (1..3 mm) drawn no smaller
// than half a pixel, soft, a streak of one frame's way against the eye (a cell's size at the most); one near enough to show its shape a soft hexagonal
// plate. None at night, none behind the ground (the scene's depth). How many: snow_under under a full cloud (the
// weather over the eye, as the clouds above have it), snow_clear in a clear sky; the haze over the way to the ground
// as dense as they are many (5 km to see at the most), hiding at most half of what is behind, grey in their colour
static const float snow_cell = 0.8f;
static const float snow_near = 1.5f;
static const float snow_reach = 30.f;
static const int snow_samples = 12;
static const float snow_albedo = 0.15f;
static const float snow_see_m = 5000.f;  // how far one sees in the densest snow
static const float snow_sky_m = 1500.f;  // the way of a ray that meets no ground
static const float snow_haze_most = 0.5f; // the haze never hides more than this (a white wall at 6 c, 2026-11-17)

float4 snow_along(ps_in input, float3 ray, float3 centre)
  {
  // snow_parts: the crystals 1, the haze 2, and 4 on foot
  float parts = fmod(snow_parts, 4.f);
  bool on_foot = snow_parts >= 3.5f;
  if(snow_under <= 0.f && snow_clear <= 0.f || parts < 0.5f)
    return 0.f;
  bool with_crystals = fmod(parts, 2.f) > 0.5f;
  bool with_haze = parts > 1.5f;
  float planet = frame_rows[126].x;
  float kind = abs(planet - cloud_kind_radius) < 4.f ? cloud_kind_weight : 0.f;
  // near that planet's ground only (Status.json says on foot outdoors or in a craft, but the planet is the one whose
  // kind was read): in a craft up to 5 km over the planet's mean radius; on foot wherever the ground stands (a pad lies
  // up to 6.3 km over the mean radius, research of 2026-10-10, C21)
  if(kind <= 0.f || (!on_foot && length(centre) - planet > 5000.f))
    return 0.f;
  float inverse_square = 1.f / dot(object_rows[9].xyz, object_rows[9].xyz);
  float3 eye_model = -(object_rows[9].xyz * centre.x + object_rows[10].xyz * centre.y + object_rows[11].xyz * centre.z) * inverse_square;
  float3 up = normalize(eye_model);
  float3 east = cross(float3(0.f, 1.f, 0.f), up);
  east = dot(east, east) > 1e-6f ? normalize(east) : float3(1.f, 0.f, 0.f);
  float3 north = cross(up, east);
  float3 sun = -frame_rows[290].xyz;
  float3 sun_model = object_rows[9].xyz * sun.x + object_rows[10].xyz * sun.y + object_rows[11].xyz * sun.z;
  sun_model *= rsqrt(max(dot(sun_model, sun_model), 1e-12f));

  // how much cloud over the eye: the weather there as the clouds straight above have it (clouds_along: the place wound
  // by the storms, then blown by the mean wind, the edge moved by the weather times the kind), as a cover (edge = 0.62 -
  // 0.3 cover)
  float cover = lerp(cloud_cover, cloud_kind_cover, kind);
  if(cloud_weather > 0.f)
    {
    float3 seed = frac(planet / float3(977.f, 1543.f, 2111.f)) * 50.f;
    float wind_angle = (seed.x > 25.f ? 1.f : -1.f) * cloud_wind_seconds / planet;
    float storm_eye = 1.f, storm_wall = 0.f, storm_inner = 0.f, storm_wallness = 0.f;
    float3 storm_inward = 0.f;
    float3 over = storms(up, kind, 0.5f, storm_eye, storm_wall, storm_inner, storm_wallness, storm_inward, all_storms);
    over = blown(over, wind_angle * (cloud_wind_low + cloud_wind_high) * 0.5f);
    cover = saturate(cover + cloud_weather * weather_at(up, over, seed, sun_model) * kind / 0.3f);
    }
  float many = snow_under * smoothstep(0.35f, 0.75f, cover) + snow_clear;
  if(many <= 0.f)
    return 0.f;
  // the star's light on them, none once it is under the horizon; in the colour of the kind's clouds
  float day = saturate(dot(up, sun_model) * 4.f + 0.3f);
  if(day <= 0.f)
    return 0.f;
  float3 tint = lerp(float3(1.f, 1.f, 1.f), float3(cloud_tint_r, cloud_tint_g, cloud_tint_b), kind);
  float3 light = frame_rows[292].xyz * tint * day * kind * frame_rows[90].y;

  float3 ray_model = normalize((object_rows[9].xyz * ray.x + object_rows[10].xyz * ray.y + object_rows[11].xyz * ray.z) * inverse_square);
  float toward = saturate(dot(ray_model, sun_model));
  float4 clip_ray = frame_rows[269] * ray.x + frame_rows[270] * ray.y + frame_rows[271] * ray.z;
  float scene = scene_depth.Load(int3(input.pos.xy * cloud_pixel, 0));

  // the haze: the way to the ground (the depth is reversed: the scene nearer where clip.z < scene clip.w), found by
  // halving; a ray meeting none goes snow_sky_m
  float way = snow_sky_m;
  float4 far_clip = clip_ray * snow_sky_m + frame_rows[272];
  if(far_clip.z < scene * far_clip.w)
    {
    float lo = 0.f, hi = snow_sky_m;
    [unroll]
    for(int k = 0; k != 6; ++k)
      {
      float mid = 0.5f * (lo + hi);
      float4 c = clip_ray * mid + frame_rows[272];
      if(c.z < scene * c.w)
        hi = mid;
      else
        lo = mid;
      }
    way = lo;
    }
  // snow_under at its most (src/snow.h snow_most) sees snow_see_m
  float thick = 3.f / snow_see_m * many / 0.15f;
  float haze = with_haze ? snow_haze_most * (1.f - exp(-thick * way)) : 0.f;

  // the ray in the ground's frame; the cells fall and drift with the time, and move against the eye's way
  float3 dir = float3(dot(ray_model, east), dot(ray_model, north), dot(ray_model, up));
  float time = cloud_wind_seconds;
  float2 drift = float2(snow_drift_east, snow_drift_north);
  // the cells' place, its fall and drift summed on the CPU (they grew with the session in float and lost the crystals'
  // millimetres after an hour, C5)
  float3 shift = float3(snow_east, snow_north, snow_up);
  // how a crystal moves against the eye: down with the fall, along with the wind, back from the eye's own way; a streak
  // of one frame's way, no longer than a cell (only the crystal of the cell a sample stands in is seen)
  float3 moving = -float3(drift.x + snow_v_east, drift.y + snow_v_north, snow_fall + snow_v_up);
  float streak = min(length(moving) / 60.f, snow_cell);
  moving = normalize(moving + float3(0.f, 0.f, -1e-4f));
  // a plate's own axes across the ray, for its hexagon
  float3 side = normalize(cross(dir, abs(dir.z) < 0.99f ? float3(0.f, 0.f, 1.f) : float3(1.f, 0.f, 0.f)));
  float3 rise = cross(side, dir);
  // a pixel's angle: a crystal is never drawn smaller than half a pixel, so it does not flicker
  float x_scale = length(float3(frame_rows[269].x, frame_rows[270].x, frame_rows[271].x));
  float pixel_angle = 2.f * cloud_pixel / max(cloud_view_width * x_scale, 1.f);

  float glow = 0.f;
  float start = frac(blue_noise.Load(int3(uint2(input.pos.xy) & 63u, 0)) + cloud_noise_shift);
  [loop]
  for(int i = 0; i != (with_crystals ? snow_samples : 0); ++i)
    {
    float t = snow_near * pow(snow_reach / snow_near, (i + start) / snow_samples);
    if(t > way)
      break;
    float3 at = shift + dir * t;
    // the cells numbered round snow_wrap_m (1280 of them), so the CPU's wrap and a new reference change no crystal (C6)
    float3 cell = floor(at / snow_cell);
    cell -= 1280.f * floor(cell / 1280.f);
    if(hash(cell + 17.f) > many)
      continue;
    // the crystal in the sample's own cell, where the cell stands (not its number round the wrap)
    float3 crystal = (floor(at / snow_cell) + 0.15f + 0.7f * float3(hash(cell), hash(cell + 3.f), hash(cell + 7.f))) * snow_cell;
    float along = dot(crystal - shift, dir);
    if(along < snow_near || along > way)
      continue;
    float own = 0.001f + 0.002f * hash(cell + 11.f);
    float pixel = pixel_angle * along;
    float size = max(own, pixel * 0.5f);
    float3 off = shift + dir * along - crystal;
    // a soft speck drawn out along its way, its ends fading
    float on_way = dot(off, moving);
    float3 across = off - moving * on_way;
    float speck = exp(-2.f * dot(across, across) / (size * size)) * saturate(1.f - abs(on_way) / (streak * 0.5f + size));
    // near enough to show its shape: a soft hexagonal plate at its own turn
    float shown = smoothstep(2.f, 4.f, own / pixel);
    if(shown > 0.f)
      {
      float turn = 6.2831853f * hash(cell + 19.f);
      float2 q = float2(dot(off, side), dot(off, rise));
      q = abs(float2(q.x * cos(turn) - q.y * sin(turn), q.x * sin(turn) + q.y * cos(turn))) / own;
      float hexagon = max(q.x * 0.866f + q.y * 0.5f, q.y);
      speck = lerp(speck, 1.f - smoothstep(0.8f, 1.f, hexagon), shown);
      }
    // as bright as it covers of the pixel; a face catching the star flashes, each crystal its own beat
    float covers = saturate((own / size) * (own / size));
    float beat = 1.f + 4.f * hash(cell + 23.f);
    float flash = pow(saturate(sin(6.2831853f * (time * beat + hash(cell + 29.f)))), 40.f) * (0.5f + 4.f * pow(toward, 4.f));
    glow += speck * covers * (0.3f + 0.7f * hash(cell + 13.f)) * (0.2f + 0.3f * toward + flash);
    }
  float3 colour = light * (snow_albedo * glow * 12.f + haze * (0.1f + 0.13f * toward));
  return float4(colour, haze);
  }

// Integrate 4h(1-h) over an interval where h is quadratic in distance.
float cirrus_column(float begin, float end, float along, float miss, float bottom, float top)
  {
  float travel = end - begin;
  float offset = 0.5f * (begin + end) - along;
  float half_width = 0.5f * travel;
  float scale = (top - bottom) * (top + bottom);
  float a = saturate(((miss - bottom * bottom) + offset * offset) / scale);
  float b = 2.f * offset * half_width / scale;
  float c = half_width * half_width / scale;
  float profile = saturate(4.f * (a * (1.f - a) + (c * (1.f - 2.f * a) - b*b) / 3.f - c*c / 5.f));
  return travel * profile / (top - bottom);
  }

// A separate thin, wind-stretched ice layer above the lower cloud deck.
float4 high_clouds_along(ps_in input, float3 ray, float3 centre, cloud_limb limb)
  {
  float limit = limb.limit;
  float planet = frame_rows[126].x;
  if(clear_cloud_radius > 0.f && abs(planet - clear_cloud_radius) < 4.f) return 0.f;
  float kind = abs(planet - cloud_kind_radius) < 4.f ? cloud_kind_weight : 0.f;
  if(upper_clouds <= 0.f || kind <= 0.f || planet <= 0.f || limit <= 8.f)
    return 0.f;
  float span = max(cloud_kind_top - cloud_kind_bottom, 0.f) * planet;
  if(span < 1.f)
    return 0.f;
  // One thin cirrus sheet. Thickness and texture scales are visual controls.
  float bottom = planet * (1.f + cloud_kind_top + cirrus_gap);
  float top = bottom + max(2.f, span * 0.10f);
  float along = dot(ray, centre);
  float3 perpendicular = centre - ray * along;
  float miss = dot(perpendicular, perpendicular);
  float outer = sqrt(max(top * top - miss, 0.f));
  float inner = sqrt(max(bottom * bottom - miss, 0.f));
  float3 seed = frac(planet / float3(977.f, 1543.f, 2111.f)) * 50.f;
  float3 sun = -frame_rows[290].xyz * rsqrt(max(dot(frame_rows[290].xyz,frame_rows[290].xyz),1e-12f));
  float transmittance = 1.f;
  float lighting = 0.f;
  float scale_x = length(float3(frame_rows[269].x, frame_rows[270].x, frame_rows[271].x));
  float pixel_angle = 2.f * cloud_pixel / max(scale_x * cloud_view_width, 1.f);
  // Split at closest approach. Integrate the parabolic vertical profile
  // exactly in squared radius, without a stack of discrete sample planes.
  [loop]
  for(int side = 0; side < 2; ++side)
    {
    float begin = max(0.f, along + (side == 0 ? -outer : inner));
    float end = min(limit, along + (side == 0 ? -inner : outer));
    if(end <= begin) continue;
    float column = cirrus_column(begin, end, along, miss, bottom, top);
    // Keep the original grazing opacity limit, even when integrating the
    // horizontal field at several positions through the same thin layer.
    float opacity_scale = 0.62f / (1.f + column * 0.085f);
    // Haze acts on the entire distant sheet once, not once per slice.
    // Ice sits above most of the haze, so only a fraction of its slant
    // distance is an equivalent path through low air.
    float visibility = 1.f;
    if(side == 1)
      {
      visibility = limb.far_visibility;
      if(cloud_haze > 0.f)
        visibility *= lerp(1.f, exp(-0.24f * 0.5f * (begin + end) / max(1.f, cloud_haze * planet)), limb.grazing);
      }
    const int slices = 3;
    float travel = (end - begin) / slices;
    float sheet_transmission = 1.f;
    float sheet_light = 0.f;
    [loop]
    for(int slice = 0; slice < slices; ++slice)
      {
      float slice_begin = begin + slice * travel;
      float slice_end = min(end, slice_begin + travel);
      float mid = 0.5f * (slice_begin + slice_end);
      float3 pos = ray * mid - centre;
      float radius = length(pos);
      float3 dir = normalize(object_rows[9].xyz * pos.x + object_rows[10].xyz * pos.y + object_rows[11].xyz * pos.z);
      float regional = saturate(cloud_weather * 5.f);
      float cirrus_coverage = 1.f;
      float storm_eye = 1.f;
      if(regional > 0.f)
        {
        float storm_wall = 0.f, storm_inner = 0.f, wallness = 0.f;
        float3 inward = 0.f;
        dir = storms(dir, kind, 1.f, storm_eye, storm_wall, storm_inner, wallness, inward, all_storms);
        float3 regions = cloud_regions(blown(dir, cloud_wind_seconds * (cloud_wind_low + cloud_wind_high) *
                                                  (seed.x > 25.f ? 0.5f : -0.5f) / planet), seed, 0.f);
        float detached = smoothstep(0.55f, 0.77f, noise(dir * 7.f + seed * 0.20f + 91.f));
        float coverage = max(max(0.72f * regions.x, 1.30f * regions.y), max(0.58f * detached, 2.2f * storm_wall));
        cirrus_coverage = lerp(1.f, saturate(coverage), regional);
        }
      dir = blown(dir, cloud_wind_seconds * cloud_wind_high / planet);
      // Resolve multiple wisps across the sky even for low scanned decks.
      float frequency = clamp(0.048f * planet / max(bottom - planet, 1.f), 1.f, 18.f);
      float3 field = dir * frequency;
      float broad = noise(field * 12.f + seed + 17.f);
      float bend = noise(field * 29.f + seed);
      // The wind-aligned envelope and the wisps have fixed wavelengths.
      // Filter unresolved detail by pixel and slant-path footprint.
      float3 stretch = float3(58.f, 165.f, 58.f);
      float bend_y = 4.f * broad + 2.4f * bend + 24.f * field.x;
      float3 strand = dir * (cloud_weather > 0.f ? 1.3f : frequency) * stretch + seed;
      strand.y += bend_y;
      float angular_footprint = max(mid * pixel_angle, travel * length(cross(ray, pos / radius))) / radius;
      float coarse_weight = 1.f - smoothstep(0.38f, 1.2f, 215.f * angular_footprint);
      float coarse = lerp(0.43f, smoothstep(0.26f, 0.66f, fbm(strand, 3)), coarse_weight);
      float fine_weight = saturate(cloud_weather * 5.f) *
                          (1.f - smoothstep(0.16f, 0.7f, 165.f * frequency * angular_footprint));
      float wisps = 1.f;
      if(fine_weight > 0.f)
        {
        float3 fine = field * stretch + seed;
        fine.y += bend_y;
        float detail = noise(fine * float3(2.f, 6.f, 2.f));
        wisps = lerp(1.f, 0.46f + 1.14f * smoothstep(0.26f, 0.66f, fbm(fine, 3) + 0.13f * (detail - 0.5f)), fine_weight);
        }
      float veil = smoothstep(0.29f, 0.71f, broad * 0.68f + bend * 0.32f);
      float density = storm_eye * cirrus_coverage * veil * saturate(coarse * wisps);
      float local_column = cirrus_column(slice_begin, slice_end, along, miss, bottom, top);
      float taken = 1.f - exp(-density * opacity_scale * local_column);
      float sunward = dot(pos, sun);
      float visible = solar_visibility(sunward / radius, radius, planet, travel);
      float day = saturate(sunward / radius * 0.85f + 0.15f) * visible;
      sheet_light += sheet_transmission * taken * day;
      sheet_transmission *= 1.f - taken;
      }
    lighting += transmittance * visibility * sheet_light;
    transmittance *= lerp(1.f, sheet_transmission, visibility);
    }
  float projected = planet / max(length(centre), planet) * scale_x * cloud_view_width;
  float weight = upper_clouds * kind * smoothstep(cloud_hide_px, cloud_full_px, projected)
               * saturate(cloud_kind_opacity * 1.6f);
  weight *= smoothstep(8.f, 48.f, limit);
  float3 colour = lighting * frame_rows[292].xyz * frame_rows[90].y * cloud_light;
  return float4(colour, 1.f - transmittance) * weight;
  }

// Length of the forward ray inside a sphere, stopping at scene depth.
float contained_length(float radius, float along, float miss, float limit)
  {
  float chord = sqrt(max(radius * radius - miss, 0.f));
  return max(0.f, min(along + chord, limit) - max(along - chord, 0.f));
  }

float3 oxygen_nightglow(float3 ray, float3 centre, float3 sun, float planet, float H, float limit)
  {
  if(airglow_oxygen <= 0.f)
    return 0.f;
  // Oxygen 557.7 nm, visible as a thin grazing layer. Altitude and
  // intensity scale heuristically because there is no atomic oxygen profile.
  float lower = planet + min(9.8f * H, 0.165f * planet);
  float upper = planet + min(11.25f * H, 0.195f * planet);
  float along = dot(ray, centre);
  float3 perpendicular = centre - ray * along;
  float miss = dot(perpendicular, perpendicular);
  float span = contained_length(upper, along, miss, limit) - contained_length(lower, along, miss, limit);
  if(span <= 0.f)
    return 0.f;
  float chord = sqrt(max(upper * upper - miss, 0.f));
  float begin = max(along - chord, 0.f);
  float end = min(along + chord, limit);
  float3 at = ray * (0.5f * (begin + end)) - centre;
  float night = 1.f - smoothstep(-0.15f, 0.06f, dot(normalize(at + float3(0.f, 1e-4f, 0.f)), sun));
  float limb = 1.f - exp(-span / max(10.f * (upper - lower), 1.f));
  return float3(0.35f, 1.f, 0.17f) * (0.018f * airglow_oxygen * night * limb * atmosphere_scatter);
  }

float4 atmosphere_along(float3 ray, float3 centre, float limit, bool has_depth, out float4 daylight_sky)
  {
  daylight_sky = 0.f;
  float planet = frame_rows[126].x;
  float height_ratio = atmosphere_height(planet);
  if(atmosphere_scatter <= 0.f || height_ratio <= 0.f || planet <= 0.f)
    return 0.f;
  bool matched = abs(planet - optical_radius) < 4.f;
  float thickness = planet * min(8.f * height_ratio, 0.20f);
  float outer = planet + thickness;
  float along = dot(ray, centre);
  float3 perpendicular = centre - ray * along;
  float miss = dot(perpendicular, perpendicular);
  if(miss >= outer * outer)
    return 0.f;
  float half_outer = sqrt(max(outer * outer - miss, 0.f));
  float begin = max(along - half_outer, 0.f);
  float end = min(along + half_outer, limit);
  float H = max(planet * height_ratio, 1.f);
  float eye_radius = max(length(centre), 1.f);
  float3 up = -centre / eye_radius;
  float eye_height = max(eye_radius - planet, 0.f);
  float tangent_distance = sqrt(eye_height * (eye_radius + planet));
  float above_horizon = dot(ray, up) + tangent_distance / eye_radius;
  float low_view = 1.f - smoothstep(0.45f * H, 5.5f * H, eye_height);

  // Fade in the far half of the column above the tangent. Use the same
  // grazing limit for sky and distant terrain so changing depth coverage
  // cannot abruptly double the amount of visible atmosphere.
  float skyward = smoothstep(0.f, 0.18f, above_horizon);
  float far_half = lerp(1.f, skyward * skyward, low_view);
  // A clear depth pixel sees sky even when terrain lies below the mean sphere.
  // Keep a finite grazing column when the camera is at nominal sea level.
  float horizon_zone = 1.f - smoothstep(0.035f, 0.095f, abs(above_horizon));
  float sky_column = 1.f - smoothstep(0.035f, 0.24f, -above_horizon);
  float clear_sky = has_depth ? 0.f : horizon_zone * low_view;
  float grazing_column = min(along + half_outer, max(tangent_distance, 0.58f * sqrt(planet * H)));
  end = max(end, clear_sky * grazing_column);
  float grazing_end = lerp(max(begin, max(along, sky_column * grazing_column)), along + half_outer, far_half);
  end = min(end, grazing_end);
  if(end <= begin)
    return 0.f;

  float3 sun = -frame_rows[290].xyz * rsqrt(max(dot(frame_rows[290].xyz, frame_rows[290].xyz), 1e-12f));
  float mu = clamp(dot(ray, sun), -1.f, 1.f);
  // Phase functions use a mean-one convention (4*pi times the per-sr phase).
  float rayleigh_phase = 0.75f * (1.f + mu * mu);
  float g = 0.72f;
  float aerosol_phase = min(8.f, (1.f - g * g) / pow(1.f + g * g - 2.f * g * mu, 1.5f));
  float aerosol_H = clamp(0.17f * H, 25.f, 4800.f);
  float2 inv_H = 1.f / float2(H, aerosol_H);
  float strength = atmosphere_scatter * 2.2f;
  // A draw without a matching profile can only use a thin neutral gas prior.
  float3 scatter_gas = strength * (matched ? rayleigh_vertical : float3(0.00227f, 0.00415f, 0.00846f));
  float3 extinct_gas = scatter_gas + (matched ? absorption_vertical * strength : 0.f);
  float3 extinct_aerosol = (matched ? aerosol_vertical : float3(0.00096f, 0.00112f, 0.00134f)) *
                           haze_strength * strength;
  float3 albedo = lerp(0.99f, float3(0.96f, 0.94f, 0.91f), matched ? aerosol_dust_fraction : 0.f);
  float3 scatter_aerosol = extinct_aerosol * albedo;
  float3 solar_colour = max(frame_rows[292].xyz * frame_rows[90].y, 0.f);
  float violet = matched ? violet_vertical * strength : 0.f;
  float gas_view_column = 0.f;
  float3 transmission = 1.f;
  float3 radiance = 0.f;
  float lit_column = 0.f;
  float total_column = 0.f;
  const float3 luminance = float3(0.2126f, 0.7152f, 0.0722f);

  // Cluster samples about the closest point of the ray to the body.
  float tangent = clamp(along, begin, end);
  [loop]
  for(int i = 0; i < 12; ++i)
    {
    bool first = i < 6;
    float u0 = (first ? 6.f - i : i - 6.f) / 6.f;
    float u1 = (first ? 5.f - i : i - 5.f) / 6.f;
    float t0 = lerp(tangent, first ? begin : end, u0 * u0);
    float t1 = lerp(tangent, first ? begin : end, u1 * u1);
    float3 pos = ray * (0.5f * (t0 + t1)) - centre;
    float r = max(length(pos), 1.f);
    float height = max(r - planet, 0.f);
    float ds = t1 - t0;
    float2 local_density = exp(-height * inv_H) * (1.f - smoothstep(thickness * 0.81f, thickness, height));
    float2 section = local_density * inv_H * ds;
    float3 tau = extinct_gas * section.x + extinct_aerosol * section.y;

    // Curvature-limited slant column toward the star, shadowed by the body.
    float sun_mu = dot(pos, sun) / r;
    float sunlight = solar_visibility(sun_mu, r, planet, ds);
    float2 curvature = float2(H, aerosol_H) / r;
    float2 air_mass = 2.f / max(sun_mu + sqrt(sun_mu * sun_mu + 4.f * curvature), 0.045f);
    float2 sun_column = local_density * air_mass;
    float3 sun_trans = exp(-min(extinct_gas * sun_column.x + extinct_aerosol * sun_column.y, 25.f));
    float3 source = scatter_gas * section.x * rayleigh_phase + scatter_aerosol * section.y * aerosol_phase;
    float3 step_trans = exp(-tau);
    float3 integral = max(1.f - step_trans, tau * (1.f - 0.5f * tau)) / max(tau, 1e-8f);
    // A small violet window is absorbed independently of the rest of blue.
    [branch] if(violet > 0.f)
      {
      float violet_through = exp(-min(25.f, violet * (gas_view_column + 0.5f * section.x + sun_column.x)));
      source.b *= lerp(0.90f, 1.f, violet_through);
      gas_view_column += section.x;
      }
    radiance += transmission * sun_trans * source * integral * sunlight;
    transmission *= step_trans;
    float column = dot(tau, luminance);
    total_column += column;
    lit_column += column * sunlight;
    }

  transmission.b *= lerp(0.90f, 1.f, exp(-min(25.f, violet * gas_view_column)));
  float physical_alpha = dot(1.f - transmission, luminance);
  // Fade on the night side to preserve the aerial perspective the game
  // already implements. Nearby hits retain only their short optical path.
  float illumination = smoothstep(0.f, 0.62f, lit_column / max(total_column, 1e-6f));
  float alpha = physical_alpha * lerp(0.22f, 1.f, illumination);
  float3 colour = solar_colour * radiance * 0.56f;

  // D3D11 uses premultiplied alpha over the existing game draw. Use a scalar
  // destination weight; spectral transmission has already shaped the source.
  float daytime = smoothstep(-0.02f, 0.28f, dot(up, sun));
  float haze_distance = max(tangent_distance, 0.24f * sqrt(2.f * planet * H));
  float distant = smoothstep(0.48f * haze_distance, 0.98f * haze_distance, limit);
  float backdrop = native_atmosphere * daytime * low_view * max(clear_sky, distant) *
                   smoothstep(-0.10f, -0.035f, above_horizon);
  float cover = 1.f - exp(-22.f * total_column);
  float correction = min(0.98f, cover) * backdrop;
  // The replacement behind clouds uses the same source as the near air.
  // Limit peak luminance without crushing the ratios between colour bands.
  float3 sky_source = colour / max(physical_alpha, 0.006f);
  float peak = max(sky_source.r, max(sky_source.g, sky_source.b));
  float elevation = 1.f - exp(-4.f * max(0.f, above_horizon));
  float shoulder = lerp(0.68f, 0.28f, elevation * low_view);
  float gain = 1.f / (1.f + peak / shoulder);
  colour *= gain;
  daylight_sky = float4(sky_source * gain * correction, correction);
  return float4(colour, alpha);
  }

// A restrained plasma impression at the canopy edges during glide. The
// underlying game does not expose hull geometry or thermal telemetry here.
float3 entry_light(ps_in input, float3 ray, float3 centre, float limit)
  {
  if(entry_glow <= 0.f || abs(frame_rows[126].x - cloud_kind_radius) >= 4.f || cloud_kind_weight <= 0.f || cloud_view_width <= 0.f || cloud_view_height <= 0.f)
    return 0.f;
  float planet = frame_rows[126].x;
  float outer = planet * (1.f + clamp(max(cloud_kind_top, 0.004f) * 1.5f, 0.006f, 0.08f));
  float along = dot(ray, centre);
  float3 perpendicular = centre - ray * along;
  if((along <= 0.f && length(centre) > outer) || dot(perpendicular, perpendicular) > outer * outer)
    return 0.f;
  float path = contained_length(outer, along, dot(perpendicular, perpendicular), limit);
  float visibility = smoothstep(60.f, 180.f, limit) * smoothstep(0.f, outer - planet, path);
  float2 uv = input.pos.xy * cloud_pixel / float2(cloud_view_width, cloud_view_height);
  float2 p = (uv - float2(0.5f, 0.52f)) * float2(1.f, 0.72f);
  float r = length(p);
  float edge = smoothstep(0.23f, 0.58f, r);
  float2 direction = p / max(r, 0.001f);
  float streak = fbm(float3(direction * 26.f, r * 9.f - cloud_wind_seconds * 1.8f), 3);
  float filament = smoothstep(0.42f, 0.72f, streak);
  float pulse = 0.85f + 0.15f * sin(cloud_wind_seconds * 8.f + r * 18.f);
  // Sutton-Graves heating scales with sqrt(density) at fixed speed and nose radius.
  // This is a relative brightness proxy, since neither quantity is available in full.
  float height_in_H = max(length(centre) / planet - 1.f, 0.f) / max(scale_height_ratio, 0.000006f);
  float density_gain = visibility * min(1.5f, sqrt(surface_density) * exp(-0.5f * height_in_H)) * cloud_kind_weight;
  return float3(1.f, 0.30f, 0.055f) * entry_glow * density_gain * edge * (0.045f + 0.38f * filament) * pulse;
  }

float4 ps_main(ps_in input) : SV_TARGET
  {
  float3 ray = normalize(input.view);
  float3 centre = float3(object_rows[9].w, object_rows[10].w, object_rows[11].w);
  if(dot(input.view - centre, ray) <= 0.f)
    discard;
  if(!(frame_rows[126].x > 0.f) || dot(object_rows[9].xyz, object_rows[9].xyz) < 1e-12f)
    discard;
  float depth = scene_depth.Load(int3(input.pos.xy * cloud_pixel, 0));
  float limit = scene_limit(depth, ray, centre, frame_rows[126].x);
  cloud_limb limb = cloud_horizon(ray, centre, frame_rows[126].x, depth, limit);
  float4 clouds = clouds_along(input, ray, centre, limb);
  float4 high = high_clouds_along(input, ray, centre, limb);
  // From below the lower deck is in front; from above the ice layer is in front.
  float planet = frame_rows[126].x;
  float high_floor = planet * (1.f + cloud_kind_top + cirrus_gap);
  float overlap = max(1.f, 0.20f * planet * (cloud_kind_top - cloud_kind_bottom));
  float above = smoothstep(high_floor - overlap, high_floor + overlap, length(centre));
  clouds = lerp(clouds + (1.f - clouds.a) * high, high + (1.f - high.a) * clouds, above);
  float eye_under;
  float3 aurora = aurora_along(input, ray, centre, eye_under);
  // the aurora only gives light: from under the clouds it shows through their gaps, from over them it stands in front
  float4 daylight_sky;
  float4 air = atmosphere_along(ray, centre, limit, depth > 0.f, daylight_sky);
  float4 result = air + (1.f - air.a) * clouds;
  result += (1.f - result.a) * daylight_sky;
  result.rgb += aurora * lerp(1.f, 1.f - clouds.a, eye_under);
  if(atmosphere_scatter > 0.f && abs(planet - optical_radius) < 4.f && airglow_oxygen > 0.f)
    {
    float3 sun = -frame_rows[290].xyz * rsqrt(max(dot(frame_rows[290].xyz, frame_rows[290].xyz), 1e-12f));
    result.rgb += (1.f - clouds.a) * oxygen_nightglow(ray, centre, sun, planet,
                                                     max(1.f, planet * optical_height_ratio), limit);
    }
  // the snow and its haze stand before the clouds, near the eye
  float4 snow = snow_along(input, ray, centre);
  result = snow + (1.f - snow.a) * result;
  result.rgb += entry_light(input, ray, centre, limit);
  if(all(result == 0.f))
    discard;
  return result;
  }
