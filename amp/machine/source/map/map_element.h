#pragma once

#include <cglm/types.h>

#include <stdbool.h>
#include <stdint.h>

uint32_t map_get_element_count();

uint32_t map_get_element_vertices_index(uint32_t element_index);

void map_get_element_bbox(uint32_t element_index, vec3 min, vec3 max);

bool map_is_element_block(uint32_t element_index);
bool map_is_element_entity(uint32_t element_index);

uint32_t map_get_last_added_element_index();