#include "map_block.h"

#include "map.h"
#include "map_data.h"
#include "map_element.h"
#include "map_transform.h"

#include <util/util.h>

#include <assert.h>

uint32_t map_get_block_count()
{
  return util_get_vector_element_count(get_current_map()->block_vertices);
}

void* map_get_raw_block_vertex_data()
{
  return util_get_vector_raw_data(get_current_map()->block_vertices);
}

void map_get_block_triangle_positions(uint32_t element_index, uint32_t triangle_index, vec3 a, vec3 b, vec3 c)
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  assert(element->type == ElementType_Block);
  struct BlockVertices* vertices = util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);

  const uint32_t first_index = triangle_index * 3;
  glm_vec3_copy(vertices->vertices[indices[first_index + 0]].position, a);
  glm_vec3_copy(vertices->vertices[indices[first_index + 1]].position, b);
  glm_vec3_copy(vertices->vertices[indices[first_index + 2]].position, c);
}

void map_get_block_color(uint32_t element_index, vec3 color)
{
  struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  assert(element->type == ElementType_Block);
  glm_vec3_copy(element->block.color, color);
}

void map_set_block_color(uint32_t element_index, vec3 color)
{
  struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  assert(element->type == ElementType_Block);
  glm_vec3_copy(color, element->block.color);
}

void map_get_block_vertex_data(uint32_t element_index, vec3 positions[24], vec3 normals[24], vec2 uvs[24])
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  assert(element->type == ElementType_Block);
  struct BlockVertices* vertices = util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);

  for (uint32_t vertex_index = 0; vertex_index < 24; ++vertex_index)
  {
    glm_vec3_copy(vertices->vertices[vertex_index].position, positions[vertex_index]);
    glm_vec3_copy(vertices->vertices[vertex_index].normal, normals[vertex_index]);
    glm_vec2_copy(vertices->vertices[vertex_index].uv, uvs[vertex_index]);
  }
}

void map_get_block_center(uint32_t element_index, vec3 center)
{
  vec3 min, max;
  map_get_element_bbox(element_index, min, max);

  glm_vec3_add(min, max, center);
  glm_vec3_scale(center, 0.5f, center);
}

void set_block(struct Element* block, vec3 min, vec3 max)
{
  struct BlockVertices* vertices = util_get_vector_element(get_current_map()->block_vertices, block->vertices_index);

  // Front
  {
    glm_vec3_copy((vec3){ min[0], min[1], min[2] }, vertices->vertices[0].position);
    glm_vec3_copy((vec3){ min[0], max[1], min[2] }, vertices->vertices[1].position);
    glm_vec3_copy((vec3){ max[0], max[1], min[2] }, vertices->vertices[2].position);
    glm_vec3_copy((vec3){ max[0], min[1], min[2] }, vertices->vertices[3].position);

    vec3 normal = { 0.0f, 0.0f, -1.0f };
    glm_vec3_copy(normal, vertices->vertices[0].normal);
    glm_vec3_copy(normal, vertices->vertices[1].normal);
    glm_vec3_copy(normal, vertices->vertices[2].normal);
    glm_vec3_copy(normal, vertices->vertices[3].normal);
  }

  // Left
  {
    glm_vec3_copy((vec3){ min[0], min[1], min[2] }, vertices->vertices[4].position);
    glm_vec3_copy((vec3){ min[0], max[1], min[2] }, vertices->vertices[5].position);
    glm_vec3_copy((vec3){ min[0], max[1], max[2] }, vertices->vertices[6].position);
    glm_vec3_copy((vec3){ min[0], min[1], max[2] }, vertices->vertices[7].position);

    vec3 normal = { -1.0f, 0.0f, 0.0f };
    glm_vec3_copy(normal, vertices->vertices[4].normal);
    glm_vec3_copy(normal, vertices->vertices[5].normal);
    glm_vec3_copy(normal, vertices->vertices[6].normal);
    glm_vec3_copy(normal, vertices->vertices[7].normal);

    /*glm_vec2_copy((vec2){ 0.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 4].uv);
    glm_vec2_copy((vec2){ 0.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 5].uv);
    glm_vec2_copy((vec2){ 1.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 6].uv);
    glm_vec2_copy((vec2){ 1.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 7].uv);*/
  }

  // Back
  {
    glm_vec3_copy((vec3){ min[0], min[1], max[2] }, vertices->vertices[8].position);
    glm_vec3_copy((vec3){ min[0], max[1], max[2] }, vertices->vertices[9].position);
    glm_vec3_copy((vec3){ max[0], max[1], max[2] }, vertices->vertices[10].position);
    glm_vec3_copy((vec3){ max[0], min[1], max[2] }, vertices->vertices[11].position);

    vec3 normal = { 0.0f, 0.0f, 1.0f };
    glm_vec3_copy(normal, vertices->vertices[8].normal);
    glm_vec3_copy(normal, vertices->vertices[9].normal);
    glm_vec3_copy(normal, vertices->vertices[10].normal);
    glm_vec3_copy(normal, vertices->vertices[11].normal);

    /*glm_vec2_copy((vec2){ 0.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 8].uv);
    glm_vec2_copy((vec2){ 0.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 9].uv);
    glm_vec2_copy((vec2){ 1.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 10].uv);
    glm_vec2_copy((vec2){ 1.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 11].uv);*/
  }

  // Right
  {
    glm_vec3_copy((vec3){ max[0], min[1], min[2] }, vertices->vertices[12].position);
    glm_vec3_copy((vec3){ max[0], max[1], min[2] }, vertices->vertices[13].position);
    glm_vec3_copy((vec3){ max[0], max[1], max[2] }, vertices->vertices[14].position);
    glm_vec3_copy((vec3){ max[0], min[1], max[2] }, vertices->vertices[15].position);

    vec3 normal = { 1.0f, 0.0f, 0.0f };
    glm_vec3_copy(normal, vertices->vertices[12].normal);
    glm_vec3_copy(normal, vertices->vertices[13].normal);
    glm_vec3_copy(normal, vertices->vertices[14].normal);
    glm_vec3_copy(normal, vertices->vertices[15].normal);

    /*glm_vec2_copy((vec2){ 0.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 12].uv);
    glm_vec2_copy((vec2){ 0.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 13].uv);
    glm_vec2_copy((vec2){ 1.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 14].uv);
    glm_vec2_copy((vec2){ 1.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 15].uv);*/
  }

  // Top
  {
    glm_vec3_copy((vec3){ min[0], max[1], min[2] }, vertices->vertices[16].position);
    glm_vec3_copy((vec3){ min[0], max[1], max[2] }, vertices->vertices[17].position);
    glm_vec3_copy((vec3){ max[0], max[1], max[2] }, vertices->vertices[18].position);
    glm_vec3_copy((vec3){ max[0], max[1], min[2] }, vertices->vertices[19].position);

    vec3 normal = { 0.0f, 1.0f, 0.0f };
    glm_vec3_copy(normal, vertices->vertices[16].normal);
    glm_vec3_copy(normal, vertices->vertices[17].normal);
    glm_vec3_copy(normal, vertices->vertices[18].normal);
    glm_vec3_copy(normal, vertices->vertices[19].normal);

    /*glm_vec2_copy((vec2){ 0.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 16].uv);
    glm_vec2_copy((vec2){ 0.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 17].uv);
    glm_vec2_copy((vec2){ 1.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 18].uv);
    glm_vec2_copy((vec2){ 1.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 19].uv);*/
  }

  // Bottom
  {
    glm_vec3_copy((vec3){ min[0], min[1], min[2] }, vertices->vertices[20].position);
    glm_vec3_copy((vec3){ min[0], min[1], max[2] }, vertices->vertices[21].position);
    glm_vec3_copy((vec3){ max[0], min[1], max[2] }, vertices->vertices[22].position);
    glm_vec3_copy((vec3){ max[0], min[1], min[2] }, vertices->vertices[23].position);

    vec3 normal = { 0.0f, -1.0f, 0.0f };
    glm_vec3_copy(normal, vertices->vertices[20].normal);
    glm_vec3_copy(normal, vertices->vertices[21].normal);
    glm_vec3_copy(normal, vertices->vertices[22].normal);
    glm_vec3_copy(normal, vertices->vertices[23].normal);

    /*glm_vec2_copy((vec2){ 0.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 20].uv);
    glm_vec2_copy((vec2){ 0.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 21].uv);
    glm_vec2_copy((vec2){ 1.0f, 1.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 22].uv);
    glm_vec2_copy((vec2){ 1.0f, 0.0f }, vertices[block_index * VERTEX_COUNT_PER_BLOCK + 23].uv);*/
  }

  update_block_uvs(block);
}

