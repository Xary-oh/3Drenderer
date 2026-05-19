#define _CRT_SECURE_NO_WARNINGS
#include "objparsing.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <math.h>
#include "stb_image.h"

// ------------------------------------------------------------------
// Temporary dynamic arrays for raw OBJ data
// ------------------------------------------------------------------
typedef struct {
    Vec3* data;
    int count;
    int capacity;
} RawPositions;

typedef struct {
    Vec2* data;
    int count;
    int capacity;
} RawTexCoords;

static void raw_positions_append(RawPositions* rp, Vec3 v) {
    if (rp->count >= rp->capacity) {
        rp->capacity = rp->capacity ? rp->capacity * 2 : 16;
        rp->data = realloc(rp->data, rp->capacity * sizeof(Vec3));
    }
    rp->data[rp->count++] = v;
}

static void raw_texcoords_append(RawTexCoords* rt, Vec2 uv) {
    if (rt->count >= rt->capacity) {
        rt->capacity = rt->capacity ? rt->capacity * 2 : 16;
        rt->data = realloc(rt->data, rt->capacity * sizeof(Vec2));
    }
    rt->data[rt->count++] = uv;
}

// ------------------------------------------------------------------
// Texture cache
// ------------------------------------------------------------------
typedef struct CachedTexture {
    char filename[512];
    unsigned char* data;
    int width, height, channels;
    struct CachedTexture* next;
} CachedTexture;

static CachedTexture* g_texture_cache = NULL;

static unsigned char* load_cached_texture(const char* full_path, int* w, int* h, int* comp) {
    // Search cache
    CachedTexture* node = g_texture_cache;
    while (node) {
        if (strcmp(node->filename, full_path) == 0) {
            *w = node->width;
            *h = node->height;
            *comp = node->channels;
            return node->data;
        }
        node = node->next;
    }
    // Not found – load
    unsigned char* data = stbi_load(full_path, w, h, comp, 0);
    if (!data) return NULL;
    // Store in cache
    CachedTexture* new_node = (CachedTexture*)malloc(sizeof(CachedTexture));
    if (new_node) {
        strncpy(new_node->filename, full_path, 511);
        new_node->filename[511] = '\0';
        new_node->data = data;
        new_node->width = *w;
        new_node->height = *h;
        new_node->channels = *comp;
        new_node->next = g_texture_cache;
        g_texture_cache = new_node;
    }
    return data;
}

static void free_texture_cache(void) {
    CachedTexture* node = g_texture_cache;
    while (node) {
        CachedTexture* next = node->next;
        if (node->data) stbi_image_free(node->data);
        free(node);
        node = next;
    }
    g_texture_cache = NULL;
}

// ------------------------------------------------------------------
// Mesh vertex management (unique position+uv)
// ------------------------------------------------------------------
static int find_or_add_vertex(Mesh* mesh, Vec3 pos, Vec2 uv) {
    for (int i = 0; i < mesh->vertex_count; i++) {
        if (mesh->vertices[i].pos.x == pos.x &&
            mesh->vertices[i].pos.y == pos.y &&
            mesh->vertices[i].pos.z == pos.z &&
            mesh->vertices[i].uv.u == uv.u &&
            mesh->vertices[i].uv.v == uv.v) {
            return i;
        }
    }
    if (mesh->vertex_count >= mesh->vertex_capacity) {
        mesh->vertex_capacity = mesh->vertex_capacity ? mesh->vertex_capacity * 2 : 64;
        mesh->vertices = realloc(mesh->vertices, mesh->vertex_capacity * sizeof(TexturedVertex));
    }
    mesh->vertices[mesh->vertex_count].pos = pos;
    mesh->vertices[mesh->vertex_count].uv = uv;
    return mesh->vertex_count++;
}

static void add_triangle(Mesh* mesh, int i0, int i1, int i2, int material_idx) {
    if (mesh->index_count + 3 > mesh->index_capacity) {
        mesh->index_capacity = mesh->index_capacity ? mesh->index_capacity * 2 : 128;
        mesh->indices = realloc(mesh->indices, mesh->index_capacity * sizeof(int));
    }
    mesh->indices[mesh->index_count++] = i0;
    mesh->indices[mesh->index_count++] = i1;
    mesh->indices[mesh->index_count++] = i2;

    int tri_count = mesh->index_count / 3;
    if (tri_count > mesh->triangle_material_capacity) {
        mesh->triangle_material_capacity = mesh->triangle_material_capacity ? mesh->triangle_material_capacity * 2 : 64;
        mesh->triangle_materials = realloc(mesh->triangle_materials, mesh->triangle_material_capacity * sizeof(int));
    }
    mesh->triangle_materials[tri_count - 1] = material_idx;
}

