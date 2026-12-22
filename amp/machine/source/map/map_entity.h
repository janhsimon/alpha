#pragma once

#include <cglm/types.h>

#include <stdint.h>

uint32_t map_get_entity_count();

void* map_get_raw_entity_vertex_data();

void map_get_entity_position(uint32_t element_index, vec3 position);
void map_get_entity_id(uint32_t element_index, char id[128]);
void map_set_entity_id(uint32_t element_index, char id[128]);

void add_empty_entity();
void map_add_entity(vec3 position, const char id[128]);