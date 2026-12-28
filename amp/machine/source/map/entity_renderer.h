#pragma once

#include <cglm/types.h>

#include <stdbool.h>

bool generate_entity_renderer();
void destroy_entity_renderer();

enum DrawMapEntitiesMode
{
  DrawMapEntitiesMode_Wireframe,
  DrawMapEntitiesMode_Lit
};
void draw_map_entities(const mat4 view_matrix, const mat4 proj_matrix, enum DrawMapEntitiesMode mode);