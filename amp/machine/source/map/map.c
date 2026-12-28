#include "map.h"

#include "block_render_data.h"
#include "entity_render_data.h"

#include <util/util.h>

#include <cglm/vec3.h>

#include <assert.h>
#include <string.h>

#define VECTORS_INITIAL_CAPACITY 1000

struct Element
{
  enum ElementType type;
  bool selected;
  uint32_t render_data_index;

  union
  {
    struct
    {
      vec3 wireframe_color;
    } block;

    struct
    {
      char id[128];
    } entity;
  };
};

static struct Vector* elements = NULL;

void generate_map()
{
  elements = util_make_vector(sizeof(struct Element), VECTORS_INITIAL_CAPACITY);

  init_block_render_data(VECTORS_INITIAL_CAPACITY);
  init_entity_render_data(VECTORS_INITIAL_CAPACITY);
}

void destroy_map()
{
  free_entity_render_data();
  free_block_render_data();
  util_destroy_vector(elements);
}

uint32_t map_get_element_count()
{
  return util_get_vector_element_count(elements);
}

enum ElementType map_get_element_type(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  return element->type;
}

bool map_is_element_selected(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  return element->selected;
}

void map_set_element_selected(uint32_t element_index, bool selected)
{
  struct Element* element = util_get_vector_element(elements, element_index);
  element->selected = selected;
}

uint32_t map_get_element_render_data_index(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  return element->render_data_index;
}

void map_get_element_center(uint32_t element_index, vec3 center)
{
  vec3 min, max;
  map_get_element_bbox(element_index, min, max);

  glm_vec3_add(min, max, center);
  glm_vec3_scale(center, 0.5f, center);
}

void map_get_element_bbox(uint32_t element_index, vec3 min, vec3 max)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  if (element->type == ElementType_Block)
  {
    block_render_data_get_vertex_position(element_index, 0, min);
    glm_vec3_copy(min, max);

    for (uint32_t vertex_index = 1; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
    {
      for (uint32_t axis_index = 0; axis_index < 3; ++axis_index)
      {
        vec3 vertex_position;
        block_render_data_get_vertex_position(element_index, vertex_index, vertex_position);
        const float current_value = vertex_position[axis_index];

        if (current_value < min[axis_index])
        {
          min[axis_index] = current_value;
        }

        if (current_value > max[axis_index])
        {
          max[axis_index] = current_value;
        }
      }
    }
  }
  else if (element->type == ElementType_Entity)
  {
    entity_render_data_get_position(element_index, min);
    glm_vec3_copy(min, max);
  }
}

uint32_t map_get_last_added_element_index()
{
  const uint32_t element_count = util_get_vector_element_count(elements);
  return element_count - 1;
}

void map_delete_element(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(elements, element_index);

  // Find the element that owns the last vertex entry
  uint32_t last_vertex_index;
  if (element->type == ElementType_Block)
  {
    last_vertex_index = block_render_data_get_block_count() - 1;
  }
  else if (element->type == ElementType_Entity)
  {
    last_vertex_index = entity_render_data_get_entity_count() - 1;
  }

  if (element->render_data_index != last_vertex_index)
  {
    const uint32_t element_count = util_get_vector_element_count(elements);

    bool found = false;
    for (uint32_t candidate_index = 0; candidate_index < element_count; ++candidate_index)
    {
      struct Element* candidate = util_get_vector_element(elements, candidate_index);
      if (candidate->type == element->type && candidate->render_data_index == last_vertex_index)
      {
        candidate->render_data_index = element->render_data_index;
        found = true;
        break;
      }
    }
    assert(found);
  }

  if (element->type == ElementType_Block)
  {
    block_render_data_remove_block(element->render_data_index);
  }
  else if (element->type == ElementType_Entity)
  {
    entity_render_data_remove_entity(element->render_data_index);
  }

  util_remove_vector_element(elements, element_index);
}

static void calc_random_block_wireframe_color(vec3 color)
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

void map_add_empty_block()
{
  // Add a new block element
  uint32_t element_index;
  vec3 wireframe_color;
  {
    struct Element element;
    element.type = ElementType_Block;
    element.selected = false;
    element.render_data_index = block_render_data_get_block_count();
    util_append_vector_element(elements, &element);

    element_index = map_get_last_added_element_index();

    calc_random_block_wireframe_color(wireframe_color);
    map_set_block_wireframe_color(element_index, wireframe_color);
  }

  // Add the render data
  {
    block_render_data_add_block();
    block_render_data_set_wireframe_color(element_index, wireframe_color);
    block_render_data_set_texture_tint(element_index, GLM_VEC3_ONE);
  }
}

void map_add_block(vec3 min, vec3 max)
{
  map_add_empty_block();
  block_render_data_set_block_bbox(map_get_last_added_element_index(), min, max);
}

void map_add_block_vertices(vec3 positions[24], vec3 normals[24], vec2 uvs[24], vec3 wireframe_color)
{
  map_add_empty_block();

  const uint32_t element_index = map_get_last_added_element_index();
  for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
  {
    block_render_data_set_vertex_position(element_index, vertex_index, positions[vertex_index]);
    block_render_data_set_vertex_normal(element_index, vertex_index, normals[vertex_index]);
    block_render_data_set_vertex_uv(element_index, vertex_index, uvs[vertex_index]);
  }

  block_render_data_set_wireframe_color(element_index, wireframe_color);
}

void map_get_block_wireframe_color(uint32_t element_index, vec3 wireframe_color)
{
  struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Block);
  glm_vec3_copy(element->block.wireframe_color, wireframe_color);
}

void map_set_block_wireframe_color(uint32_t element_index, vec3 wireframe_color)
{
  struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Block);
  glm_vec3_copy(wireframe_color, element->block.wireframe_color);
}

void map_add_empty_entity()
{
  // Add a new entity element
  uint32_t element_index;
  {
    struct Element element;
    element.type = ElementType_Entity;
    element.selected = false;
    element.render_data_index = entity_render_data_get_entity_count();
    util_append_vector_element(elements, &element);

    element_index = map_get_last_added_element_index();

    map_set_entity_id(element_index, "ent_undefined");
  }

  // Add the render data
  {
    entity_render_data_add_entity();
    entity_render_data_set_texture_tint(element_index, GLM_VEC3_ONE);
  }
}

void map_add_entity(vec3 position, const char id[128])
{
  map_add_empty_entity();

  const uint32_t new_entity_index = map_get_last_added_element_index();
  entity_render_data_set_position(new_entity_index, position);
  map_set_entity_id(new_entity_index, id);
}

void map_get_entity_id(uint32_t element_index, char id[128])
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Entity);
  memcpy(id, element->entity.id, 128);
}

void map_set_entity_id(uint32_t element_index, const char id[128])
{
  struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Entity);
  memcpy(element->entity.id, id, 128);
}