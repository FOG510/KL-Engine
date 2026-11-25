// the first shaders, in Metal's own language
#include <metal_stdlib>
using namespace metal;

// One corner as KeyLang sends it: where it is, its color, where it sits on the picture, and the way it faces
struct Vertex {
    float3 position [[attribute(0)]];
    float3 color [[attribute(1)]];
    float2 uv [[attribute(2)]];
    float3 normal [[attribute(3)]];
};

// what KeyLang sends the vertex shader each frame: the matrix to the screen, and the one into the world
struct Transforms {
    float4x4 screen;
    float4x4 world;
};

// what KeyLang sends the fragment shader each frame (KeyLang's Lighting): the sun, the light everywhere, where the
// camera is, and the material (look.x is its shine, look.y its gloss)
struct Lighting {
    float4 sunDir;
    float4 sunColor;
    float4 ambient;
    float4 eye;
    float4 look;
};

// what the vertex shader hands on for each corner
struct Corner {
    float4 position [[position]];
    float4 color;
    float2 uv;
    float3 normal;
    float3 place;
};

// runs once for each corner: where it goes on screen, and where it is and which way it faces in the world
vertex Corner vmain(Vertex in [[stage_in]], constant Transforms &t [[buffer(0)]]) {
    Corner out;
    out.position = float4(in.position, 1.0) * t.screen;
    // KeyLang's matrices give depth from -1 to 1; the GPU wants 0 to 1
    out.position.z = (out.position.z + out.position.w) * 0.5;
    out.color = float4(in.color, 1.0);
    out.uv = in.uv;
    out.normal = (float4(in.normal, 0.0) * t.world).xyz;
    out.place = (float4(in.position, 1.0) * t.world).xyz;
    return out;
}

// runs once for each pixel inside a triangle: the surface's color (the picture times the corner color), lit by the
// sun where it faces it, by the light everywhere, plus a bright spot where the sun reflects towards the camera
fragment float4 fmain(Corner in [[stage_in]], constant Lighting &light [[buffer(0)]],
                      texture2d<float> picture [[texture(0)]], sampler reader [[sampler(0)]]) {
    float4 surface = picture.sample(reader, in.uv) * in.color;
    float3 facing = normalize(in.normal);
    float3 toSun = normalize(-light.sunDir.xyz);
    float3 toEye = normalize(light.eye.xyz - in.place);

    // how much it faces the sun: 1 straight on, 0 side on or facing away
    float sunlit = max(dot(facing, toSun), 0.0);

    // the bright spot: strongest where the facing is halfway between the sun and the camera
    float3 between = normalize(toSun + toEye);
    float spot = sunlit > 0.0 ? pow(max(dot(facing, between), 0.0), light.look.x) * light.look.y : 0.0;

    float3 lit = surface.rgb * (light.ambient.rgb + light.sunColor.rgb * sunlit) + light.sunColor.rgb * spot;
    return float4(lit, surface.a);
}