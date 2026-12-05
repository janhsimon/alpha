#pragma once

#include <stdint.h>

struct MPRData
{
  uint32_t block_count;

  struct
  {
    struct
    {
      float position[3], normal[3];
      float uv[2];
    } vertices[24];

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