#pragma once

#include <cglm/types.h>

struct Element;
struct Viewport;

void update_block_uvs(struct Element* block);
void map_move_selection(vec3 first_vertex_position);
void map_nudge_selection(const struct Viewport* viewport, vec2 direction);
void map_scale_selection(vec3 new_min, vec3 new_max);
void map_rotate_selection(float degrees);