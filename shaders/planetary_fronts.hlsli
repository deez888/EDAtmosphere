// Continuous, seam-free illustrative fronts on a unit sphere.
// This is a kinematic cloud modulation, not a fluid dynamics solver.
float planetary_front(float3 dir, float rossby)
  {
  float latitude = clamp(dir.y, -1.f, 1.f);
  float longitude = atan2(dir.z, dir.x + 1e-8f);
  float waves = clamp(rossby * 0.5f, 2.f, 6.f);
  // Integer harmonics keep the longitude seam continuous.
  waves = floor(waves + 0.5f);
  float meander = sin(waves * longitude + 1.7f * sin(2.f * longitude));
  float front_lat = 0.38f + 0.16f * meander;
  float distance = abs(abs(latitude) - front_lat);
  float band = 1.f - smoothstep(0.025f, 0.14f, distance);
  float polar_fade = 1.f - smoothstep(0.78f, 0.98f, abs(latitude));
  return band * polar_fade;
  }
