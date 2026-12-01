#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//white, with the letter's shape in the see through byte
//its bottom right is solid white, for plain boxes

#define ATLAS 512
static unsigned char *atlas = 0;

//where each letter sits in the atlas and how to place it
static stbtt_bakedchar letters[95];

//pixels per point, and the fonts height above the line and from line to line, in points
static float density = 1, ascent = 0, line = 0;

int kf_load(const char *path, float size, float pixels_per_point) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long length = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = malloc(length);
    if (!data || fread(data, 1, length, f) != (size_t)length) { fclose(f); free(data); return 0; }
    fclose(f);

    stbtt_fontinfo font;
    if (!stbtt_InitFont(&font, data, stbtt_GetFontOffsetForIndex(data, 0))) { free(data); return 0; }
    density = pixels_per_point > 0 ? pixels_per_point : 1;
    float scale = stbtt_ScaleForPixelHeight(&font, size * density);
    int up, down, gap;
    stbtt_GetFontVMetrics(&font, &up, &down, &gap);
    ascent = up * scale / density;
    line = (up - down + gap) * scale / density;

    //the letter's shapes
    unsigned char *shapes = calloc(ATLAS * ATLAS, 1);
    int fitted = stbtt_BakeFontBitmap(data, stbtt_GetFontOffsetForIndex(data, 0), size * density, shapes, ATLAS, ATLAS, 32, 95, letters);
    free(data);
    if (fitted <= 0) { free(shapes); return 0; } //not every letter fitted
    for (int y = ATLAS - 4; y < ATLAS; y++) for (int x = ATLAS - 4; x < ATLAS; x++) shapes [y * ATLAS + x] = 255;
    free(atlas);
    atlas = malloc(ATLAS * ATLAS * 4);
    for (int i = 0; i < ATLAS * ATLAS; i++) {
        atlas[i * 4] = atlas[i * 4 + 1] = atlas[i * 4 + 2] = 255;
        atlas[i * 4 + 3] = shapes[i];
    }
    free(shapes);
    return 1;
}

//the atlas's width and height 
int kf_atlas_size(void) { return ATLAS; }
void kf_atlas_read(unsigned char *out) { if (atlas) memcpy(out, atlas, ATLAS * ATLAS * 4); } 

//from one line of text to the next
float kf_line_height(void) { return line; }

//how wide the text is
float kf_width(const char *text) {
    float width = 0;
    for (const unsigned char *c = (const unsigned char *)text; *c; c++) {
        if (*c >= 32 && *c <= 126) width += letters[*c - 32].xadvance / density;
    }
    return width;
}

// lays text out with its top-left at x, y (in points)
int kf_layout(const char *text, float x, float y, float *out) {
    float pen_x = x * density, pen_y = (y + ascent) * density;
    int corners = 0;
    for (const unsigned char *c = (const unsigned char *)text; *c; c++) {
        if (*c < 32 || *c > 126) continue;
        stbtt_aligned_quad q;
        stbtt_GetBakedQuad(letters, ATLAS, ATLAS, *c - 32, &pen_x, &pen_y, &q, 1);
        if (out) {
            float spots [6][4] = {
                { q.x0, q.y0, q.s0, q.t0 },
                { q.x1, q.y0, q.s1, q.t0 },
                { q.x1, q.y1, q.s1, q.t1 },
                { q.x0, q.y0, q.s0, q.t0 },
                { q.x1, q.y1, q.s1, q.t1 },
                { q.x0, q.y1, q.s0, q.t1 },
            };
            for (int k = 0; k < 6; k++) {
                float *o = out + (corners + k) * 4;
                o[0] = spots[k][0] / density;
                o[1] = spots[k][1] / density;
                o[2] = spots[k][2];
                o[3] = spots[k][3];
            }
        }
        corners += 6;
    }
    return corners;
}