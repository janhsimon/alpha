#include "map_element.h"

#include "map.h"
#include "map_data.h"

#include <util/util.h>

uint32_t map_get_element_count()
{
  return util_get_vector_element_count(get_current_map()->elements);
}

uint32_t map_get_element_vertices_index(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  return element->vertices_index;
}

void map_get_element_bbox(uint32_t element_index, vec3 min, vec3 max)
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);

  if (element->type == ElementType_Block)
  {
    struct BlockVertices* vertices =
      util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);

    glm_vec3_copy(vertices->vertices[0].position, min);
    glm_vec3_copy(vertices->vertices[0].position, max);

    for (uint32_t vertex_index = 1; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
    {
      for (uint32_t axis_index = 0; axis_index < 3; ++axis_index)
      {
        const float current_value = vertices->vertices[vertex_index].position[axis_index];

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
    glm_vec3_copy(util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index), min);
    glm_vec3_copy(min, max);
  }
}

bool map_is_element_block(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  return element->type == ElementType_Block;
}

bool map_is_element_entity(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  return element->type == ElementType_Entity;
}

uint32_t map_get_last_added_element_index()
{
  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  return element_count - 1;
}