#include "entity_render_data.h"

#include <util/util.h>

#include <cglm/vec3.h>

struct EntityRenderData
{
  vec3 position, texture_tint;
};

static struct Vector* entity_render_data = NULL;

void init_entity_render_data(uint32_t initial_capacity)
{
  entity_render_data = util_make_vector(sizeof(struct EntityRenderData), initial_capacity);
}

void free_entity_render_data()
{
  util_destroy_vector(entity_render_data);
}

uint32_t entity_render_data_get_entity_count()
{
  return util_get_vector_element_count(entity_render_data);
}

void* entity_render_data_get_raw()
{
  return util_get_vector_raw_data(entity_render_data);
}

uint32_t entity_render_data_get_size()
{
  return util_get_vector_element_count(entity_render_data) * sizeof(struct EntityRenderData);
}

void entity_render_data_add_entity()
{
  struct EntityRenderData new_entity;
  util_append_vector_element(entity_render_data, &new_entity);
}

void entity_render_data_remove_entity(uint32_t element_index)
{
  util_remove_vector_element(entity_render_data, element_index);
}

static struct EntityRenderData* get_entity_render_data(uint32_t element_index)
{
  return util_get_vector_element(entity_render_data, map_get_element_render_data_index(element_index));
}

void entity_render_data_get_position(uint32_t element_index, vec3 position)
{
  struct EntityRenderData* render_data = get_entity_render_data(element_index);
  glm_vec3_copy(render_data->position, position);
}

void entity_render_data_set_position(uint32_t element_index, vec3 position)
{
  struct EntityRenderData* render_data = get_entity_render_data(element_index);
  glm_vec3_copy(position, render_data->position);
}

void entity_render_data_get_texture_tint(uint32_t element_index, vec3 texture_tint)
{
  struct EntityRenderData* render_data = get_entity_render_data(element_index);
  glm_vec3_copy(render_data->texture_tint, texture_tint);
}

void entity_render_data_set_texture_tint(uint32_t element_index, vec3 texture_tint)
{
  struct EntityRenderData* render_data = get_entity_render_data(element_index);
  glm_vec3_copy(texture_tint, render_data->texture_tint);
}