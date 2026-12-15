// an Editor's open space: a sky all around, and a grid on the floor (where y is 0)
// it reads the same corners as Triangle.hlsl. a corner's color says which it is: red 1 for the sky, 0 for the floor

struct Corner {
    [[vk::location(0)]] float3 position : TEXCOORD0;
    [[vk::location(1)]] float3 color : TEXCOORD1;
    [[vk::location(2)]] float2 uv : TEXCOORD2;
    [[vk::location(3)]] float3 normal : TEXCOORD3;
};

// screen is the lens and camera with no world, and world only moves the sky's box to where the eye is
cbuffer Transforms : register(b0, space1) {
    float4x4 screen;
    float4x4 world;
};

// what the vertex shader hands on: whether it's sky, and where it is in the world
struct Spot {
    float4 position : SV_Position;
    [[vk::location(0)]] float sky : TEXCOORD0;
    [[vk::location(1)]] float3 place : TEXCOORD1;
};

Spot vmain(Corner input) {
    Spot output;
    float3 place = input.position;
    if (input.color.x > 0.5) {
        place = mul(float4(input.position, 1.0), world).xyz;
    }
    output.position = mul(float4(place, 1.0), screen);
    output.position.z = (output.position.z + output.position.w) * 0.5;
    // the sky is pushed all the way to the back, so everything else draws in front of it
    if (input.color.x > 0.5) {
        output.position.z = output.position.w * 0.9999;
    }
    output.sky = input.color.x;
    output.place = place;
    return output;
}

// the same Lighting the models get: only eye (where the camera is) is used here
cbuffer Lighting : register(b0, space3) {
    float4 sunDir;
    float4 sunColor;
    float4 ambient;
    float4 eye;
    float4 look;
};

// the colors: the sky straight up, at the horizon, and below it, then the lines
static const float3 skyTop = float3(0.12, 0.12, 0.15);
static const float3 skyHorizon = float3(0.24, 0.24, 0.29);
static const float3 skyBelow = float3(0.15, 0.15, 0.17);
static const float3 smallLine = float3(0.28, 0.28, 0.32);
static const float3 bigLine = float3(0.38, 0.38, 0.44);
static const float3 xLine = float3(0.878, 0.376, 0.353); // the X axis, red like the Inspector's X
static const float3 zLine = float3(0.353, 0.557, 0.878); // the Z axis, blue like the Inspector's Z

// the sky's color looking along dir
float3 SkyColor(float3 dir) {
    if (dir.y > 0.0) {
        return lerp(skyHorizon, skyTop, pow(dir.y, 0.5));
    }
    return lerp(skyHorizon, skyBelow, saturate(-dir.y * 8.0));
}

// how much of a grid line covers this pixel, for lines every 'apart' units along x and z, about a pixel wide.
// lines that crowd closer than a few pixels fade away, so far off (or zoomed out) the grid doesn't turn to mush
float Lines(float2 at, float apart) {
    float2 cell = at / apart;
    float2 perPixel = fwidth(cell);
    float2 off = abs(frac(cell - 0.5) - 0.5) / perPixel;
    float on = 1.0 - min(min(off.x, off.y), 1.0);
    float crowd = max(perPixel.x, perPixel.y);
    return on * saturate((0.3 - crowd) / 0.2);
}

// how much of an axis line (where d is 0) covers this pixel, a little wider than the grid's
float Axis(float d) {
    return 1.0 - min(abs(d) / (fwidth(d) * 1.5), 1.0);
}

float4 fmain(Spot input) : SV_Target0 {
    float3 dir = normalize(input.place - eye.xyz);
    float3 back = SkyColor(dir);
    float small = Lines(input.place.xz, 1.0) * 0.6;
    float big = Lines(input.place.xz, 10.0);
    float alongX = Axis(input.place.z);
    float alongZ = Axis(input.place.x);
    if (input.sky > 0.5) {
        return float4(back, 1.0);
    }

    // the floor fades out before the lens's far end (100)
    float near = 1.0 - smoothstep(50.0, 90.0, distance(input.place, eye.xyz));
    small *= near;
    big *= near;
    alongX *= near;
    alongZ *= near;

    // the floor only shows its lines: everywhere else it lets the sky show through
    if (max(max(small, big), max(alongX, alongZ)) < 0.01) {
        discard;
    }
    float3 col = lerp(back, smallLine, small);
    col = lerp(col, bigLine, big);
    col = lerp(col, xLine, alongX);
    col = lerp(col, zLine, alongZ);
    return float4(col, 1.0);
}