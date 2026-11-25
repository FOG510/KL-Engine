//one corner as KeyLang sends it (Vertex): where it is, it's color, where it sits on the picture, the way it faces

struct Corner {
    [[vk::location(0)]] float3 position : TEXCOORD0;
    [[vk::location(1)]] float3 color : TEXCOORD1;
    [[vk::location(2)]] float2 uv : TEXCOORD2;
    [[vk::location(3)]] float3 normal : TEXCOORD3;
};

// what KeyLang sends the vertex shader each frame (transforms): the the screen, and into the world
cbuffer Transforms : register(b0, space1) {
    float4x4 screen;
    float4x4 world;
};

//what the vertex shader hands on for each corner 
struct Spot {
    float4 position : SV_Position;
    [[vk::location(0)]] float4 color : TEXCOORD0;
    [[vk::location(1)]] float2 uv : TEXCOORD1;
    [[vk::location(2)]] float3 normal : TEXCOORD2;
    [[vk::location(3)]] float3 place : TEXCOORD3;
};

//runs once for each corner: where it goes on screen, and where it is and which way it faces in the world
Spot vmain(Corner input) {
    Spot output;
    output.position = mul(float4(input.position, 1.0), screen);
    //KL's matrices give depth from -1 to 1; the GPU wants 0 to 1 
    output.position.z = (output.position.z + output.position.w) * 0.5;
    output.color = float4(input.color, 1.0);
    output.uv = input.uv;
    output.normal = mul(float4(input.normal, 0.0), world).xyz;
    output.place = mul(float4(input.position, 1.0), world).xyz;
    return output;
}

//the fragment shader's picture and sampler
//the sun, the light everywhere, where the camera is, and the material
Texture2D<float4> picture : register(t0, space2);
SamplerState reader : register(s0, space2);
cbuffer Lighting : register(b0, space3) {
    float4 sunDir;
    float4 sunColor;
    float4 ambient;
    float4 eye;
    float4 look; // x is the materials shine, y is its gloss

};

// runs once for each pixel inside a triangle
float4 fmain(Spot input) : SV_Target0 {
    float4 surface = picture.Sample(reader, input.uv) * input.color;
    float3 facing = normalize(input.normal);
    float3 toSun = normalize(-sunDir.xyz);
    float3 toEye = normalize(eye.xyz - input.place);

    //how much it faces the sun
    float sunLit = max(dot(facing,toSun), 0.0);

    //the bright spot
    float3 between = normalize(toSun + toEye);
    float spot = sunLit > 0.0 ? pow(max(dot(facing, between), 0.0), look.x) * look.y : 0.0;
    float3 lit = surface.rgb * (ambient.rgb + sunColor.rgb * sunLit) + sunColor.rgb * spot;
    return float4(lit, surface.a);
}