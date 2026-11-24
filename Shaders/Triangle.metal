// the first shaders, in Metal's own language
#include <metal_stdlib>
using namespace metal;

// what the vertex shader hands on for each corner
struct Corner {
    float4 position [[position]];
    float4 color;
};

// runs once for each corner: where it goes on screen, and its color 
vertex Corner vmain(uint id [[vertex_id]]) {
    float2 spots[3] = { float2(-0.5, -0.5), float2(0.5, -0.5), float2(0.0, 0.5)};
    float3 colors[3] = { float3(1, 0, 0), float3(0, 1, 0), float3(0, 0, 1) };
    Corner out;
    out.position = float4(spots[id], 0.0, 1.0);
    out.color = float4(colors[id], 1.0);
    return out;
}

// runs once for each pixel inside the triangle: its color, blended between the corners
fragment float4 fmain(Corner in [[stage_in]]) {
    return in.color;
}