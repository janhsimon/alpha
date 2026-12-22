#include "map_transform.h"

#include "grid.h"
#include "map.h"
#include "map_block.h"
#include "map_data.h"
#include "map_select.h"
#include "tool/tool_state.h"
#include "viewport/camera.h"
#include "viewport/viewport.h"

#include <util/util.h>

#include <cglm/vec3.h>

#include <math.h>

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

void update_block_uvs(struct Element* block)
{
  const float scale = 4.0f;

  struct BlockVertices* vertices = util_get_vector_element(get_current_map()->block_vertices, block->vertices_index);
  for (uint32_t face_index = 0; face_index < 6; ++face_index)
  {
    vec3 n, u, v;
    snap_face_normal(vertices->vertices[face_index * 4 + 0].normal, n, u, v);

    vec2 uv;
    for (uint32_t vertex_index = 0; vertex_index < 4; ++vertex_index)
    {
      const uint32_t index = face_index * 4 + vertex_index;
      uv[0] = glm_vec3_dot(vertices->vertices[index].position, u) / scale;
      uv[1] = glm_vec3_dot(vertices->vertices[index].position, v) / scale;

      glm_vec2_copy(uv, vertices->vertices[index].uv);
    }
  }
}

void map_move_selection(vec3 first_vertex_position)
{
  // Find the anchor of the first selected element
  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  uint32_t first_selected_element_index;
  vec3 first_anchor; // The first vertex of the first selected element is the anchor for the move operation
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
    if (!element->selected)
    {
      continue;
    }

    first_selected_element_index = element_index;

    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices =
        util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);
      glm_vec3_copy(vertices->vertices[0].position, first_anchor);
    }
    else if (element->type == ElementType_Entity)
    {
      glm_vec3_copy(util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index), first_anchor);
    }

    break;
  }

  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
    if (!element->selected)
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
      if (element->type == ElementType_Block)
      {
        struct BlockVertices* vertices =
          util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);
        glm_vec3_copy(vertices->vertices[0].position, block_anchor);
      }
      else if (element->type == ElementType_Entity)
      {
        glm_vec3_copy(util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index),
                      block_anchor);
      }

      vec3 first_to_block;
      glm_vec3_sub(block_anchor, first_anchor, first_to_block);
      glm_vec3_add(first_vertex_position, first_to_block, relative_first_vertex_position);
    }
    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices =
        util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);

      for (uint32_t vertex_index = 1; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
      {
        vec3 v;
        glm_vec3_sub(vertices->vertices[vertex_index].position, vertices->vertices[0].position, v);
        glm_vec3_add(relative_first_vertex_position, v, vertices->vertices[vertex_index].position);
      }

      glm_vec3_copy(relative_first_vertex_position, vertices->vertices[0].position);

      if (!get_texture_lock())
      {
        update_block_uvs(element);
      }
    }
    else if (element->type == ElementType_Entity)
    {
      glm_vec3_copy(relative_first_vertex_position,
                    util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index));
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

  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
    if (!element->selected)
    {
      continue;
    }

    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices =
        util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);
      for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
      {
        glm_vec3_add(vertices->vertices[vertex_index].position, nudge, vertices->vertices[vertex_index].position);
      }
    }
    else if (element->type == ElementType_Entity)
    {
      glm_vec3_add(util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index), nudge,
                   util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index));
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

  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
    if (!element->selected)
    {
      continue;
    }

    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices =
        util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);
      for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
      {
        scale_vertex(old_min, old_max, new_min, new_max, vertices->vertices[vertex_index].position);
      }

      if (!get_texture_lock())
      {
        update_block_uvs(element);
      }
    }
    else if (element->type == ElementType_Entity)
    {
      scale_vertex(old_min, old_max, new_min, new_max,
                   util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index));
    }
  }
}

void map_rotate_selection(float degrees)
{
  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
    if (!element->selected || element->type != ElementType_Block)
    {
      continue;
    }

    vec3 center;
    map_get_block_center(element_index, center);

    struct BlockVertices* vertices =
      util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);
    for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
    {
      // Move to rotate around the center
      glm_vec3_sub(vertices->vertices[vertex_index].position, center, vertices->vertices[vertex_index].position);

      // Rotate
      glm_vec3_rotate(vertices->vertices[vertex_index].position, glm_rad(degrees), GLM_YUP);

      // Move back to original position
      glm_vec3_add(vertices->vertices[vertex_index].position, center, vertices->vertices[vertex_index].position);
    }

    if (!get_texture_lock())
    {
      update_block_uvs(element);
    }
  }
}