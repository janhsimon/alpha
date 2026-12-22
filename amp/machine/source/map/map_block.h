#pragma once

#include <cglm/types.h>

#include <stdint.h>

uint32_t map_get_block_count();

void* map_get_raw_block_vertex_data();

void map_get_block_triangle_positions(uint32_t element_index, uint32_t triangle_index, vec3 a, vec3 b, vec3 c);
void map_get_block_color(uint32_t element_index, vec3 color);
void map_set_block_color(uint32_t element_index, vec3 color);
void map_get_block_vertex_data(uint32_t element_index, vec3 positions[24], vec3 normals[24], vec2 uvs[24]);
void map_get_block_center(uint32_t element_index, vec3 center);

void set_block(struct Element* block, vec3 min, vec3 max);

void add_empty_block();
void map_add_block(vec3 min, vec3 max); // In worldspace
void map_add_block_vertices(vec3 positions[24], vec3 normals[24], vec2 uvs[24]);