#pragma once

#include <cglm/types.h>

#include <stdbool.h>
#include <stdint.h>

enum ElementType
{
  ElementType_Block,
  ElementType_Entity
};

void generate_map();
void destroy_map();

// Element functionality
uint32_t map_get_element_count();
enum ElementType map_get_element_type(uint32_t element_index);
bool map_is_element_selected(uint32_t element_index);
void map_set_element_selected(uint32_t element_index, bool selected);
uint32_t map_get_element_render_data_index(uint32_t element_index);
void map_get_element_center(uint32_t element_index, vec3 center);
void map_get_element_bbox(uint32_t element_index, vec3 min, vec3 max);
uint32_t map_get_last_added_element_index();
void map_delete_element(uint32_t element_index);

// Block functionality
void map_add_empty_block();
void map_add_block(vec3 min, vec3 max); // In worldspace
void map_add_block_vertices(vec3 positions[24], vec3 normals[24], vec2 uvs[24], vec3 wireframe_color);
void map_get_block_wireframe_color(uint32_t element_index, vec3 wireframe_color);
void map_set_block_wireframe_color(uint32_t element_index, vec3 wireframe_color);

// Entity functionality
void map_add_empty_entity();
void map_add_entity(vec3 position, const char id[128]);
void map_get_entity_id(uint32_t element_index, char id[128]);
void map_set_entity_id(uint32_t element_index, const char id[128]);