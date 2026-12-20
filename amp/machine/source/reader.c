#include "reader.h"

#include <map/map.h>

#include <mpr/mpr.h>

#include <cglm/vec2.h>
#include <cglm/vec3.h>

#include <stdio.h>

bool read_map(const char* filepath)
{
  struct MPRData mpr_data;
  const enum MPRLoadResult result = mpr_load(filepath, &mpr_data);
  if (result == MPRLoadResult_FileNotFound)
  {
    printf("Error: Failed to load MPR file (file not found)\n");
  }
  else if (result == MPRLoadResult_InvalidFileType)
  {
    printf("Error: Failed to load MPR file (invalid file type)\n");
  }
  else if (result == MPRLoadResult_InvalidVersion)
  {
    printf("Error: Failed to load MPR file (invalid version)\n");
  }
  else if (result == MPRLoadResult_OutOfMemory)
  {
    printf("Error: Failed to load MPR file (out of memory)\n");
  }

  if (result != MPRLoadResult_Success)
  {
    return false;
  }

  destroy_map();
  generate_map();

  for (uint32_t block_index = 0; block_index < mpr_data.block_count; ++block_index)
  {
    vec3 positions[24], normals[24];
    vec2 uvs[24];

    for (uint32_t vertex_index = 0; vertex_index < 24; ++vertex_index)
    {
      glm_vec3_copy(mpr_data.blocks[block_index].vertices[vertex_index].position, positions[vertex_index]);
      glm_vec3_copy(mpr_data.blocks[block_index].vertices[vertex_index].normal, normals[vertex_index]);
      glm_vec2_copy(mpr_data.blocks[block_index].vertices[vertex_index].uv, uvs[vertex_index]);
    }

    map_add_block_vertices(positions, normals, uvs);

    map_set_block_color(block_index, mpr_data.blocks[block_index].color);
  }

  for (uint32_t entity_index = 0; entity_index < mpr_data.entity_count; ++entity_index)
  {
    vec3 position;
    glm_vec3_copy(mpr_data.entities[entity_index].position, position);

    map_add_entity(position, mpr_data.entities[entity_index].id);
  }

  return true;
}