#include "amp.h"

#include <cglm/vec3.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Vertex
{
  float position[3], normal[3], tangent[3], bitangent[3];
  float uv[2];
};

struct AMPMap
{
  FILE* fp; // File pointer that is closed when loading is done

  struct
  {
    uint32_t vertex_count, index_count, entity_count;
  } header;

  void* load_time_data; // Load-time data that is released when loading is done
  void* run_time_data;  // Run-time data that is kept around after loading is done

  struct Vertex* vertex_buffer;
  uint32_t* index_buffer;

  struct AMPEntity* entities;
};

enum AMPLoadResult amp_load(const char* filepath, struct AMPMap** map)
{
  *map = malloc(sizeof(struct AMPMap));
  if (!*map)
  {
    return AMPLoadResult_OutOfMemory;
  }

  (*map)->fp = fopen(filepath, "rb");
  if (!(*map)->fp)
  {
    return AMPLoadResult_FileNotFound;
  }

  // Check ID and version number
  {
    uint8_t id[4];
    fread(id, sizeof(id), 1, (*map)->fp);
    if (id[0] != 'A' || id[1] != 'M' || id[2] != 'P')
    {
      fclose((*map)->fp);
      return AMPLoadResult_InvalidFileType;
    }

    if (id[3] != 1)
    {
      fclose((*map)->fp);
      return AMPLoadResult_InvalidVersion;
    }
  }

  fread(&(*map)->header, sizeof((*map)->header), 1, (*map)->fp); // Header

  const uint32_t vertex_buffer_size = (*map)->header.vertex_count * AMP_VERTEX_SIZE;
  const uint32_t index_buffer_size = (*map)->header.index_count * AMP_INDEX_SIZE;
  const uint32_t entities_size = (*map)->header.entity_count * sizeof(struct AMPEntity);

  const uint64_t load_time_data_size = vertex_buffer_size + index_buffer_size;
  (*map)->load_time_data = malloc(load_time_data_size);
  if (!(*map)->load_time_data)
  {
    fclose((*map)->fp);
    return AMPLoadResult_OutOfMemory;
  }

  fread((*map)->load_time_data, load_time_data_size, 1, (*map)->fp);

  const uint32_t run_time_data_size = entities_size;
  (*map)->run_time_data = malloc(run_time_data_size);
  if (!(*map)->run_time_data)
  {
    fclose((*map)->fp);
    return AMPLoadResult_OutOfMemory;
  }

  fread((*map)->run_time_data, run_time_data_size, 1, (*map)->fp);

  // Load-time data
  {
    (*map)->vertex_buffer = (struct Vertex*)(*map)->load_time_data;
    (*map)->index_buffer = (uint32_t*)((uint8_t*)(*map)->vertex_buffer + vertex_buffer_size);
    //(*model)->image_buffer = (uint8_t*)(*model)->index_buffer + index_buffer_size;
    //(*model)->textures = (struct AEMTexture*)((uint8_t*)(*model)->image_buffer + image_buffer_size);
  }

  // Run-time data
  {
    (*map)->entities = (struct AMPEntity*)((*map)->run_time_data);
    /*(*model)->materials = (struct AEMMaterial*)((uint8_t*)(*model)->meshes + meshes_size);
    (*model)->joints = (struct AEMJoint*)((uint8_t*)(*model)->materials + materials_size);
    (*model)->animations = (struct Animation*)((uint8_t*)(*model)->joints + joints_size);
    (*model)->tracks = (struct Track*)((uint8_t*)(*model)->animations + animations_size);
    (*model)->keyframes = (struct Keyframe*)((uint8_t*)(*model)->tracks + tracks_size);*/
  }

  fclose((*map)->fp);

  return AMPLoadResult_Success;
}

void amp_finish_load(const struct AMPMap* map)
{
  free(map->load_time_data);
}

void amp_free(struct AMPMap* map)
{
  // free(map->run_time_data);
  free(map);
}

void* amp_get_vertex_buffer(const struct AMPMap* map)
{
  return map->vertex_buffer;
}

uint32_t amp_get_vertex_count(const struct AMPMap* map)
{
  return map->header.vertex_count;
}

void* amp_get_index_buffer(const struct AMPMap* map)
{
  return map->index_buffer;
}

uint32_t amp_get_index_count(const struct AMPMap* map)
{
  return map->header.index_count;
}

uint32_t amp_get_triangle_count(const struct AMPMap* map)
{
  return map->header.index_count / 3;
}

void amp_get_triangle(const struct AMPMap* map, uint32_t triangle_index, float a[3], float b[3], float c[3], float n[3])
{
  const uint32_t i0 = map->index_buffer[triangle_index * 3 + 0];
  const uint32_t i1 = map->index_buffer[triangle_index * 3 + 1];
  const uint32_t i2 = map->index_buffer[triangle_index * 3 + 2];

  glm_vec3_copy(map->vertex_buffer[i0].position, a);
  glm_vec3_copy(map->vertex_buffer[i1].position, b);
  glm_vec3_copy(map->vertex_buffer[i2].position, c);
  glm_vec3_copy(map->vertex_buffer[i0].normal, n);
}

uint32_t amp_get_entity_count(const struct AMPMap* map)
{
  return map->header.entity_count;
}

void amp_get_entity(const struct AMPMap* map, uint32_t entity_index, float position[3], amp_string id)
{
  glm_vec3_copy(map->entities[entity_index].position, position);
  memcpy(id, map->entities[entity_index].id, sizeof(amp_string));
}