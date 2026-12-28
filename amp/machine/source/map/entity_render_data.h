#pragma once

#include <cglm/types.h>

#include <stdint.h>

void init_entity_render_data(uint32_t initial_capcity);
void free_entity_render_data();

uint32_t entity_render_data_get_entity_count();

void* entity_render_data_get_raw();
uint32_t entity_render_data_get_size(); // In bytes

void entity_render_data_add_entity();
void entity_render_data_remove_entity(uint32_t element_index);

void entity_render_data_get_position(uint32_t element_index, vec3 position);
void entity_render_data_set_position(uint32_t element_index, vec3 position);

void entity_render_data_get_texture_tint(uint32_t element_index, vec3 texture_tint);
void entity_render_data_set_texture_tint(uint32_t element_index, vec3 texture_tint);