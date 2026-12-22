#pragma once

#include <cglm/types.h>

#include <stdbool.h>
#include <stdint.h>

struct Viewport;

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