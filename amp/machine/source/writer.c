#include "writer.h"

#include "map/block_render_data.h"
#include "map/entity_render_data.h"
#include "map/map.h"

#include <assert.h>
#include <stdio.h>

bool write_map(const char* filepath)
{
  FILE* output_file = NULL;

  output_file = fopen(filepath, "wb");
  assert(output_file);

  // Write the magic number
  {
    const char id[4] = "MPR\1";
    fwrite(id, sizeof(id), 1, output_file);
  }

  const uint32_t element_count = map_get_element_count();
  const uint32_t block_count = block_render_data_get_block_count();
  const uint32_t entity_count = entity_render_data_get_entity_count();

  // Header section
  fwrite(&block_count, sizeof(block_count), 1, output_file);
  fwrite(&entity_count, sizeof(entity_count), 1, output_file);

  // Block section
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (map_get_element_type(element_index) != ElementType_Block)
    {
      continue;
    }

    for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
    {
      vec3 position, normal;
      vec2 uv;
      block_render_data_get_vertex_position(element_index, vertex_index, position);
      block_render_data_get_vertex_normal(element_index, vertex_index, normal);
      block_render_data_get_vertex_uv(element_index, vertex_index, uv);

      fwrite(position, sizeof(position), 1, output_file);
      fwrite(normal, sizeof(normal), 1, output_file);
      fwrite(uv, sizeof(uv), 1, output_file);
    }

    vec3 wireframe_color;
    block_render_data_get_wireframe_color(element_index, wireframe_color);
    fwrite(wireframe_color, sizeof(wireframe_color), 1, output_file);
  }

  // Entity section
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (map_get_element_type(element_index) != ElementType_Entity)
    {
      continue;
    }

    vec3 position;
    entity_render_data_get_position(element_index, position);
    fwrite(position, sizeof(position), 1, output_file);

    char id[128];
    map_get_entity_id(element_index, id);
    fwrite(&id, sizeof(id), 1, output_file);
  }

  fclose(output_file);

  return true;
}