// KlangModel.c: reads .glb and .gltf models with cgltf (and their pictures with stb_image), and hands Model.klang
// their corners and picture
#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// The model that was read last (cgltf's own description of it), and its picture: red, green, blue and see-through,
// one byte each for every pixel, row by row from the top
static cgltf_data *model = 0;
static unsigned char *pixels = 0;
static int picture_width = 0, picture_height = 0;

// Lets go of the model and its picture
void km_free(void) {
    if (model) { cgltf_free(model); model = 0; }
    if (pixels) { stbi_image_free(pixels); pixels = 0; }
    picture_width = 0;
    picture_height = 0;
}

// The picture a part is painted with: its material's base color texture, if it has one
static cgltf_image *part_picture(const cgltf_primitive *part) {
    cgltf_material *material = part->material;
    if (!material || !material->has_pbr_metallic_roughness) return 0;
    cgltf_texture *texture = material->pbr_metallic_roughness.base_color_texture.texture;
    return texture ? texture->image : 0;
}

// Reads the first picture any part is painted with: from inside the file (a .glb), or from a file next to it
static void load_picture(const char *path) {
    int channels;
    for (cgltf_size m = 0; m < model->meshes_count && !pixels; m++) {
        for (cgltf_size p = 0; p < model->meshes[m].primitives_count && !pixels; p++) {
            cgltf_image *image = part_picture(&model->meshes[m].primitives[p]);
            if (!image) continue;
            if (image->buffer_view) {
                cgltf_buffer_view *view = image->buffer_view;
                const unsigned char *data = (const unsigned char *)view->buffer->data + view->offset;
                pixels = stbi_load_from_memory(data, (int)view->size, &picture_width, &picture_height, &channels, 4);
            } else if (image->uri) {
                char full[1024];
                const char *slash = strrchr(path, '/');
                int folder = slash ? (int)(slash - path) + 1 : 0;
                snprintf(full, sizeof full, "%.*s%s", folder, path, image->uri);
                pixels = stbi_load(full, &picture_width, &picture_height, &channels, 4);
            }
        }
    }
    if (!pixels) { picture_width = 0; picture_height = 0; }
}

// Reads a model file, the data it points to and its picture; 1 if it worked, 0 if not
int km_load(const char *path) {
    cgltf_options options = {0};
    km_free();
    if (cgltf_parse_file(&options, path, &model) != cgltf_result_success) return 0;
    if (cgltf_load_buffers(&options, model, path) != cgltf_result_success) {
        km_free();
        return 0;
    }
    load_picture(path);
    return 1;
}
// Makes a direction one unit long 
static void unit(float *d) {
    float length = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (length > 0) for (int c = 0; c < 3; c++) d[c] /= length;
}
//gives a triangles 3 corners (11 floats each) the way the triangle faces: out of the side it's corners go around counter clockwise
static void face_normals(float *corners) {
    float *a = corners, *b = corners + 11, *c = corners + 22;
    float ab[3], ac[3], n[3];
    for (int i = 0; i < 3; i++) { ab[i] = b[i] - a[i]; ac[i] = c[i] - a[i]; }
    n[0] = ab[1] * ac[2] - ab[2] * ac[1];
    n[1] = ab[2] * ac[0] - ab[0] * ac[2];
    n[2] = ab[0] * ac[1] - ab[1] * ac[0];
    unit(n);
    for (int k = 0; k < 3; k++) for (int i = 0; i < 3; i++) corners[k * 11 + 8 + i] = n[i];
}
// How many corners one part of a mesh draws: its index count, or its corner count when it has no indices
static cgltf_size part_corners(const cgltf_primitive *part) {
    if (part->type != cgltf_primitive_type_triangles) return 0;
    if (part->indices) return part->indices->count;
    for (cgltf_size a = 0; a < part->attributes_count; a++) {
        if (part->attributes[a].type == cgltf_attribute_type_position) return part->attributes[a].data->count;
    }
    return 0;
}

// How many corners the whole model has, every 3 one triangle
int km_corners(void) {
    cgltf_size total = 0;
    if (!model) return 0;
    for (cgltf_size n = 0; n < model->nodes_count; n++) {
        cgltf_mesh *mesh = model->nodes[n].mesh;
        if (!mesh) continue;
        for (cgltf_size p = 0; p < mesh->primitives_count; p++) total += part_corners(&mesh->primitives[p]);
    }
    return (int)total;
}

