#include "mpr.h"

#include <stdio.h>
#include <stdlib.h>

enum MPRLoadResult mpr_load(const char* filepath, struct MPRData* mpr_data)
{
  FILE* file = NULL;

  file = fopen(filepath, "rb");
  if (!file)
  {
    return MPRLoadResult_FileNotFound;
  }

  // Check ID and version number
  {
    uint8_t id[4];
    fread(id, sizeof(id), 1, file);
    if (id[0] != 'M' || id[1] != 'P' || id[2] != 'R')
    {
      fclose(file);
      return MPRLoadResult_InvalidFileType;
    }

    if (id[3] != 1)
    {
      fclose(file);
      return MPRLoadResult_InvalidVersion;
    }
  }

  // Read header
  fread(&mpr_data->block_count, sizeof(mpr_data->block_count), 1, file);

  // Read block data
  if (mpr_data->block_count > 0)
  {
    mpr_data->blocks = malloc(sizeof(*mpr_data->blocks) * mpr_data->block_count);
    if (!mpr_data->blocks)
    {
      fclose(file);
      return MPRLoadResult_OutOfMemory;
    }

    fread(mpr_data->blocks, sizeof(*mpr_data->blocks), mpr_data->block_count, file);
  }

  fclose(file);

  return MPRLoadResult_Success;
}