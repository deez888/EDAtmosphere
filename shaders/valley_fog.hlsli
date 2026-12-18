// Height above the visible centre hit, in metres. Work with local differences
// to preserve precision on large bodies and in valleys below the mean sphere.
float fog_shoulder(int2 pixel, float3 direction, float3 hit, float3 up, float radius)
  {
  float z = scene_depth.Load(int3(pixel, 0));
  float4 clip = frame_rows[269] * direction.x + frame_rows[270] * direction.y + frame_rows[271] * direction.z;
  float denom = clip.z - z * clip.w;
  if(z <= 0.f || abs(denom) < 1e-12f) return 0.f;
  float t = (z * frame_rows[272].w - frame_rows[272].z) / denom;
  if(t <= 60.f || t > 25000.f) return 0.f;
  float3 delta = direction * t - hit;
  float apart2 = dot(delta, delta);
  float rise = dot(delta, up);
  // Second-order correction for the curved local horizontal.
  rise += max(0.f, apart2 - rise * rise) / (2.f * radius);
  float weight = 1.f - smoothstep(1600.f, 4200.f, sqrt(apart2));
  return max(0.f, rise - 4.f) * weight;
  }

float4 valley_layer(ps_in input, float3 ray, float3 centre, float limit, float eye, float planet)
  {
  if(limit <= 90.f || limit >= 20000.f || eye > planet + 16000.f || eye < 1.f) return 0.f;
  float3 hit = ray * limit;
  float3 radial = hit - centre;
  float radius = length(radial);
  if(radius < 1.f) return 0.f;
  float3 up = radial / radius;
  float3 sun = -frame_rows[290].xyz;
  sun *= rsqrt(max(dot(sun, sun), 1e-12f));
  float elevation = dot(up, sun);
  float day = smoothstep(-0.09f, 0.18f, elevation);
  if(day <= 0.f) return 0.f;

  // Invert the two image axes at constant clip W. Remove off-axis projection
  // offsets before computing the per-pixel slopes. The central ray is known.
  float3 axisX = float3(frame_rows[269].x, frame_rows[270].x, frame_rows[271].x);
  float3 axisY = float3(frame_rows[269].y, frame_rows[270].y, frame_rows[271].y);
  float3 axisW = float3(frame_rows[269].w, frame_rows[270].w, frame_rows[271].w);
  float w = dot(ray, axisW);
  if(w <= 0.f || cloud_view_width < 2.f || cloud_view_height < 2.f) return 0.f;
  axisX -= axisW * (dot(axisX, axisW) / dot(axisW, axisW));
  axisY -= axisW * (dot(axisY, axisW) / dot(axisW, axisW));
  float3 dx = axisX * (2.f * w / max(cloud_view_width * dot(axisX, axisX), 1e-8f));
  float3 dy = axisY * (-2.f * w / max(cloud_view_height * dot(axisY, axisY), 1e-8f));
  float2 vertical = float2(dot(up, dx), dot(up, dy));
  vertical *= rsqrt(max(dot(vertical, vertical), 1e-16f));
  float2 across = float2(vertical.y, -vertical.x);
  float2 at = input.pos.xy * cloud_pixel;
  float pixels = min(0.31f * cloud_view_height, 1250.f / max(limit * length(dx), 1e-5f));
  // A pair of higher shoulders is evidence of a depression. A tilted plane
  // has one higher and one lower sample and receives no pool.
  float relief = 0.f;
  [loop] for(uint i = 0; i < 12; ++i)
    {
    float u = (float(i) + 0.5f) / 12.f;
    float slope = (float(i % 3u) - 1.f) * 0.06f;
    float2 stepPx = round(pixels * u * (across + slope * vertical));
    float3 offset = dx * stepPx.x + dy * stepPx.y;
    float left = fog_shoulder(int2(at - stepPx), ray - offset, hit, up, radius);
    float right = fog_shoulder(int2(at + stepPx), ray + offset, hit, up, radius);
    float shoulder = min(left, right);
    relief += shoulder / (1.f + shoulder / (2.f * valley_fog_height_m));
    }
  float pool = valley_fog_height_m * (1.f - exp(-relief / (4.f * valley_fog_height_m)));
  if(pool <= 1.f) return 0.f;

  // Advect the density in the rotating planet frame. A gentle surface wind
  // and a feathered top keep the layer distinct from the upper cloud decks.
  float3 local = normalize(object_rows[9].xyz * radial.x + object_rows[10].xyz * radial.y + object_rows[11].xyz * radial.z);
  float drift = 0.12f * cloud_wind_low * cloud_wind_seconds / planet;
  float3 p = blown(local, drift) * radius;
  float patch = 0.7f * noise(p / 620.f) + 0.3f * noise(p / 180.f);
  float top = pool * (0.65f + 0.35f * patch);
  // Integrate 1-smoothstep(0,top,h) analytically along the last segment,
  // using the mean slope of the chord. No discrete steps at the layer edge.
  float path = min(limit - 90.f, 2000.f);
  float slopeToEye = -dot(ray, up);
  float rise = max(0.f, slopeToEye + path * (1.f - slopeToEye*slopeToEye) / (2.f * radius));
  float segment = min(path, top / max(rise, 1e-6f));
  float uEnd = saturate(segment * rise / top);
  float column = segment * (1.f - uEnd*uEnd*(1.f - 0.5f*uEnd));
  float density = saturate(sqrt(max(surface_density, 0.f)));
  float tau = column * (0.00145f * valley_fog) * density * (0.55f + patch) * fog_moisture;
  float fade = smoothstep(90.f, 450.f, limit) * (1.f - smoothstep(13000.f, 20000.f, limit));
  fade *= 1.f - smoothstep(6000.f, 16000.f, eye - planet);
  fade *= smoothstep(-0.09f, 0.015f, slopeToEye);
  float opacity = min(0.72f, 1.f - exp(-tau)) * fade * day * smoothstep(1.f, 40.f, pool) * saturate(cloud_kind_weight);
  // Henyey-Greenstein phase relative to isotropic scattering.
  float g = 0.58f;
  float mu = clamp(dot(ray, sun), -1.f, 1.f);
  float phase = (1.f - g*g) / pow(1.f + g*g - 2.f*g*mu, 1.5f);
  float3 light = saturate(frame_rows[292].xyz * frame_rows[90].y * 0.5f);
  float3 tint = lerp(float3(1.f, 0.78f, 0.53f), float3(0.77f, 0.86f, 0.98f), smoothstep(0.f, 0.52f, elevation));
  return float4(light * tint * (0.48f + 0.38f * phase / (phase + 1.f)) * opacity, opacity);
  }
