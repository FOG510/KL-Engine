// KlangModel.c: reads .glb and .gltf models with cgltf, and hands Model.klang their corners
#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
#include <math.h>

// The model that was read last (cgltf's own description of it)
static cgltf_data *model = 0;

// Reads a model file and the data it points to; 1 if it worked, 0 if not
int km_load(const char *path) {
    cgltf_options options = {0};
    if (model) { cgltf_free(model); model = 0; }
    if (cgltf_parse_file(&options, path, &model) != cgltf_result_success) return 0;
    if (cgltf_load_buffers(&options, model, path) != cgltf_result_success) {
        cgltf_free(model);
        model = 0;
        return 0;
    }
    return 1;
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

// Writes every corner as 6 floats: its position, then its color (24 bytes each, like KeyLang's Vertex). Each corner
// is placed where its node puts it, then the whole model is sized to fit from -0.5 to 0.5. Until there are lights,
// the color shows which way each face points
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
            cgltf_accessor *positions = 0, *normals = 0;
            for (cgltf_size a = 0; a < part->attributes_count; a++) {
                if (part->attributes[a].type == cgltf_attribute_type_position) positions = part->attributes[a].data;
                if (part->attributes[a].type == cgltf_attribute_type_normal) normals = part->attributes[a].data;
            }
            if (!positions) continue;
            for (cgltf_size i = 0; i < count; i++) {
                cgltf_size k = part->indices ? cgltf_accessor_read_index(part->indices, i) : i;
                float v[3] = { 0, 0, 0 }, nv[3] = { 0, 0, 1 };
                cgltf_accessor_read_float(positions, k, v, 3);
                if (normals) cgltf_accessor_read_float(normals, k, nv, 3);
                float *o = out + at * 6;
                for (int c = 0; c < 3; c++) {
                    o[c] = m[c] * v[0] + m[4 + c] * v[1] + m[8 + c] * v[2] + m[12 + c];
                    if (o[c] < low[c]) low[c] = o[c];
                    if (o[c] > high[c]) high[c] = o[c];
                }
                float w[3], len;
                for (int c = 0; c < 3; c++) w[c] = m[c] * nv[0] + m[4 + c] * nv[1] + m[8 + c] * nv[2];
                len = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
                for (int c = 0; c < 3; c++) o[3 + c] = len > 0 ? w[c] / len * 0.5f + 0.5f : 0.8f;
                at++;
            }
        }
    }
    // sized to fit: the middle at 0, the longest side 1
    float size = 0;
    for (int c = 0; c < 3; c++) if (high[c] - low[c] > size) size = high[c] - low[c];
    if (size <= 0) size = 1;
    for (cgltf_size i = 0; i < at; i++) {
        for (int c = 0; c < 3; c++) out[i * 6 + c] = (out[i * 6 + c] - (low[c] + high[c]) * 0.5f) / size;
    }
}

// Lets go of the model
void km_free(void) {
    if (model) { cgltf_free(model); model = 0; }
}