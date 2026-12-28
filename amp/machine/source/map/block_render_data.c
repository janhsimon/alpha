#include "block_render_data.h"

#include <util/util.h>

#include <cglm/vec2.h>
#include <cglm/vec3.h>

struct BlockVertex
{
  vec3 position, normal;
  vec2 uv;
  vec3 wireframe_color, texture_tint;
};

struct BlockRenderData
{
  struct BlockVertex vertices[VERTEX_COUNT_PER_BLOCK];
};

static const uint32_t indices[60] = {
  // For solid block drawing as triangles:
  0, 1, 2, 0, 2, 3,       // Front
  4, 5, 6, 4, 6, 7,       // Left
  8, 9, 10, 8, 10, 11,    // Back
  12, 13, 14, 12, 14, 15, // Right
  16, 17, 18, 16, 18, 19, // Top
  20, 21, 22, 20, 22, 23, // Bottom
  // For wireframe block drawing as lines:
  0, 1, 1, 2, 2, 3, 3, 0,     // Front
  8, 9, 9, 10, 10, 11, 11, 8, // Back
  0, 8, 1, 9, 2, 10, 3, 11    // Bottom and top
};

static struct Vector* block_render_data = NULL;

void init_block_render_data(uint32_t initial_capacity)
{
  block_render_data = util_make_vector(sizeof(struct BlockRenderData), initial_capacity);
}

void free_block_render_data()
{
  util_destroy_vector(block_render_data);
}

uint32_t block_render_data_get_block_count()
{
  return util_get_vector_element_count(block_render_data);
}

const void* block_render_data_get_raw()
{
  return util_get_vector_raw_data(block_render_data);
}

uint32_t block_render_data_get_size()
{
  return util_get_vector_element_count(block_render_data) * sizeof(struct BlockRenderData);
}

const void* block_render_data_get_indices_raw()
{
  return indices;
}

uint32_t block_render_data_get_indices_size()
{
  return sizeof(indices);
}

uint32_t block_render_data_get_vertex_size()
{
  return sizeof(struct BlockVertex);
}

void block_render_data_add_block()
{
  struct BlockRenderData new_block;
  util_append_vector_element(block_render_data, &new_block);
}

void block_render_data_remove_block(uint32_t element_index)
{
  util_remove_vector_element(block_render_data, element_index);
}

static struct BlockRenderData* get_block_render_data(uint32_t element_index)
{
  return util_get_vector_element(block_render_data, map_get_element_render_data_index(element_index));
}

void block_render_data_get_vertex_position(uint32_t element_index, uint32_t vertex_index, vec3 position)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  glm_vec3_copy(render_data->vertices[vertex_index].position, position);
}

void block_render_data_get_vertex_normal(uint32_t element_index, uint32_t vertex_index, vec3 normal)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  glm_vec3_copy(render_data->vertices[vertex_index].normal, normal);
}

void block_render_data_get_vertex_uv(uint32_t element_index, uint32_t vertex_index, vec2 uv)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  glm_vec2_copy(render_data->vertices[vertex_index].uv, uv);
}

void block_render_data_set_vertex_position(uint32_t element_index, uint32_t vertex_index, vec3 position)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  glm_vec3_copy(position, render_data->vertices[vertex_index].position);
}

void block_render_data_set_vertex_normal(uint32_t element_index, uint32_t vertex_index, vec3 normal)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  glm_vec3_copy(normal, render_data->vertices[vertex_index].normal);
}

void block_render_data_set_vertex_uv(uint32_t element_index, uint32_t vertex_index, vec2 uv)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  glm_vec2_copy(uv, render_data->vertices[vertex_index].uv);
}

void block_render_data_get_wireframe_edge(uint32_t element_index, uint32_t edge_index, vec3 from, vec3 to)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);

  const uint32_t first_index = 36 + edge_index * 2;
  glm_vec3_copy(render_data->vertices[indices[first_index + 0]].position, from);
  glm_vec3_copy(render_data->vertices[indices[first_index + 1]].position, to);
}

void block_render_data_get_triangle(uint32_t element_index, uint32_t triangle_index, vec3 a, vec3 b, vec3 c)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);

  const uint32_t first_index = triangle_index * 3;
  glm_vec3_copy(render_data->vertices[indices[first_index + 0]].position, a);
  glm_vec3_copy(render_data->vertices[indices[first_index + 1]].position, b);
  glm_vec3_copy(render_data->vertices[indices[first_index + 2]].position, c);
}

void block_render_data_get_wireframe_color(uint32_t element_index, vec3 wireframe_color)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  glm_vec3_copy(render_data->vertices[0].wireframe_color, wireframe_color);
}

