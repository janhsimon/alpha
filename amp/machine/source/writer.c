#include "writer.h"

#include <map/map_block.h>
#include <map/map_element.h>
#include <map/map_entity.h>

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
  const uint32_t block_count = map_get_block_count();
  const uint32_t entity_count = map_get_entity_count();

  // Header section
  fwrite(&block_count, sizeof(block_count), 1, output_file);
  fwrite(&entity_count, sizeof(entity_count), 1, output_file);

  // Block section
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_block(element_index))
    {
      continue;
    }

    vec3 positions[24], normals[24];
    vec2 uvs[24];
    map_get_block_vertex_data(element_index, positions, normals, uvs);

    for (uint32_t vertex_index = 0; vertex_index < 24; ++vertex_index)
    {
      fwrite(&positions[vertex_index], sizeof(positions[vertex_index]), 1, output_file);
      fwrite(&normals[vertex_index], sizeof(normals[vertex_index]), 1, output_file);
      fwrite(&uvs[vertex_index], sizeof(uvs[vertex_index]), 1, output_file);
    }

    vec3 color;
    map_get_block_color(element_index, color);
    fwrite(&color, sizeof(color), 1, output_file);
  }

  // Entity section
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_entity(element_index))
    {
      continue;
    }

    vec3 position;
    map_get_entity_position(element_index, position);
    fwrite(position, sizeof(position), 1, output_file);

    char id[128];
    map_get_entity_id(element_index, id);
    fwrite(&id, sizeof(id), 1, output_file);
  }

  fclose(output_file);

  return true;
}