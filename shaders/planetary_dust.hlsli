// Local, single-colour aerosol over a dry bed. Extinction follows
// Beer-Lambert. The height distribution and gust field are visual priors.
float4 dust_along(float3 ray, float3 centre, float radius, float eye, float limit, float ground)
  {
  float H = clamp(0.05f * scale_height_ratio * radius, 120.f, 1200.f);
  float altitude = max(0.f, eye - radius);
  if(altitude >= 5.f * H || limit <= 30.f || ground <= 0.f) return 0.f;
  float3 up = -centre / max(eye, 1.f);
  float3 sun = -frame_rows[290].xyz;
  sun *= rsqrt(max(dot(sun, sun), 1e-12f));
  float day = smoothstep(-0.09f, 0.24f, dot(up, sun));
  if(day <= 0.f) return 0.f;
  float3 seed = frac(radius / float3(977.f, 1543.f, 2111.f)) * 50.f;
  float drift = (seed.x > 25.f ? 1.f : -1.f) * cloud_wind_low * cloud_wind_seconds / radius;
  // Resolve short upward paths and cap grazing paths at 18 km.
  float path = min(limit, min(18000.f, 5.f * H / max(dot(up,ray), 0.01f)));
  float column = 0.f;
  [unroll] for(int i = 0; i < 6; ++i)
    {
    float3 pos = ray * (path * ((float(i) + 0.5f) / 6.f)) - centre;
    float h = max(0.f, length(pos) - radius);
    float3 local = normalize(object_rows[9].xyz * pos.x + object_rows[10].xyz * pos.y + object_rows[11].xyz * pos.z);
    float3 advected = blown(local, drift) * radius;
    float gust = noise(advected / 6200.f + seed);
    float ribbon = noise(advected / 1800.f + seed + h / 900.f);
    float plume = smoothstep(0.24f, 0.78f, 0.72f * gust + 0.28f * ribbon);
    column += exp(-h / H) * plume;
    }
  float tau = column * (path / 6.f) * (1.f / 4100.f) * dust_activity;
  float fade = ground * smoothstep(30.f, 200.f, limit) * (1.f - smoothstep(2.f, 5.f, altitude / H));
  float alpha = min(0.78f, 1.f - exp(-tau)) * fade * day * saturate(cloud_kind_weight);
  float3 light = saturate(frame_rows[292].xyz * frame_rows[90].y * 0.5f);
  float forward = saturate(dot(ray,sun));
  float3 source = float3(0.69f, 0.43f, 0.23f) * light * (0.72f + 0.45f * forward * forward);
  return float4(source * alpha, alpha);
  }
