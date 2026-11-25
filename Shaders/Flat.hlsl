//one corner of a box as KeyLang sends it: where it is in points and its color
struct Corner {
    [[vk::location(0)]] float2 position : TEXCOORD0;
    [[vk::location(1)]] float4 color : TEXCOORD1;
};

//only the screen matrix is used, which turns points into the GPU's -1 to 1
cbuffer Transforms : register(b0, space1) {
    float4x4 screen;
    float4x4 world;
};

struct Spot {
    float4 position : SV_Position;
    [[vk::location(0)]] float4 color : TEXCOORD0;
};

Spot vmain(Corner input) {
    Spot output;
    output.position = mul(float4(input.position, 0.0, 1.0), screen);
    output.color = input.color;
    return output;
}

float4 fmain(Spot input) : SC_Target0 { 
    return input.color;
}