static void calc_random_block_color(vec3 color)
{
  static float hue = 0.0f; // In degrees (avoid 0-30 and 330-360 because these are red shades)
  static float value = 0.5f;

  hue = fmodf(hue + 137.508f, 300.0f);
  value = 0.5f + fmodf(value - 0.5f + 0.247f, 0.4f);

  const float h = hue + 30.0f;
  const float v = value;
  const float x = v * (1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f));

  if (h < 60.0f)
  {
    color[0] = v;
    color[1] = x;
    color[2] = 0.0f;
  }
  else if (h < 120.0f)
  {
    color[0] = x;
    color[1] = v;
    color[2] = 0.0f;
  }
  else if (h < 180.0f)
  {
    color[0] = 0.0f;
    color[1] = v;
    color[2] = x;
  }
  else if (h < 240.0f)
  {
    color[0] = 0.0f;
    color[1] = x;
    color[2] = v;
  }
  else if (h < 300.0f)
  {
    color[0] = x;
    color[1] = 0.0f;
    color[2] = v;
  }
  else
  {
    color[0] = v;
    color[1] = 0.0f;
    color[2] = x;
  }
}

void add_empty_block()
{
  struct Element block;

  block.selected = false;
  block.type = ElementType_Block;

  calc_random_block_color(block.block.color);

  struct BlockVertices vertices;
  util_append_vector_element(get_current_map()->block_vertices, &vertices);
  block.vertices_index = util_get_vector_element_count(get_current_map()->block_vertices) - 1;

  util_append_vector_element(get_current_map()->elements, &block);
}

void map_add_block(vec3 min, vec3 max)
{
  add_empty_block();

  struct Element* new_block = util_get_vector_element(get_current_map()->elements, map_get_last_added_element_index());
  set_block(new_block, min, max);
}

void map_add_block_vertices(vec3 positions[24], vec3 normals[24], vec2 uvs[24])
{
  add_empty_block();

  struct Element* new_block = util_get_vector_element(get_current_map()->elements, map_get_last_added_element_index());
  struct BlockVertices* vertices =
    util_get_vector_element(get_current_map()->block_vertices, new_block->vertices_index);

  for (uint32_t vertex_index = 0; vertex_index < 24; ++vertex_index)
  {
    glm_vec3_copy(positions[vertex_index], vertices->vertices[vertex_index].position);
    glm_vec3_copy(normals[vertex_index], vertices->vertices[vertex_index].normal);
    glm_vec2_copy(uvs[vertex_index], vertices->vertices[vertex_index].uv);
  }
}