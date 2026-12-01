#include "reader.h"

#include <map/map.h>

#include <mpr/mpr.h>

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
    map_add_block(mpr_data.blocks[block_index].min, mpr_data.blocks[block_index].max);
    map_set_block_color(block_index, mpr_data.blocks[block_index].color);
  }

  return true;
}