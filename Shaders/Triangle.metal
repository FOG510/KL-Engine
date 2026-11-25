// the first shaders, in Metal's own language
#include <metal_stdlib>
using namespace metal;

// One corner as KeyLang sends it: where it is, and its color
struct Vertex {
    float3 position [[attribute(0)]];
    float3 color [[attribute(1)]];
    float2 uv [[attribute(2)]];
};

// what KeyLang sends each frame: the matrix that takes a corner from the shape to the screen
struct Uniforms {
    float4x4 mvp;
};

// what the vertex shader hands on for each corner
struct Corner {
    float4 position [[position]];
    float4 color;
    float2 uv;
};

// runs once for each corner: where it goes on screen, and its color 
vertex Corner vmain(Vertex in [[stage_in]], constant Uniforms &u [[buffer(0)]]) {
    Corner out;
    out.position = float4(in.position, 1.0) * u.mvp;
    // KeyLang's matrices give depth from -1 to 1; the GPU wants 0 to 1
    out.position.z = (out.position.z + out.position.w) * 0.5;
    out.color = float4(in.color, 1.0);
    out.uv = in.uv;
    return out;
}

// Runs once for each pixel inside a triangle: the picture at its UV (blended between the corners), times its color
fragment float4 fmain(Corner in [[stage_in]], texture2d<float> picture [[texture(0)]], sampler reader [[sampler(0)]]) {
    return picture.sample(reader, in.uv) * in.color;
}