// ------------------------------------------------------------------
// Helper to extract directory from a file path
// ------------------------------------------------------------------
static void get_directory(const char* filepath, char* out_dir, size_t out_size) {
    const char* last_slash = strrchr(filepath, '\\');
    if (!last_slash) last_slash = strrchr(filepath, '/');
    if (last_slash) {
        size_t len = last_slash - filepath;
        if (len >= out_size) len = out_size - 1;
        strncpy(out_dir, filepath, len);
        out_dir[len] = '\0';
    }
    else {
        out_dir[0] = '\0';
    }
}

// ------------------------------------------------------------------
// Load materials from MTL file
// ------------------------------------------------------------------
static int load_materials(Mesh* mesh, const char* mtl_path, const char* obj_dir) {
    FILE* f = fopen(mtl_path, "r");
    if (!f) return 0;

    char line[1024];
    Material* current_mat = NULL;

    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '\n' || line[0] == '#') continue;

        if (strncmp(line, "newmtl ", 7) == 0) {
            if (mesh->material_count >= mesh->material_capacity) {
                mesh->material_capacity = mesh->material_capacity ? mesh->material_capacity * 2 : 8;
                mesh->materials = realloc(mesh->materials, mesh->material_capacity * sizeof(Material));
                if (!mesh->materials) {
                    fclose(f);
                    return 0;
                }
            }
            current_mat = &mesh->materials[mesh->material_count++];
            memset(current_mat, 0, sizeof(Material));
            sscanf(line + 7, "%63s", current_mat->name);
        }
        else if (strncmp(line, "map_Kd ", 7) == 0) {
            if (!current_mat) continue;

            // Get the entire line after "map_Kd "
            char* tex_path_start = line + 7;
            while (*tex_path_start == ' ' || *tex_path_start == '\t') tex_path_start++;

            // Remove trailing newline/carriage return/spaces
            char* end = tex_path_start + strlen(tex_path_start) - 1;
            while (end >= tex_path_start && (*end == '\n' || *end == '\r' || *end == ' '))
                *end-- = '\0';

            if (strlen(tex_path_start) == 0) continue;

            // If there are flags (e.g., -o, -s), take the last token as filename
            char* last_space = strrchr(tex_path_start, ' ');
            if (last_space) {
                tex_path_start = last_space + 1;
            }

            // Now extract only the filename (last component after \ or /)
            const char* filename = strrchr(tex_path_start, '\\');
            if (!filename) filename = strrchr(tex_path_start, '/');
            if (!filename) filename = tex_path_start;
            else filename++;

            if (strlen(filename) == 0) continue;

            // Build full path relative to OBJ directory
            char full_tex_path[1024];
            if (obj_dir[0] != '\0')
                snprintf(full_tex_path, sizeof(full_tex_path), "%s\\%s", obj_dir, filename);
            else
                snprintf(full_tex_path, sizeof(full_tex_path), "%s", filename);

            // Load texture with caching
            int w, h, comp;
            unsigned char* data = load_cached_texture(full_tex_path, &w, &h, &comp);
            if (data) {
                current_mat->texture_data = data;
                current_mat->tex_width = w;
                current_mat->tex_height = h;
                current_mat->tex_channels = comp;
                printf("Loaded texture: %s (%dx%d, %d channels)\n", filename, w, h, comp);
            }
            else {
                printf("Failed to load texture: %s\n", full_tex_path);
                current_mat->texture_data = NULL;
            }
        }
    }
    fclose(f);
    return mesh->material_count;
}