void block_render_data_set_wireframe_color(uint32_t element_index, vec3 wireframe_color)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
  {
    glm_vec3_copy(wireframe_color, render_data->vertices[vertex_index].wireframe_color);
  }
}

void block_render_data_get_texture_tint(uint32_t element_index, vec3 texture_tint)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  glm_vec3_copy(render_data->vertices[0].texture_tint, texture_tint);
}

void block_render_data_set_texture_tint(uint32_t element_index, vec3 texture_tint)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);
  for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
  {
    glm_vec3_copy(texture_tint, render_data->vertices[vertex_index].texture_tint);
  }
}

void block_render_data_set_block_bbox(uint32_t element_index, vec3 min, vec3 max)
{
  struct BlockRenderData* render_data = get_block_render_data(element_index);

  // Front
  {
    glm_vec3_copy((vec3){ min[0], min[1], min[2] }, render_data->vertices[0].position);
    glm_vec3_copy((vec3){ min[0], max[1], min[2] }, render_data->vertices[1].position);
    glm_vec3_copy((vec3){ max[0], max[1], min[2] }, render_data->vertices[2].position);
    glm_vec3_copy((vec3){ max[0], min[1], min[2] }, render_data->vertices[3].position);

    vec3 normal = { 0.0f, 0.0f, -1.0f };
    glm_vec3_copy(normal, render_data->vertices[0].normal);
    glm_vec3_copy(normal, render_data->vertices[1].normal);
    glm_vec3_copy(normal, render_data->vertices[2].normal);
    glm_vec3_copy(normal, render_data->vertices[3].normal);
  }

  // Left
  {
    glm_vec3_copy((vec3){ min[0], min[1], min[2] }, render_data->vertices[4].position);
    glm_vec3_copy((vec3){ min[0], max[1], min[2] }, render_data->vertices[5].position);
    glm_vec3_copy((vec3){ min[0], max[1], max[2] }, render_data->vertices[6].position);
    glm_vec3_copy((vec3){ min[0], min[1], max[2] }, render_data->vertices[7].position);

    vec3 normal = { -1.0f, 0.0f, 0.0f };
    glm_vec3_copy(normal, render_data->vertices[4].normal);
    glm_vec3_copy(normal, render_data->vertices[5].normal);
    glm_vec3_copy(normal, render_data->vertices[6].normal);
    glm_vec3_copy(normal, render_data->vertices[7].normal);
  }

  // Back
  {
    glm_vec3_copy((vec3){ min[0], min[1], max[2] }, render_data->vertices[8].position);
    glm_vec3_copy((vec3){ min[0], max[1], max[2] }, render_data->vertices[9].position);
    glm_vec3_copy((vec3){ max[0], max[1], max[2] }, render_data->vertices[10].position);
    glm_vec3_copy((vec3){ max[0], min[1], max[2] }, render_data->vertices[11].position);

    vec3 normal = { 0.0f, 0.0f, 1.0f };
    glm_vec3_copy(normal, render_data->vertices[8].normal);
    glm_vec3_copy(normal, render_data->vertices[9].normal);
    glm_vec3_copy(normal, render_data->vertices[10].normal);
    glm_vec3_copy(normal, render_data->vertices[11].normal);
  }

  // Right
  {
    glm_vec3_copy((vec3){ max[0], min[1], min[2] }, render_data->vertices[12].position);
    glm_vec3_copy((vec3){ max[0], max[1], min[2] }, render_data->vertices[13].position);
    glm_vec3_copy((vec3){ max[0], max[1], max[2] }, render_data->vertices[14].position);
    glm_vec3_copy((vec3){ max[0], min[1], max[2] }, render_data->vertices[15].position);

    vec3 normal = { 1.0f, 0.0f, 0.0f };
    glm_vec3_copy(normal, render_data->vertices[12].normal);
    glm_vec3_copy(normal, render_data->vertices[13].normal);
    glm_vec3_copy(normal, render_data->vertices[14].normal);
    glm_vec3_copy(normal, render_data->vertices[15].normal);
  }

  // Top
  {
    glm_vec3_copy((vec3){ min[0], max[1], min[2] }, render_data->vertices[16].position);
    glm_vec3_copy((vec3){ min[0], max[1], max[2] }, render_data->vertices[17].position);
    glm_vec3_copy((vec3){ max[0], max[1], max[2] }, render_data->vertices[18].position);
    glm_vec3_copy((vec3){ max[0], max[1], min[2] }, render_data->vertices[19].position);

    vec3 normal = { 0.0f, 1.0f, 0.0f };
    glm_vec3_copy(normal, render_data->vertices[16].normal);
    glm_vec3_copy(normal, render_data->vertices[17].normal);
    glm_vec3_copy(normal, render_data->vertices[18].normal);
    glm_vec3_copy(normal, render_data->vertices[19].normal);
  }

  // Bottom
  {
    glm_vec3_copy((vec3){ min[0], min[1], min[2] }, render_data->vertices[20].position);
    glm_vec3_copy((vec3){ min[0], min[1], max[2] }, render_data->vertices[21].position);
    glm_vec3_copy((vec3){ max[0], min[1], max[2] }, render_data->vertices[22].position);
    glm_vec3_copy((vec3){ max[0], min[1], min[2] }, render_data->vertices[23].position);

    vec3 normal = { 0.0f, -1.0f, 0.0f };
    glm_vec3_copy(normal, render_data->vertices[20].normal);
    glm_vec3_copy(normal, render_data->vertices[21].normal);
    glm_vec3_copy(normal, render_data->vertices[22].normal);
    glm_vec3_copy(normal, render_data->vertices[23].normal);
  }

  block_render_data_update_uvs(element_index);
}

