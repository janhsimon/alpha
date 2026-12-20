#pragma once

#include <stdint.h>

#define AMP_VERTEX_SIZE 56  // Size of an AMP vertex in bytes
#define AMP_INDEX_SIZE 4    // Size of an AMP index in bytes
#define AMP_STRING_SIZE 128 // Size of an AMP string in bytes

typedef unsigned char amp_string[AMP_STRING_SIZE];

struct AMPMap;

struct AMPEntity
{
  float position[3];
  amp_string id;
};

enum AMPLoadResult
{
  AMPLoadResult_Success,
  AMPLoadResult_OutOfMemory,
  AMPLoadResult_FileNotFound,
  AMPLoadResult_InvalidFileType,
  AMPLoadResult_InvalidVersion
};
enum AMPLoadResult amp_load(const char* filepath, struct AMPMap** map);

void amp_finish_load(const struct AMPMap* map);
void amp_free(struct AMPMap* map);

void* amp_get_vertex_buffer(const struct AMPMap* map);
uint32_t amp_get_vertex_count(const struct AMPMap* map);

void* amp_get_index_buffer(const struct AMPMap* map);
uint32_t amp_get_index_count(const struct AMPMap* map);

uint32_t amp_get_triangle_count(const struct AMPMap* map);
void amp_get_triangle(const struct AMPMap* map,
                      uint32_t triangle_index,
                      float a[3],
                      float b[3],
                      float c[3],
                      float n[3]);

uint32_t amp_get_entity_count(const struct AMPMap* map);
void amp_get_entity(const struct AMPMap* map, uint32_t entity_index, float position[3], amp_string id);
