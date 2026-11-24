// the first shaders, in Metal's own language
#include <metal_stdlib>
using namespace metal;

// One corner as KeyLang sends it: where it is, and its color
struct Vertex {
    float3 position [[attribute(0)]];
    float3 color [[attribute(1)]];
};

// what the vertex shader hands on for each corner
struct Corner {
    float4 position [[position]];
    float4 color;
};

// runs once for each corner: where it goes on screen, and its color 
vertex Corner vmain(Vertex in [[stage_in]]){
    Corner out;
    out.position = float4(in.position, 1.0);
    out.color = float4(in.color, 1.0);
    return out;
}

// runs once for each pixel inside the triangle: its color, blended between the corners
fragment float4 fmain(Corner in [[stage_in]]) {
    return in.color;
}