static void snap_face_normal(vec3 in_normal, vec3 out_normal, vec3 out_u, vec3 out_v)
{
  const float ax = fabsf(in_normal[0]);
  const float ay = fabsf(in_normal[1]);
  const float az = fabsf(in_normal[2]);

  if (ax >= ay && ax >= az)
  {
    // Positive X
    if (in_normal[0] >= 0.0f)
    {
      glm_vec3_copy((vec3){ 1.0f, 0.0f, 0.0f }, out_normal);
      glm_vec3_copy((vec3){ 0.0f, 0.0f, -1.0f }, out_u);
      glm_vec3_copy((vec3){ 0.0f, 1.0f, 0.0f }, out_v);
    }
    // Negative X
    else
    {
      glm_vec3_copy((vec3){ -1.0f, 0.0f, 0.0f }, out_normal);
      glm_vec3_copy((vec3){ 0.0f, 0.0f, 1.0f }, out_u);
      glm_vec3_copy((vec3){ 0.0f, 1.0f, 0.0f }, out_v);
    }
  }
  else if (ay >= ax && ay >= az)
  {
    // Positive Y
    if (in_normal[1] >= 0.0f)
    {
      glm_vec3_copy((vec3){ 0.0f, 1.0f, 0.0f }, out_normal);
      glm_vec3_copy((vec3){ 1.0f, 0.0f, 0.0f }, out_u);
      glm_vec3_copy((vec3){ 0.0f, 0.0f, -1.0f }, out_v);
    }
    // Negative Y
    else
    {
      glm_vec3_copy((vec3){ 0.0f, -1.0f, 0.0f }, out_normal);
      glm_vec3_copy((vec3){ 1.0f, 0.0f, 0.0f }, out_u);
      glm_vec3_copy((vec3){ 0.0f, 0.0f, 1.0f }, out_v);
    }
  }
  // Positive Z
  else if (in_normal[2] >= 0.0f)
  {
    glm_vec3_copy((vec3){ 0.0f, 0.0f, 1.0f }, out_normal);
    glm_vec3_copy((vec3){ 1.0f, 0.0f, 0.0f }, out_u);
    glm_vec3_copy((vec3){ 0.0f, 1.0f, 0.0f }, out_v);
  }
  // Negative Z
  else
  {
    glm_vec3_copy((vec3){ 0.0f, 0.0f, -1.0f }, out_normal);
    glm_vec3_copy((vec3){ -1.0f, 0.0f, 0.0f }, out_u);
    glm_vec3_copy((vec3){ 0.0f, 1.0f, 0.0f }, out_v);
  }
}

void block_render_data_update_uvs(uint32_t element_index)
{
  const float scale = 4.0f;

  struct BlockRenderData* render_data = get_block_render_data(element_index);
  for (uint32_t face_index = 0; face_index < 6; ++face_index)
  {
    vec3 n, u, v;
    snap_face_normal(render_data->vertices[face_index * 4 + 0].normal, n, u, v);

    vec2 uv;
    for (uint32_t vertex_index = 0; vertex_index < 4; ++vertex_index)
    {
      const uint32_t index = face_index * 4 + vertex_index;
      uv[0] = glm_vec3_dot(render_data->vertices[index].position, u) / scale;
      uv[1] = glm_vec3_dot(render_data->vertices[index].position, v) / scale;

      glm_vec2_copy(uv, render_data->vertices[index].uv);
    }
  }
}