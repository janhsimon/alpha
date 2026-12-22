#include "map_entity.h"

#include "map.h"
#include "map_data.h"
#include "map_element.h"

#include <util/util.h>

#include <assert.h>
#include <stdio.h>

uint32_t map_get_entity_count()
{
  return util_get_vector_element_count(get_current_map()->entity_vertices);
}

void* map_get_raw_entity_vertex_data()
{
  return util_get_vector_raw_data(get_current_map()->entity_vertices);
}

void map_get_entity_position(uint32_t element_index, vec3 position)
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  assert(element->type == ElementType_Entity);
  glm_vec3_copy(util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index), position);
}

void map_get_entity_id(uint32_t element_index, char id[128])
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  assert(element->type == ElementType_Entity);
  memcpy(id, element->entity.id, 128);
}

void map_set_entity_id(uint32_t element_index, char id[128])
{
  struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  assert(element->type == ElementType_Entity);
  memcpy(element->entity.id, id, 128);
}

void add_empty_entity()
{
  struct Element entity;

  entity.selected = false;
  entity.type = ElementType_Entity;

  sprintf(entity.entity.id, "ent_undefined");

  vec3 position;
  util_append_vector_element(get_current_map()->entity_vertices, &position);
  entity.vertices_index = util_get_vector_element_count(get_current_map()->entity_vertices) - 1;

  util_append_vector_element(get_current_map()->elements, &entity);
}

void map_add_entity(vec3 position, const char id[128])
{
  add_empty_entity();

  struct Element* new_entity = util_get_vector_element(get_current_map()->elements, map_get_last_added_element_index());
  glm_vec3_copy(position, util_get_vector_element(get_current_map()->entity_vertices, new_entity->vertices_index));

  memcpy(new_entity->entity.id, id, 128);
}