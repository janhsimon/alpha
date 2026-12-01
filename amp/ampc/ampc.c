#include "header.h"

#include <mpr/mpr.h>
#include <util/util.h>

#include <nfdx/nfdx.h>

#include <cglm/vec2.h>
#include <cglm/vec3.h>

#include <stdbool.h>
#include <stdlib.h>

static void process_quad(FILE* output_file, vec3 a, vec3 b, vec3 c, vec3 d)
{
  vec3 tangent, bitangent;
  glm_vec3_sub(b, a, tangent);
  glm_vec3_sub(c, a, bitangent);

  vec3 normal;
  glm_vec3_cross(tangent, bitangent, normal);

  glm_vec3_cross(normal, tangent, bitangent);

  glm_vec3_normalize(normal);
  glm_vec3_normalize(tangent);
  glm_vec3_normalize(bitangent);

  vec2 uvs[4];
  glm_vec3_copy((vec2){ 0.0f, 0.0f }, uvs[0]);
  glm_vec3_copy((vec2){ 0.0f, 3.0f }, uvs[1]);
  glm_vec3_copy((vec2){ 3.0f, 3.0f }, uvs[2]);
  glm_vec3_copy((vec2){ 3.0f, 0.0f }, uvs[3]);

  fwrite(a, sizeof(vec3), 1, output_file);
  fwrite(normal, sizeof(normal), 1, output_file);
  fwrite(tangent, sizeof(tangent), 1, output_file);
  fwrite(bitangent, sizeof(bitangent), 1, output_file);
  fwrite(uvs[0], sizeof(*uvs), 1, output_file);

  fwrite(b, sizeof(vec3), 1, output_file);
  fwrite(normal, sizeof(normal), 1, output_file);
  fwrite(tangent, sizeof(tangent), 1, output_file);
  fwrite(bitangent, sizeof(bitangent), 1, output_file);
  fwrite(uvs[1], sizeof(*uvs), 1, output_file);

  fwrite(c, sizeof(vec3), 1, output_file);
  fwrite(normal, sizeof(normal), 1, output_file);
  fwrite(tangent, sizeof(tangent), 1, output_file);
  fwrite(bitangent, sizeof(bitangent), 1, output_file);
  fwrite(uvs[2], sizeof(*uvs), 1, output_file);

  fwrite(d, sizeof(vec3), 1, output_file);
  fwrite(normal, sizeof(normal), 1, output_file);
  fwrite(tangent, sizeof(tangent), 1, output_file);
  fwrite(bitangent, sizeof(bitangent), 1, output_file);
  fwrite(uvs[3], sizeof(*uvs), 1, output_file);
}

static bool compile_file(char* filepath)
{
  printf("*** Compiling \"%s\" to AMP ***\n", filepath);

  // Open the input file
  struct MPRData mpr_data;
  {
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
  }

  // Open the output file
  FILE* output_file = NULL;
  char* path = NULL;
  char output_filepath[256];
  {
    path = util_path_from_filepath(filepath);
    char* basename = util_basename_from_filename(util_filename_from_filepath(filepath));

    sprintf(output_filepath, "%s/%s%s", path, basename, ".amp"); // Null-terminates string

    output_file = fopen(output_filepath, "wb");
    if (!output_file)
    {
      printf("Error: Failed to open output file\n");
      return false;
    }

    free(basename);
  }

  // Header
  write_header(&mpr_data, output_file);

  // Vertex block
  for (uint32_t block_index = 0; block_index < mpr_data.block_count; ++block_index)
  {
    vec3 min, max;
    glm_vec3_copy(mpr_data.blocks[block_index].min, min);
    glm_vec3_copy(mpr_data.blocks[block_index].max, max);

    vec3 vertices[8];
    glm_vec3_copy((vec3){ min[0], min[1], min[2] }, vertices[0]);
    glm_vec3_copy((vec3){ min[0], max[1], min[2] }, vertices[1]);
    glm_vec3_copy((vec3){ max[0], max[1], min[2] }, vertices[2]);
    glm_vec3_copy((vec3){ max[0], min[1], min[2] }, vertices[3]);
    glm_vec3_copy((vec3){ min[0], min[1], max[2] }, vertices[4]);
    glm_vec3_copy((vec3){ min[0], max[1], max[2] }, vertices[5]);
    glm_vec3_copy((vec3){ max[0], max[1], max[2] }, vertices[6]);
    glm_vec3_copy((vec3){ max[0], min[1], max[2] }, vertices[7]);

    process_quad(output_file, vertices[0], vertices[1], vertices[2], vertices[3]); // Front
    process_quad(output_file, vertices[4], vertices[5], vertices[1], vertices[0]); // Left
    process_quad(output_file, vertices[7], vertices[6], vertices[5], vertices[4]); // Back
    process_quad(output_file, vertices[3], vertices[2], vertices[6], vertices[7]); // Right
    process_quad(output_file, vertices[1], vertices[5], vertices[6], vertices[2]); // Top
    process_quad(output_file, vertices[0], vertices[4], vertices[7], vertices[3]); // Bottom
  }

  // Index block
  {
    uint32_t indices[36] = {
      0,  1,  2,  0,  2,  3,  // Front
      4,  5,  6,  4,  6,  7,  // Left
      8,  9,  10, 8,  10, 11, // Back
      12, 13, 14, 12, 14, 15, // Right
      16, 17, 18, 16, 18, 19, // Top
      20, 21, 22, 20, 22, 23  // Bottom
    };

    uint32_t index_offset = 24;
    for (uint32_t block_index = 0; block_index < mpr_data.block_count; ++block_index)
    {
      fwrite(indices, sizeof(indices), 1, output_file);

      // Offset
      for (uint32_t index = 0; index < 36; ++index)
      {
        indices[index] += index_offset;
      }
    }
  }

  fclose(output_file);

  free(path);

  printf("*** Successfully written \"%s\" ***\n\n", output_filepath);

  return true;
}

int main(int argc, char* argv[])
{
  char* filepath = NULL;
  if (argc < 2)
  {
    if (NFD_Init() == NFD_ERROR)
    {
      printf("Error: %s\n", NFD_GetError());
      return EXIT_FAILURE;
    }

    nfdfilteritem_t filter[1] = { { "Machine projects", "mpr" } };
    nfdresult_t result = NFD_OpenDialog(&filepath, filter, 1, NULL);
    if (result == NFD_CANCEL)
    {
      return EXIT_SUCCESS;
    }
    else if (result == NFD_ERROR)
    {
      printf("Error: %s\n", NFD_GetError());
      return EXIT_FAILURE;
    }
  }
  else
  {
    filepath = argv[1];
  }

  const bool result = compile_file(filepath);

  if (argc < 2)
  {
    NFD_FreePath(filepath);
    NFD_Quit();
  }

  if (result)
  {
    return EXIT_SUCCESS;
  }

  return EXIT_FAILURE;
}