#include "map_transform.h"

#include "block_render_data.h"
#include "entity_render_data.h"
#include "grid.h"
#include "map.h"
#include "tool/tool_state.h"
#include "viewport/camera.h"
#include "viewport/viewport.h"

#include <cglm/vec3.h>

#include <stdint.h>

void map_move_selection(vec3 first_vertex_position)
{
  // Find the anchor of the first selected element
  uint32_t first_selected_element_index;
  vec3 first_anchor; // The first vertex of the first selected element is the anchor for the move operation
  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_selected(element_index))
    {
      continue;
    }

    first_selected_element_index = element_index;

    const enum ElementType type = map_get_element_type(element_index);
    if (type == ElementType_Block)
    {
      block_render_data_get_vertex_position(element_index, 0, first_anchor);
    }
    else if (type == ElementType_Entity)
    {
      entity_render_data_get_position(element_index, first_anchor);
    }

    break;
  }

  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_selected(element_index))
    {
      continue;
    }

    vec3 relative_first_vertex_position;
    if (element_index == first_selected_element_index)
    {
      glm_vec3_copy(first_vertex_position, relative_first_vertex_position);
    }
    else
    {
      vec3 block_anchor; // The first vertex of this element

      const enum ElementType type = map_get_element_type(element_index);
      if (type == ElementType_Block)
      {
        block_render_data_get_vertex_position(element_index, 0, block_anchor);
      }
      else if (type == ElementType_Entity)
      {
        entity_render_data_get_position(element_index, block_anchor);
      }

      vec3 first_to_block;
      glm_vec3_sub(block_anchor, first_anchor, first_to_block);
      glm_vec3_add(first_vertex_position, first_to_block, relative_first_vertex_position);
    }

    const enum ElementType type = map_get_element_type(element_index);
    if (type == ElementType_Block)
    {
      vec3 first_vertex_position;
      block_render_data_get_vertex_position(element_index, 0, first_vertex_position);

      for (uint32_t vertex_index = 1; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
      {
        vec3 this_vertex_position;
        block_render_data_get_vertex_position(element_index, vertex_index, this_vertex_position);

        vec3 offset_to_first_vertex;
        glm_vec3_sub(this_vertex_position, first_vertex_position, offset_to_first_vertex);
        glm_vec3_add(relative_first_vertex_position, offset_to_first_vertex, offset_to_first_vertex);
        block_render_data_set_vertex_position(element_index, vertex_index, offset_to_first_vertex);
      }

      block_render_data_set_vertex_position(element_index, 0, relative_first_vertex_position);

      if (!get_texture_lock())
      {
        block_render_data_update_uvs(element_index);
      }
    }
    else if (type == ElementType_Entity)
    {
      entity_render_data_set_position(element_index, relative_first_vertex_position);
    }
  }
}

void map_nudge_selection(const struct Viewport* viewport, vec2 direction)
{
  vec3 nudge;
  {
    const float amount = get_current_grid_size();
    struct Camera* camera = viewport_get_camera(viewport);

    vec3 right;
    camera_get_right(camera, right);
    glm_vec3_scale(right, direction[0] * amount, right);

    vec3 up;
    camera_get_up(camera, up);
    glm_vec3_scale(up, direction[1] * amount, up);

    glm_vec3_add(right, up, nudge);
  }

  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_selected(element_index))
    {
      continue;
    }

    const enum ElementType type = map_get_element_type(element_index);
    if (type == ElementType_Block)
    {
      for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
      {
        vec3 vertex_position;
        block_render_data_get_vertex_position(element_index, vertex_index, vertex_position);
        glm_vec3_add(vertex_position, nudge, vertex_position);
        block_render_data_set_vertex_position(element_index, vertex_index, vertex_position);
      }
    }
    else if (type == ElementType_Entity)
    {
      vec3 entity_position;
      entity_render_data_get_position(element_index, entity_position);
      glm_vec3_add(entity_position, nudge, entity_position);
      entity_render_data_set_position(element_index, entity_position);
    }
  }
}

static void scale_vertex(vec3 old_min, vec3 old_max, vec3 new_min, vec3 new_max, vec3 v)
{
  for (uint32_t axis_index = 0; axis_index < 3; ++axis_index)
  {
    if (old_min[axis_index] >= old_max[axis_index])
    {
      continue;
    }

    float norm = v[axis_index];
    norm -= old_min[axis_index];
    norm /= (old_max[axis_index] - old_min[axis_index]);

    v[axis_index] = new_min[axis_index] + (new_max[axis_index] - new_min[axis_index]) * norm;
  }
}

void map_scale_selection(vec3 new_min, vec3 new_max)
{
  vec3 old_min, old_max;
  map_get_selection_bbox_world(old_min, old_max);

  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_selected(element_index))
    {
      continue;
    }

    const enum ElementType type = map_get_element_type(element_index);
    if (type == ElementType_Block)
    {
      for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
      {
        vec3 vertex_position;
        block_render_data_get_vertex_position(element_index, vertex_index, vertex_position);
        scale_vertex(old_min, old_max, new_min, new_max, vertex_position);
        block_render_data_set_vertex_position(element_index, vertex_index, vertex_position);
      }

      if (!get_texture_lock())
      {
        block_render_data_update_uvs(element_index);
      }
    }
    else if (type == ElementType_Entity)
    {
      vec3 entity_position;
      entity_render_data_get_position(element_index, entity_position);
      scale_vertex(old_min, old_max, new_min, new_max, entity_position);
      entity_render_data_set_position(element_index, entity_position);
    }
  }
}

void map_rotate_selection(float degrees)
{
  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    // Only rotate selected blocks
    if (!map_is_element_selected(element_index) || map_get_element_type(element_index) != ElementType_Block)
    {
      continue;
    }

    vec3 center;
    map_get_element_center(element_index, center);

    for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
    {
      vec3 vertex_position;
      block_render_data_get_vertex_position(element_index, vertex_index, vertex_position);

      // Move to rotate around the center
      glm_vec3_sub(vertex_position, center, vertex_position);

      // Rotate
      glm_vec3_rotate(vertex_position, glm_rad(degrees), GLM_YUP);

      // Move back to original position
      glm_vec3_add(vertex_position, center, vertex_position);

      block_render_data_set_vertex_position(element_index, vertex_index, vertex_position);
    }

    if (!get_texture_lock())
    {
      block_render_data_update_uvs(element_index);
    }
  }
}