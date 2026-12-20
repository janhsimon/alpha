#pragma once

#include <cglm/types.h>

#include <stdbool.h>

struct Camera;

bool generate_entity_renderer();
void destroy_entity_renderer();

enum DrawMapEntitiesMode
{
  DrawMapEntitiesMode_Wireframe,
  DrawMapEntitiesMode_Lit
};
void draw_map_entities(struct Camera* camera,
                       vec2 viewport_size,
                       const mat4 viewproj_matrix,
                       enum DrawMapEntitiesMode mode);