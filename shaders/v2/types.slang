struct Particle {
  float3 position;
  float speed;
  float3 dir;
  float age; // Increased by delta time
  float maxAge;
  float t;       // Computed like t = age / maxAge... It will be 0 at birth and 1 at dead.
  float scale;   // ScaleCurve(t)
  float opacity; // OpacityCurve(t)
};
