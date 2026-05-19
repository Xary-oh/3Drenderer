#ifndef OBJ_PARSING_H
#define OBJ_PARSING_H

#include "vec3.h"

typedef struct {
    float u;
    float v;
} Vec2;

typedef struct {
    Vec3 pos;
    Vec2 uv;
} TexturedVertex;

typedef struct Material {
    char name[64];
    unsigned char* texture_data;
    int tex_width, tex_height, tex_channels;
} Material;

typedef struct Mesh {
    TexturedVertex* vertices;
    int vertex_count;
    int vertex_capacity;

    int* indices;
    int index_count;
    int index_capacity;

    Material* materials;
    int material_count;
    int material_capacity;

    int* triangle_materials;
    int triangle_material_capacity;

    char mtl_filename[256];
} Mesh;

Mesh* mesh_create_from_obj(const char* filename);
void mesh_free(Mesh* mesh);

#endif