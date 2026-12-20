#include "header.h"

#include "config.h"

#include <mpr/mpr.h>
#include <util/util.h>

#include <nfdx/nfdx.h>

#include <cglm/vec2.h>
#include <cglm/vec3.h>

#include <stdbool.h>
#include <stdlib.h>

static void
write_quad(FILE* output_file, vec3 a, vec3 b, vec3 c, vec3 d, vec2 uv_a, vec2 uv_b, vec2 uv_c, vec2 uv_d, vec3 normal)
{
  static uint32_t quad_counter = 0;

  vec3 edge1, edge2;
  vec2 duv1, duv2;

  glm_vec3_sub(b, a, edge1);
  glm_vec3_sub(c, a, edge2);

  glm_vec2_sub(uv_b, uv_a, duv1);
  glm_vec2_sub(uv_c, uv_a, duv2);

  float f = 1.0f / (duv1[0] * duv2[1] - duv2[0] * duv1[1]);

  vec3 tangent;
  glm_vec3_scale(edge1, duv2[1], tangent);
  glm_vec3_muladds(edge2, -duv1[1], tangent);
  glm_vec3_scale(tangent, f, tangent);

  // Gram-Schmidt orthogonalization
  vec3 temp;
  glm_vec3_scale(normal, glm_vec3_dot(normal, tangent), temp);
  glm_vec3_sub(tangent, temp, tangent);

  glm_vec3_normalize(tangent);

  glm_vec3_normalize(normal);

  vec3 bitangent;
  glm_vec3_cross(normal, tangent, bitangent);

  fwrite(a, sizeof(vec3), 1, output_file);
  fwrite(normal, sizeof(vec3), 1, output_file);
  fwrite(tangent, sizeof(tangent), 1, output_file);
  fwrite(bitangent, sizeof(bitangent), 1, output_file);
  fwrite(uv_a, sizeof(uv_a), 1, output_file);

  fwrite(b, sizeof(vec3), 1, output_file);
  fwrite(normal, sizeof(vec3), 1, output_file);
  fwrite(tangent, sizeof(tangent), 1, output_file);
  fwrite(bitangent, sizeof(bitangent), 1, output_file);
  fwrite(uv_b, sizeof(uv_b), 1, output_file);

  fwrite(c, sizeof(vec3), 1, output_file);
  fwrite(normal, sizeof(vec3), 1, output_file);
  fwrite(tangent, sizeof(tangent), 1, output_file);
  fwrite(bitangent, sizeof(bitangent), 1, output_file);
  fwrite(uv_c, sizeof(uv_c), 1, output_file);

  fwrite(d, sizeof(vec3), 1, output_file);
  fwrite(normal, sizeof(vec3), 1, output_file);
  fwrite(tangent, sizeof(tangent), 1, output_file);
  fwrite(bitangent, sizeof(bitangent), 1, output_file);
  fwrite(uv_d, sizeof(uv_d), 1, output_file);

#ifdef PRINT_QUADS
  if (PRINT_QUAD_COUNT == 0 || quad_counter < PRINT_QUAD_COUNT)
  {
    printf("Quad #%u:\n", quad_counter++);

    printf("\tVertex #0:\n");
    printf("\t\tPosition: [ %f, %f, %f ]\n", a[0], a[1], a[2]);
    printf("\t\tUV: [ %f, %f ]\n", uv_a[0], uv_a[1]);

    printf("\tVertex #1:\n");
    printf("\t\tPosition: [ %f, %f, %f ]\n", b[0], b[1], b[2]);
    printf("\t\tUV: [ %f, %f ]\n", uv_b[0], uv_b[1]);

    printf("\tVertex #2:\n");
    printf("\t\tPosition: [ %f, %f, %f ]\n", c[0], c[1], c[2]);
    printf("\t\tUV: [ %f, %f ]\n", uv_c[0], uv_c[1]);

    printf("\tVertex #3:\n");
    printf("\t\tPosition: [ %f, %f, %f ]\n", d[0], d[1], d[2]);
    printf("\t\tUV: [ %f, %f ]\n", uv_d[0], uv_d[1]);

    printf("\tNormal: [ %f, %f, %f ]\n", normal[0], normal[1], normal[2]);
    printf("\tTangent: [ %f, %f, %f ]\n", tangent[0], tangent[1], tangent[2]);
    printf("\tBitangent: [ %f, %f, %f ]\n", bitangent[0], bitangent[1], bitangent[2]);
  }
#endif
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
    for (uint32_t quad_index = 0; quad_index < 6; ++quad_index)
    {
      vec3 position, normal;
      vec2 uv;

      const uint32_t a_index = quad_index * 4 + 0;
      const uint32_t b_index = quad_index * 4 + 1;
      const uint32_t c_index = quad_index * 4 + 2;
      const uint32_t d_index = quad_index * 4 + 3;

      write_quad(output_file, mpr_data.blocks[block_index].vertices[a_index].position,
                 mpr_data.blocks[block_index].vertices[b_index].position,
                 mpr_data.blocks[block_index].vertices[c_index].position,
                 mpr_data.blocks[block_index].vertices[d_index].position,
                 mpr_data.blocks[block_index].vertices[a_index].uv, mpr_data.blocks[block_index].vertices[b_index].uv,
                 mpr_data.blocks[block_index].vertices[c_index].uv, mpr_data.blocks[block_index].vertices[d_index].uv,
                 mpr_data.blocks[block_index].vertices[a_index].normal);
    }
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

  // Entity block
  for (uint32_t entity_index = 0; entity_index < mpr_data.entity_count; ++entity_index)
  {
    fwrite(mpr_data.entities[entity_index].position, sizeof(mpr_data.entities[entity_index].position), 1, output_file);
    fwrite(mpr_data.entities[entity_index].id, sizeof(mpr_data.entities[entity_index].id), 1, output_file);

#ifdef PRINT_ENTITIES
    if (PRINT_ENTITY_COUNT == 0 || entity_index < PRINT_ENTITY_COUNT)
    {
      printf("Entity #%u:\n", entity_index);

      printf("\tPosition: [ %f, %f, %f ]\n", mpr_data.entities[entity_index].position[0],
             mpr_data.entities[entity_index].position[1], mpr_data.entities[entity_index].position[2]);
      printf("\tID: '%s'\n", mpr_data.entities[entity_index].id);
    }
#endif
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