#include "writer.h"

#include <map/map.h>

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

  const uint32_t block_count = map_get_block_count();
  fwrite(&block_count, sizeof(block_count), 1, output_file);

  for (uint32_t block_index = 0; block_index < block_count; ++block_index)
  {
    vec3 min, max;
    map_get_block_bbox(block_index, min, max);

    fwrite(&min, sizeof(min), 1, output_file);
    fwrite(&max, sizeof(max), 1, output_file);

    vec3 color;
    map_get_block_color(block_index, color);
    fwrite(&color, sizeof(color), 1, output_file);
  }

  fclose(output_file);

  return true;
}