#pragma once

#include <cglm/types.h>

#include <stdbool.h>
#include <stdint.h>

struct Viewport;

void map_deselect_element(uint32_t element_index);
void map_deselect_all_elements();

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

void map_duplicate_selection();
void map_delete_selection();