// Writes every corner as 11 floats: its position, its color and where it sits on the picture (32 bytes each, like
// KeyLang's Vertex). Each corner is placed where its node puts it, then the whole model is sized to fit from -0.5 to
// 0.5. The color is its material's base color, which the picture is multiplied by (white when it has none)
void km_read(float *out) {
    float low[3] = { 1e30f, 1e30f, 1e30f }, high[3] = { -1e30f, -1e30f, -1e30f };
    cgltf_size at = 0;
    if (!model) return;
    for (cgltf_size n = 0; n < model->nodes_count; n++) {
        cgltf_node *node = &model->nodes[n];
        if (!node->mesh) continue;
        float m[16];
        cgltf_node_transform_world(node, m);
        for (cgltf_size p = 0; p < node->mesh->primitives_count; p++) {
            cgltf_primitive *part = &node->mesh->primitives[p];
            cgltf_size count = part_corners(part);
            cgltf_accessor *positions = 0, *spots = 0, *normals = 0;
            for (cgltf_size a = 0; a < part->attributes_count; a++) {
                cgltf_attribute *attribute = &part->attributes[a];
                if (attribute->type == cgltf_attribute_type_position) positions = attribute->data;
                if (attribute->type == cgltf_attribute_type_texcoord && attribute->index == 0) spots = attribute->data;
                if (attribute->type == cgltf_attribute_type_normal) normals = attribute->data;
            }
            if (!positions) continue;
            float color[3] = { 1, 1, 1 };
            if (part->material && part->material->has_pbr_metallic_roughness) {
                for (int c = 0; c < 3; c++) color[c] = part->material->pbr_metallic_roughness.base_color_factor[c];
            }
            for (cgltf_size i = 0; i < count; i++) {
                cgltf_size k = part->indices ? cgltf_accessor_read_index(part->indices, i) : i;
                float v[3] = { 0, 0, 0 }, uv[2] = { 0, 0 }, n[3] = { 0, 0, 0};
                cgltf_accessor_read_float(positions, k, v, 3);
                if (spots) cgltf_accessor_read_float(spots, k, uv, 2);
                if (normals) cgltf_accessor_read_float(normals, k, n, 3);
                float *o = out + at * 11;
                for (int c = 0; c < 3; c++) {
                    o[c] = m[c] * v[0] + m[4 + c] * v[1] + m[8 + c] * v[2] + m[12 + c];
                    if (o[c] < low[c]) low[c] = o[c];
                    if (o[c] > high[c]) high[c] = o[c];
                    o[3 + c] = color[c];
                    o[8 + c] = m[c] * n[0] + m[4 + c] * n[1] + m[8 + c] * n[2]; // turned, not moved
                }
                o[6] = uv[0];
                o[7] = uv[1];
                if (!normals && i % 3 == 2) face_normals(out + (at - 2) * 11);
                unit(o + 8);
                at++;
            }
        }
    }
    // sized to fit: the middle at 0, the longest side 1
    float size = 0;
    for (int c = 0; c < 3; c++) if (high[c] - low[c] > size) size = high[c] - low[c];
    if (size <= 0) size = 1;
    for (cgltf_size i = 0; i < at; i++) {
        for (int c = 0; c < 3; c++) out[i * 11 + c] = (out[i * 11 + c] - (low[c] + high[c]) * 0.5f) / size;
    }
}

// The picture's size in pixels; 1 if the model has a picture, 0 if not
int km_picture_size(int *width, int *height) {
    *width = picture_width;
    *height = picture_height;
    return pixels ? 1 : 0;
}

// Copies the picture's bytes: 4 for each pixel, row by row from the top
void km_picture_read(unsigned char *out) {
    if (pixels) memcpy(out, pixels, (size_t)picture_width * picture_height * 4);
}

// Reads a picture file on it's own
int km_load_picture(const char *path) {
    int channels;
    km_free();
    pixels = stbi_load(path, &picture_width, &picture_height, &channels, 4);
    if (!pixels) { picture_width = 0; picture_height = 0; return 0; }
    return 1;
}