// ------------------------------------------------------------------
// Main OBJ parser
// ------------------------------------------------------------------
Mesh* mesh_create_from_obj(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) return NULL;

    Mesh* mesh = calloc(1, sizeof(Mesh));
    RawPositions pos = { 0 };
    RawTexCoords uv = { 0 };

    char line[1024];
    int current_material_idx = -1;
    char obj_dir[512];
    get_directory(filename, obj_dir, sizeof(obj_dir));

    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '\n' || line[0] == '#') continue;

        // Vertex positions
        if (strncmp(line, "v ", 2) == 0) {
            Vec3 v;
            if (sscanf(line + 2, "%f %f %f", &v.x, &v.y, &v.z) == 3) {
                raw_positions_append(&pos, v);
            }
        }
        // Texture coordinates
        else if (strncmp(line, "vt ", 3) == 0) {
            Vec2 t;
            if (sscanf(line + 3, "%f %f", &t.u, &t.v) == 2) {
                raw_texcoords_append(&uv, t);
            }
        }
        // Material library
        else if (strncmp(line, "mtllib ", 7) == 0) {
            sscanf(line + 7, "%255s", mesh->mtl_filename);
            if (mesh->mtl_filename[0] != '\0') {
                char mtl_full_path[1024];
                if (obj_dir[0] != '\0')
                    snprintf(mtl_full_path, sizeof(mtl_full_path), "%s\\%s", obj_dir, mesh->mtl_filename);
                else
                    snprintf(mtl_full_path, sizeof(mtl_full_path), "%s", mesh->mtl_filename);
                load_materials(mesh, mtl_full_path, obj_dir);
            }
        }
        // Use material
        else if (strncmp(line, "usemtl ", 7) == 0) {
            char mat_name[64];
            sscanf(line + 7, "%63s", mat_name);
            current_material_idx = -1;
            for (int i = 0; i < mesh->material_count; i++) {
                if (strcmp(mesh->materials[i].name, mat_name) == 0) {
                    current_material_idx = i;
                    break;
                }
            }
            if (current_material_idx == -1)
                printf("Warning: material '%s' not found\n", mat_name);
        }
        // Faces
        else if (strncmp(line, "f ", 2) == 0) {
            int face_pos[64];
            int face_uv[64];
            int face_count = 0;

            char* token = strtok(line + 2, " \t\n");
            while (token && face_count < 64) {
                int p_idx = 0, t_idx = 0, n_idx = 0;
                int matches = sscanf(token, "%d/%d/%d", &p_idx, &t_idx, &n_idx);
                if (matches >= 1 && p_idx != 0) {
                    face_pos[face_count] = p_idx - 1;
                    if (matches >= 2 && t_idx != 0)
                        face_uv[face_count] = t_idx - 1;
                    else
                        face_uv[face_count] = -1;
                    face_count++;
                }
                token = strtok(NULL, " \t\n");
            }

            // Triangulate
            for (int i = 1; i < face_count - 1; i++) {
                int i0 = face_pos[0];
                int i1 = face_pos[i];
                int i2 = face_pos[i + 1];

                Vec3 p0 = pos.data[i0];
                Vec3 p1 = pos.data[i1];
                Vec3 p2 = pos.data[i2];

                Vec2 uv0 = { 0,0 }, uv1 = { 0,0 }, uv2 = { 0,0 };
                if (face_uv[0] >= 0 && face_uv[0] < uv.count) uv0 = uv.data[face_uv[0]];
                if (face_uv[i] >= 0 && face_uv[i] < uv.count) uv1 = uv.data[face_uv[i]];
                if (face_uv[i + 1] >= 0 && face_uv[i + 1] < uv.count) uv2 = uv.data[face_uv[i + 1]];

                int v0 = find_or_add_vertex(mesh, p0, uv0);
                int v1 = find_or_add_vertex(mesh, p1, uv1);
                int v2 = find_or_add_vertex(mesh, p2, uv2);
                add_triangle(mesh, v0, v1, v2, current_material_idx);
            }
        }
    }

    fclose(f);
    free(pos.data);
    free(uv.data);

    if (mesh->vertex_count == 0) {
        mesh_free(mesh);
        return NULL;
    }

    // Center mesh
    Vec3 min = { FLT_MAX, FLT_MAX, FLT_MAX };
    Vec3 max = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
    for (int i = 0; i < mesh->vertex_count; i++) {
        Vec3 p = mesh->vertices[i].pos;
        if (p.x < min.x) min.x = p.x;
        if (p.y < min.y) min.y = p.y;
        if (p.z < min.z) min.z = p.z;
        if (p.x > max.x) max.x = p.x;
        if (p.y > max.y) max.y = p.y;
        if (p.z > max.z) max.z = p.z;
    }
    Vec3 center = {
        (min.x + max.x) * 0.5f,
        (min.y + max.y) * 0.5f,
        (min.z + max.z) * 0.5f
    };
    for (int i = 0; i < mesh->vertex_count; i++) {
        mesh->vertices[i].pos.x -= center.x;
        mesh->vertices[i].pos.y -= center.y;
        mesh->vertices[i].pos.z -= center.z;
        mesh->vertices[i].pos.w = 1.0f;
    }

    return mesh;
}

void mesh_free(Mesh* mesh) {
    if (mesh) {
        free(mesh->vertices);
        free(mesh->indices);
        free(mesh->triangle_materials);
        for (int i = 0; i < mesh->material_count; i++) {
            // Texture data is freed via cache – don't free here to avoid double free.
            // The cache will free them when free_texture_cache() is called.
            // But if you don't call free_texture_cache, you'll leak. We'll free them here as well.
            if (mesh->materials[i].texture_data) {
                // Since the cache also holds a reference, we cannot free here if we want to reuse.
                // For simplicity, we free all cached textures only at program exit.
                // So we skip freeing per‑material.
            }
        }
        free(mesh->materials);
        free(mesh);
    }
}

// Call this at program exit to free all cached textures
void cleanup_texture_cache(void) {
    free_texture_cache();
}