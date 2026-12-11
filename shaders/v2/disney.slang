// ============================================================
// Disney "principled" BRDF (Burley 2012, wdas/brdf disney.brdf)
// ============================================================
static const float PI = 3.14159265358979;
static const float3 kOne = float3(1.0, 1.0, 1.0);

struct DisneyMaterial {
  float4 baseColor; // LINEAR color
  float metallic;
  float subsurface;
  float specular;
  float roughness;
  float specularTint;
  float anisotropic;
  float sheen;
  float sheenTint;
  float clearcoat;
  float clearcoatGloss;
};

float sqr(float x) { return x * x; }

// (1 - u)^5
float schlickWeight(float u) {
  float m = saturate(1.0 - u);
  float m2 = m * m;
  return m2 * m2 * m;
}

// GTR with gamma = 1 (Berry), used by the clearcoat
float GTR1(float NdotH, float a) {
  if (a >= 1.0)
    return 1.0 / PI;
  float a2 = a * a;
  float t = 1.0 + (a2 - 1.0) * NdotH * NdotH;
  return (a2 - 1.0) / (PI * log(a2) * t);
}

// GTR with gamma = 2 (GGX), anisotropic, used by the main specular
float GTR2_aniso(float NdotH, float HdotX, float HdotY, float ax, float ay) {
  float t = sqr(HdotX / ax) + sqr(HdotY / ay) + NdotH * NdotH;
  return 1.0 / (PI * ax * ay * t * t);
}

// Smith GGX G1 / (2 * NdotV): the 1/(4 NdotL NdotV) is folded in
float smithG_GGX(float NdotV, float alphaG) {
  float a = alphaG * alphaG;
  float b = NdotV * NdotV;
  return 1.0 / (NdotV + sqrt(a + b - a * b));
}

float smithG_GGX_aniso(float NdotV, float VdotX, float VdotY, float ax, float ay) {
  return 1.0 / (NdotV + sqrt(sqr(VdotX * ax) + sqr(VdotY * ay) + NdotV * NdotV));
}

float luminance(float3 c) { return dot(c, float3(0.3, 0.6, 0.1)); }

// Returns f(L, V) only. The caller multiplies by radiance * NdotL.
float3 disneyBRDF(float3 L, float3 V, float3 N, float3 X, float3 Y, DisneyMaterial m) {
  float NdotL = dot(N, L);
  float NdotV = dot(N, V);
  if (NdotL <= 0.0 || NdotV <= 0.0)
    return float3(0.0, 0.0, 0.0);

  float3 H = normalize(L + V);
  float NdotH = dot(N, H);
  float LdotH = dot(L, H);

  // Colors
  float3 Cdlin = m.baseColor.rgb;
  float Cdlum = luminance(Cdlin);
  float3 Ctint = (Cdlum > 0.0) ? Cdlin / Cdlum : kOne; // hue only
  float3 Cspec0 = lerp(m.specular * 0.08 * lerp(kOne, Ctint, m.specularTint), Cdlin, m.metallic);
  float3 Csheen = lerp(kOne, Ctint, m.sheenTint);

  // Diffuse (retro-reflective)
  float FL = schlickWeight(NdotL);
  float FV = schlickWeight(NdotV);
  float Fd90 = 0.5 + 2.0 * LdotH * LdotH * m.roughness;
  float Fd = lerp(1.0, Fd90, FL) * lerp(1.0, Fd90, FV);

  // Subsurface approximation (Hanrahan-Krueger)
  float Fss90 = LdotH * LdotH * m.roughness;
  float Fss = lerp(1.0, Fss90, FL) * lerp(1.0, Fss90, FV);
  float ss = 1.25 * (Fss * (1.0 / (NdotL + NdotV) - 0.5) + 0.5);

  // Main specular (anisotropic GGX)
  float aspect = sqrt(1.0 - m.anisotropic * 0.9);
  float ax = max(0.001, sqr(m.roughness) / aspect);
  float ay = max(0.001, sqr(m.roughness) * aspect);
  float Ds = GTR2_aniso(NdotH, dot(H, X), dot(H, Y), ax, ay);
  float FH = schlickWeight(LdotH);
  float3 Fs = lerp(Cspec0, kOne, FH);
  float Gs = smithG_GGX_aniso(NdotL, dot(L, X), dot(L, Y), ax, ay) * smithG_GGX_aniso(NdotV, dot(V, X), dot(V, Y), ax, ay);

  // Sheen
  float3 Fsheen = FH * m.sheen * Csheen;

  // Clearcoat (fixed IOR 1.5, GTR1)
  float Dr = GTR1(NdotH, lerp(0.1, 0.001, m.clearcoatGloss));
  float Fr = lerp(0.04, 1.0, FH);
  float Gr = smithG_GGX(NdotL, 0.25) * smithG_GGX(NdotV, 0.25);

  // The render equation...
  return ((1.0 / PI) * lerp(Fd, ss, m.subsurface) * Cdlin + Fsheen) * (1.0 - m.metallic) + Gs * Fs * Ds + 0.25 * m.clearcoat * Gr * Fr * Dr;
}
