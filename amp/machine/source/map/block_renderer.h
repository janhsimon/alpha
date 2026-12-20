#pragma once

#include <cglm/types.h>

#include <stdbool.h>

struct Camera;

bool generate_block_renderer();
void destroy_block_renderer();

enum DrawMapBlocksMode
{
  DrawMapBlocksMode_Wireframe,
  DrawMapBlocksMode_Lit
};
void draw_map_blocks(struct Camera* camera,
                     vec2 viewport_size,
                     const mat4 viewproj_matrix,
                     enum DrawMapBlocksMode mode);