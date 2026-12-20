#pragma once

#include <cglm/types.h>

#include <stdbool.h>
#include <stdint.h>

struct Viewport;

void generate_map();
void destroy_map();

uint32_t map_get_element_count();
uint32_t map_get_block_count();
uint32_t map_get_entity_count();

uint32_t map_get_element_vertices_index(uint32_t element_index);

void* map_get_raw_block_vertex_data();
void* map_get_raw_entity_vertex_data();

void map_get_element_bbox(uint32_t element_index, vec3 min, vec3 max);

bool map_is_element_block(uint32_t element_index);
bool map_is_element_entity(uint32_t element_index);

void map_get_block_triangle_positions(uint32_t element_index, uint32_t triangle_index, vec3 a, vec3 b, vec3 c);
void map_get_block_color(uint32_t element_index, vec3 color);
void map_set_block_color(uint32_t element_index, vec3 color);
void map_get_block_vertices(uint32_t element_index, vec3 positions[24], vec3 normals[24], vec2 uvs[24]);
void map_get_block_center(uint32_t element_index, vec3 center);

void map_get_entity_position(uint32_t element_index, vec3 position);
void map_get_entity_id(uint32_t element_index, char id[128]);
void map_set_entity_id(uint32_t element_index, char id[128]);

void map_deselect_element(uint32_t element_index);
void map_deselect_all_elements();

uint32_t map_get_last_added_element_index();

enum ElementSelectionFilter
{
  ElementSelectionFilter_All,
  ElementSelectionFilter_OnlySelected,
  ElementSelectionFilter_OnlyUnselected
};
enum BlockAreaFilter
{
  BlockAreaFilter_All,
  BlockAreaFilter_OnlyCenter,
  BlockAreaFilter_OnlyEdges
};
bool map_get_closest_element_to(struct Viewport* viewport,
                                vec2 mouse_position,
                                enum ElementSelectionFilter selection_filter,
                                enum BlockAreaFilter area_filter,
                                uint32_t* out_element_index,
                                float* out_distance);

bool map_pick_element_at(vec3 ray_origin, vec3 ray_direction, uint32_t* out_element_index, float* out_distance);

bool map_is_element_selected(uint32_t element_index);
void map_select_element(uint32_t element_index);
bool map_is_mouse_in_selection_bbox(struct Viewport* viewport, vec2 mouse_position);
void map_select_elements_in_bbox(vec3 min, vec3 max);

enum MapSelectionInfo
{
  MapSelectionInfo_None,
  MapSelectionInfo_Single,
  MapSelectionInfo_Multi
};
enum MapSelectionInfo map_get_selection_info(uint32_t* single_selected_element_index);
void map_get_selection_bbox_world(vec3 min, vec3 max);
void map_get_selection_first_vertex(vec3 v);

void map_move_selection(vec3 first_vertex_position);
void map_nudge_selection(const struct Viewport* viewport, vec2 direction);
void map_scale_selection(vec3 new_min, vec3 new_max);
void map_rotate_selection(float degrees);

void map_add_block(vec3 min, vec3 max); // In worldspace
void map_add_block_vertices(vec3 positions[24], vec3 normals[24], vec2 uvs[24]);

void map_add_entity(vec3 position, const char id[128]);

void map_duplicate_selection();
void map_delete_selection();