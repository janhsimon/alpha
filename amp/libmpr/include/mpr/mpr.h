#pragma once

#include <stdint.h>

struct MPRData
{
  uint32_t block_count;

  struct
  {
    float min[3], max[3];
    float color[3];
  }* blocks;
};

enum MPRLoadResult
{
  MPRLoadResult_Success,
  MPRLoadResult_OutOfMemory,
  MPRLoadResult_FileNotFound,
  MPRLoadResult_InvalidFileType,
  MPRLoadResult_InvalidVersion
};
enum MPRLoadResult mpr_load(const char* filepath, struct MPRData* mpr_data);