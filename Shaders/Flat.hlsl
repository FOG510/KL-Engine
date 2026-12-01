//one corner of a box as KeyLang sends it: where it is in points and its color
struct Corner {
    [[vk::location(0)]] float2 position : TEXCOORD0;
    [[vk::location(1)]] float4 color : TEXCOORD1;
    [[vk::location(2)]] float2 uv : TEXCOORD2;
};

//only the screen matrix is used, which turns points into the GPU's -1 to 1
cbuffer Transforms : register(b0, space1) {
    float4x4 screen;
    float4x4 world;
};

struct Spot {
    float4 position : SV_Position;
    [[vk::location(0)]] float4 color : TEXCOORD0;
    [[vk::location(1)]] float2 uv : TEXCOORD1;
};

Spot vmain(Corner input) {
    Spot output;
    output.position = mul(float4(input.position, 0.0, 1.0), screen);
    output.color = input.color;
    output.uv = input.uv;
    return output;
}

//the atlas
Texture2D<float4> atlas : register(t0, space2);
SamplerState reader : register(s0, space2);

//each pixel is the corner color, as see_through as the atlas is where it reads
float4 fmain(Spot input) : SV_Target0 {
    return input.color * atlas.Sample(reader, input.uv);
}