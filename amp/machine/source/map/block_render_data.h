#pragma once

#include <cglm/types.h>

#include <stdint.h>

#define VERTEX_COUNT_PER_BLOCK 24

void init_block_render_data(uint32_t initial_capacity);
void free_block_render_data();

uint32_t block_render_data_get_block_count();

const void* block_render_data_get_raw();
uint32_t block_render_data_get_size(); // In bytes

const void* block_render_data_get_indices_raw();
uint32_t block_render_data_get_indices_size(); // In bytes

uint32_t block_render_data_get_vertex_size(); // In bytes

void block_render_data_add_block();
void block_render_data_remove_block(uint32_t element_index);

void block_render_data_get_vertex_position(uint32_t element_index, uint32_t vertex_index, vec3 position);
void block_render_data_get_vertex_normal(uint32_t element_index, uint32_t vertex_index, vec3 normal);
void block_render_data_get_vertex_uv(uint32_t element_index, uint32_t vertex_index, vec2 uv);

void block_render_data_set_vertex_position(uint32_t element_index, uint32_t vertex_index, vec3 position);
void block_render_data_set_vertex_normal(uint32_t element_index, uint32_t vertex_index, vec3 normal);
void block_render_data_set_vertex_uv(uint32_t element_index, uint32_t vertex_index, vec2 uv);

void block_render_data_get_wireframe_edge(uint32_t element_index, uint32_t edge_index, vec3 from, vec3 to);
void block_render_data_get_triangle(uint32_t element_index, uint32_t triangle_index, vec3 a, vec3 b, vec3 c);

void block_render_data_get_wireframe_color(uint32_t element_index, vec3 wireframe_color);
void block_render_data_set_wireframe_color(uint32_t element_index, vec3 wireframe_color);

void block_render_data_get_texture_tint(uint32_t element_index, vec3 texture_tint);
void block_render_data_set_texture_tint(uint32_t element_index, vec3 texture_tint);

void block_render_data_set_block_bbox(uint32_t element_index, vec3 min, vec3 max);

void block_render_data_update_uvs(uint32_t element_index);