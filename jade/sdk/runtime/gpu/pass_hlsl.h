#pragma once

// HLSL of the renderers' own full screen passes: blits, depth copies, clears, SDR into an HDR10 swap chain
namespace gpu {

inline constexpr const char* kBlitHlsl = R"(
cbuffer B : register(b1) { float4 uvrect; float4 opts; };
Texture2D img : register(t0);
Texture2D lut : register(t1);
SamplerState ls : register(s0);
SamplerState ps : register(s1);
struct O { float4 p : SV_Position; float2 uv : TEXCOORD0; };
O vs(uint id : SV_VertexID) {
    O o;
    float2 t = float2((id << 1) & 2, id & 2);
    o.p = float4(t * float2(2, -2) + float2(-1, 1), 0, 1);
    o.uv = uvrect.xy + t * uvrect.zw;
    return o;
}
float4 psmain(O i) : SV_Target {
    float4 c = 0;
    int n = max((int)opts.z, 1);
    float2 px = fwidth(i.uv);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) c += img.SampleLevel(ls, i.uv + px * ((float2(x, y) + 0.5) / n - 0.5), 0);
    c /= n * n;
    c.rgb *= opts.w;
    if (opts.x > 0) c.rgb = float3(lut.Sample(ps, float2(c.r, 0.5)).r, lut.Sample(ps, float2(c.g, 0.5)).g, lut.Sample(ps, float2(c.b, 0.5)).b);
    return float4(c.rgb, opts.y > 0 ? c.a : 1);
}
)";

inline constexpr const char* kDepthHlsl = R"(
Texture2D<float> img : register(t0);
SamplerState ps : register(s1);
struct O { float4 p : SV_Position; float2 uv : TEXCOORD0; };
O vs(uint id : SV_VertexID) {
    O o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.p = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}
float psmain(O i) : SV_Depth { return img.SampleLevel(ps, i.uv, 0); }
)";

inline constexpr const char* kClearHlsl = R"(
cbuffer B : register(b1) { float4 colour; };
float4 vs(uint id : SV_VertexID) : SV_Position {
    float2 t = float2((id << 1) & 2, id & 2);
    return float4(t * float2(2, -2) + float2(-1, 1), 0, 1);
}
float4 psmain() : SV_Target { return colour; }
)";

// the frame with the panel over it into an HDR10 swap chain. p0.z 0: as Windows shows SDR, sRGB decoded, at its SDR
// white p0.x. local change (Jade Empire port): p0.z 1 is the HDR setting. Both are decoded with a 2.2 gamma, as an
// SDR screen shows them, and white is p0.x nits; the frame's brightest parts are then raised towards p0.y nits. The
// rise goes with the fourth power of a pixel's brightness (the mean of its luminance and its largest channel), so
// mid tones stay where they were and only what was near white gets brighter. Nothing under the panel is raised.
inline constexpr const char* kSdrHdr10Hlsl = R"(
cbuffer P : register(b1) { float4 p0; };
Texture2D frame : register(t0);
Texture2D ui : register(t1);
float4 vs(uint id : SV_VertexID) : SV_Position {
    float2 t = float2((id << 1) & 2, id & 2);
    return float4(t * float2(2, -2) + float2(-1, 1), 0, 1);
}
static const float3x3 k709To2020 = {0.6274, 0.3293, 0.0433, 0.0691, 0.9195, 0.0114, 0.0164, 0.0880, 0.8956};
float3 to_linear(float3 c) {
    if (p0.z > 0) return pow(saturate(c), 2.2);
    return lerp(c / 12.92, pow((c + 0.055) / 1.055, 2.4), step(0.04045, c));
}
float3 pq(float3 nits) {
    float3 y = pow(saturate(nits / 10000), 0.1593017578125);
    return pow((0.8359375 + 18.8515625 * y) / (1 + 18.6875 * y), 78.84375);
}
float4 psmain(float4 pos : SV_Position) : SV_Target {
    int3 px = int3(pos.xy, 0);
    float3 c = frame.Load(px).rgb;
    float4 u = ui.Load(px);
    // the panel goes over the frame as it does on an SDR screen, before decoding: mixed after it, a dark
    // translucent panel lets far more of the frame through
    float3 f = to_linear(lerp(c, u.a > 0 ? u.rgb / u.a : 0, u.a));
    if (p0.z > 0) {
        float3 g = to_linear(c);
        float v = saturate(0.5 * (dot(g, float3(0.2126, 0.7152, 0.0722)) + max(g.r, max(g.g, g.b))));
        float v2 = v * v;
        f *= 1 + (p0.y / p0.x - 1) * v2 * v2 * (1 - u.a);
    }
    return float4(pq(mul(k709To2020, f) * p0.x), 1);
}
)";

}  // namespace gpu
