#include "header.h"

#include "config.h"

#include <mpr/mpr.h>

#include <stdint.h>

void write_header(const struct MPRData* mpr_data, FILE* output_file)
{
  // Write the magic number
  {
    const char id[4] = "AMP\1";
    fwrite(id, sizeof(id), 1, output_file);
  }

  const uint32_t vertex_count = mpr_data->block_count * 24;
  const uint32_t index_count = mpr_data->block_count * 36;
  const uint32_t entity_count = mpr_data->entity_count;

  // Write the actual header information block
  {
    fwrite(&vertex_count, sizeof(vertex_count), 1, output_file);
    fwrite(&index_count, sizeof(index_count), 1, output_file);
    fwrite(&entity_count, sizeof(entity_count), 1, output_file);
  }

#ifdef PRINT_HEADER
  printf("Header:\n");
  printf("\tVertex count: %u\n", vertex_count);
  printf("\tIndex count: %u\n", index_count);
  printf("\tEntity count: %u\n", entity_count);
#endif
}