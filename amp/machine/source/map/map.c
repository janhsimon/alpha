#include "map.h"

#include "grid.h"
#include "map_data.h"
#include "tool/tool_state.h"
#include "viewport/camera.h"
#include "viewport/viewport.h"

#include <util/util.h>

#include <cglm/mat4.h>
#include <cglm/vec2.h>
#include <cglm/vec3.h>

#include <assert.h>
#include <stdio.h>
#include <string.h>

struct Element
{
  enum
  {
    ElementType_Block,
    ElementType_Entity
  } type;

  bool selected;
  uint32_t vertices_index;

  union
  {
    struct
    {
      vec3 color;
    } block;

    struct
    {
      char id[128];
    } entity;
  };
};

static struct Vector* elements = NULL;
static struct Vector* block_vertices = NULL;
static struct Vector* entity_vertices = NULL;

void generate_map()
{
  elements = util_make_vector(sizeof(struct Element), 1000);
  block_vertices = util_make_vector(sizeof(struct BlockVertices), 1000);
  entity_vertices = util_make_vector(sizeof(vec3), 1000);
}

void destroy_map()
{
  util_destroy_vector(elements);
  util_destroy_vector(block_vertices);
  util_destroy_vector(entity_vertices);
}

uint32_t map_get_element_count()
{
  return util_get_vector_element_count(elements);
}

uint32_t map_get_block_count()
{
  return util_get_vector_element_count(block_vertices);
}

uint32_t map_get_entity_count()
{
  return util_get_vector_element_count(entity_vertices);
}

uint32_t map_get_element_vertices_index(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  return element->vertices_index;
}

void* map_get_raw_block_vertex_data()
{
  return util_get_vector_raw_data(block_vertices);
}

void* map_get_raw_entity_vertex_data()
{
  return util_get_vector_raw_data(entity_vertices);
}

void map_get_element_bbox(uint32_t element_index, vec3 min, vec3 max)
{
  const struct Element* element = util_get_vector_element(elements, element_index);

  if (element->type == ElementType_Block)
  {
    struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);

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
    glm_vec3_copy(util_get_vector_element(entity_vertices, element->vertices_index), min);
    glm_vec3_copy(min, max);
  }
}

bool map_is_element_block(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  return element->type == ElementType_Block;
}

bool map_is_element_entity(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  return element->type == ElementType_Entity;
}

void map_get_block_triangle_positions(uint32_t element_index, uint32_t triangle_index, vec3 a, vec3 b, vec3 c)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Block);
  struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);

  const uint32_t first_index = triangle_index * 3;
  glm_vec3_copy(vertices->vertices[indices[first_index + 0]].position, a);
  glm_vec3_copy(vertices->vertices[indices[first_index + 1]].position, b);
  glm_vec3_copy(vertices->vertices[indices[first_index + 2]].position, c);
}

void map_get_block_color(uint32_t element_index, vec3 color)
{
  struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Block);
  glm_vec3_copy(element->block.color, color);
}

void map_set_block_color(uint32_t element_index, vec3 color)
{
  struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Block);
  glm_vec3_copy(color, element->block.color);
}

void map_get_block_vertices(uint32_t element_index, vec3 positions[24], vec3 normals[24], vec2 uvs[24])
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Block);
  struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);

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

void map_get_entity_position(uint32_t element_index, vec3 position)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Entity);
  glm_vec3_copy(util_get_vector_element(entity_vertices, element->vertices_index), position);
}

void map_get_entity_id(uint32_t element_index, char id[128])
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Entity);
  memcpy(id, element->entity.id, 128);
}

void map_set_entity_id(uint32_t element_index, char id[128])
{
  struct Element* element = util_get_vector_element(elements, element_index);
  assert(element->type == ElementType_Entity);
  memcpy(element->entity.id, id, 128);
}

void map_deselect_element(uint32_t element_index)
{
  struct Element* element = util_get_vector_element(elements, element_index);
  element->selected = false;
}

void map_deselect_all_elements()
{
  if (map_get_selection_info(NULL) != MapSelectionInfo_None)
  {
    vec3 selection_min, selection_max;
    map_get_selection_bbox_world(selection_min, selection_max);

    vec3 old_bbox_from, old_bbox_to;
    get_last_selection_bbox(old_bbox_from, old_bbox_to);

    for (uint32_t axis = 0; axis < 3; ++axis)
    {
      if (selection_min[axis] >= selection_max[axis])
      {
        selection_min[axis] = old_bbox_from[axis];
        selection_max[axis] = old_bbox_to[axis];
      }
    }

    set_last_selection_bbox(selection_min, selection_max);
  }

  const uint32_t element_count = util_get_vector_element_count(elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    map_deselect_element(element_index);
  }
}

uint32_t map_get_last_added_element_index()
{
  const uint32_t element_count = util_get_vector_element_count(elements);
  return element_count - 1;
}

static float distance_point_segment(vec2 p, vec2 a, vec2 b)
{
  vec2 ab;
  glm_vec2_sub(b, a, ab);

  vec2 ap;
  glm_vec2_sub(p, a, ap);

  const float ab_len_sq = ab[0] * ab[0] + ab[1] * ab[1];

  if (ab_len_sq < 0.0001f)
  {
    float dx = p[0] - a[0];
    float dy = p[1] - a[1];
    return sqrtf(dx * dx + dy * dy);
  }

  float t = (ap[0] * ab[0] + ap[1] * ab[1]) / ab_len_sq;

  if (t < 0.0f)
    t = 0.0f;
  if (t > 1.0f)
    t = 1.0f;

  vec2 closest = { a[0] + t * ab[0], a[1] + t * ab[1] };

  float dx = p[0] - closest[0];
  float dy = p[1] - closest[1];

  return sqrtf(dx * dx + dy * dy);
}

bool map_get_closest_element_to(struct Viewport* viewport,
                                vec2 mouse_position,
                                enum ElementSelectionFilter selection_filter,
                                enum BlockAreaFilter area_filter,
                                uint32_t* out_element_index,
                                float* out_distance)
{
  // Bring mouse position from screen to viewport space
  // TODO: Move this to viewport
  uint32_t x, y;
  viewport_get_position(viewport, &x, &y);
  vec2 viewport_pos = { x, y };
  vec2 mouse_position_viewport;
  glm_vec2_sub(mouse_position, viewport_pos, mouse_position_viewport);

  const uint32_t element_count = util_get_vector_element_count(elements);
  bool element_found = false;
  *out_distance = 0.0f;
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(elements, element_index);
    if (selection_filter == ElementSelectionFilter_OnlySelected && !element->selected)
    {
      continue;
    }
    else if (selection_filter == ElementSelectionFilter_OnlyUnselected && element->selected)
    {
      continue;
    }

    if (element->type == ElementType_Block)
    {
      // Check for block center
      if (area_filter != BlockAreaFilter_OnlyEdges)
      {
        vec3 center_world;
        map_get_block_center(element_index, center_world);

        vec2 center_screen;
        camera_world_to_screen(viewport_get_camera(viewport), center_world, center_screen);

        const float dist = glm_vec3_distance(mouse_position_viewport, center_screen);
        if (!element_found || dist < *out_distance)
        {
          *out_element_index = element_index;
          *out_distance = dist;
          element_found = true;
        }
      }

      // Check for edges
      if (area_filter != BlockAreaFilter_OnlyCenter)
      {
        struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);
        for (uint32_t index = 36; index < 60; index += 2)
        {
          vec3 a, b;
          glm_vec3_copy(vertices->vertices[indices[index]].position, a);
          glm_vec3_copy(vertices->vertices[indices[index + 1]].position, b);

          vec2 proj_a, proj_b;
          camera_world_to_screen(viewport_get_camera(viewport), a, proj_a);
          camera_world_to_screen(viewport_get_camera(viewport), b, proj_b);

          const float dist = distance_point_segment(mouse_position_viewport, proj_a, proj_b);
          if (!element_found || dist < *out_distance)
          {
            *out_element_index = element_index;
            *out_distance = dist;
            element_found = true;
          }
        }
      }
    }
    else if (element->type == ElementType_Entity)
    {
      vec3 center_world;
      glm_vec3_copy(util_get_vector_element(entity_vertices, element->vertices_index), center_world);

      vec2 center_screen;
      camera_world_to_screen(viewport_get_camera(viewport), center_world, center_screen);

      const float dist = glm_vec3_distance(mouse_position_viewport, center_screen);
      if (!element_found || dist < *out_distance)
      {
        *out_element_index = element_index;
        *out_distance = dist;
        element_found = true;
      }
    }
  }

  return element_found;
}

static bool ray_intersects_aabb(vec3 origin, vec3 direction, float* distance)
{
  float tmin = 0.0f;
  float tmax = FLT_MAX;

  for (int i = 0; i < 3; i++)
  {
    if (fabsf(direction[i]) < 0.000001f)
    {
      if (origin[i] < 0.0f || origin[i] > 1.0f)
      {
        return false;
      }
    }
    else
    {
      const float inv_d = 1.0f / direction[i];

      float t1 = (0.0f - origin[i]) * inv_d;
      float t2 = (1.0f - origin[i]) * inv_d;

      if (t1 > t2)
      {
        float temp = t1;
        t1 = t2;
        t2 = temp;
      }

      tmin = fmaxf(tmin, t1);
      tmax = fminf(tmax, t2);

      if (tmin > tmax)
      {
        return false;
      }
    }
  }

  *distance = tmin;
  return true;
}

bool map_pick_element_at(vec3 ray_origin, vec3 ray_direction, uint32_t* out_element_index, float* out_distance)
{
  const uint32_t element_count = util_get_vector_element_count(elements);
  bool element_found = false;
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(elements, element_index);
    if (element->type != ElementType_Block)
    {
      continue;
    }

    struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);

    // Find the axes of the block
    vec3 axis_x, axis_y, axis_z;
    glm_vec3_sub(vertices->vertices[3].position, vertices->vertices[0].position, axis_x);
    glm_vec3_sub(vertices->vertices[1].position, vertices->vertices[0].position, axis_y);
    glm_vec3_sub(vertices->vertices[7].position, vertices->vertices[0].position, axis_z);

    // Transform the mouse ray into the local space of the block
    vec3 local_origin, local_direction;
    {
      vec3 offset;
      glm_vec3_sub(ray_origin, vertices->vertices[0].position, offset);

      const float len_x = glm_vec3_dot(axis_x, axis_x);
      const float len_y = glm_vec3_dot(axis_y, axis_y);
      const float len_z = glm_vec3_dot(axis_z, axis_z);

      local_origin[0] = glm_vec3_dot(offset, axis_x) / len_x;
      local_origin[1] = glm_vec3_dot(offset, axis_y) / len_y;
      local_origin[2] = glm_vec3_dot(offset, axis_z) / len_z;

      local_direction[0] = glm_vec3_dot(ray_direction, axis_x) / len_x;
      local_direction[1] = glm_vec3_dot(ray_direction, axis_y) / len_y;
      local_direction[2] = glm_vec3_dot(ray_direction, axis_z) / len_z;
    }

    float distance;
    if (ray_intersects_aabb(local_origin, local_direction, &distance))
    {
      if (!element_found)
      {
        element_found = true;
        *out_distance = distance;
        *out_element_index = element_index;
      }
      else if (distance < *out_distance)
      {
        *out_distance = distance;
        *out_element_index = element_index;
      }
    }
  }

  return element_found;
}

bool map_is_element_selected(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(elements, element_index);
  return element->selected;
}

void map_select_element(uint32_t element_index)
{
  struct Element* element = util_get_vector_element(elements, element_index);
  element->selected = true;
}

bool map_is_mouse_in_selection_bbox(struct Viewport* viewport, vec2 mouse_position)
{
  if (map_get_selection_info(NULL) == MapSelectionInfo_None)
  {
    return false;
  }

  // Bring mouse position from screen to viewport space
  // TODO: Move this to viewport
  uint32_t x, y;
  viewport_get_position(viewport, &x, &y);
  vec2 viewport_pos = { x, y };
  vec2 mouse_position_viewport;
  glm_vec2_sub(mouse_position, viewport_pos, mouse_position_viewport);

  vec3 selection_min, selection_max; // In world space
  map_get_selection_bbox_world(selection_min, selection_max);

  vec2 selection_min_screen, selection_max_screen; // In screen space
  camera_world_to_screen(viewport_get_camera(viewport), selection_min, selection_min_screen);
  camera_world_to_screen(viewport_get_camera(viewport), selection_max, selection_max_screen);

  for (uint32_t axis = 0; axis < 2; ++axis)
  {
    // Fix min/max
    if (selection_max_screen[axis] < selection_min_screen[axis])
    {
      const float temp = selection_min_screen[axis];
      selection_min_screen[axis] = selection_max_screen[axis];
      selection_max_screen[axis] = temp;
    }

    if (mouse_position_viewport[axis] < selection_min_screen[axis] ||
        mouse_position_viewport[axis] > selection_max_screen[axis])
    {
      return false;
    }
  }

  return true;
}

void map_select_elements_in_bbox(vec3 min, vec3 max)
{
  const uint32_t element_count = util_get_vector_element_count(elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    vec3 element_min, element_max;
    map_get_element_bbox(element_index, element_min, element_max);

    bool element_inside = true;
    for (uint32_t axis_index = 0; axis_index < 3; ++axis_index)
    {
      if (element_min[axis_index] < min[axis_index] || element_max[axis_index] > max[axis_index])
      {
        element_inside = false;
        break;
      }
    }

    if (element_inside)
    {
      map_select_element(element_index);
    }
  }
}

enum MapSelectionInfo map_get_selection_info(uint32_t* single_selected_element_index)
{
  enum MapSelectionInfo info = MapSelectionInfo_None;

  const uint32_t element_count = util_get_vector_element_count(elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(elements, element_index);
    if (element->selected)
    {
      if (info == MapSelectionInfo_None)
      {
        if (single_selected_element_index)
        {
          *single_selected_element_index = element_index;
        }

        info = MapSelectionInfo_Single;
      }
      else if (info == MapSelectionInfo_Single)
      {
        info = MapSelectionInfo_Multi;
      }
      else if (info == MapSelectionInfo_Multi)
      {
        break;
      }
    }
  }

  return info;
}

void map_get_selection_bbox_world(vec3 min, vec3 max)
{
  const uint32_t element_count = util_get_vector_element_count(elements);
  bool first_selected_element = true;
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(elements, element_index);
    if (!element->selected)
    {
      continue;
    }

    // Initialize output bbox
    if (first_selected_element)
    {
      map_get_element_bbox(element_index, min, max);
      first_selected_element = false;
    }
    // Extend output bbox
    else
    {
      vec3 element_min, element_max;
      map_get_element_bbox(element_index, element_min, element_max);

      for (uint32_t axis_index = 0; axis_index < 3; ++axis_index)
      {
        if (element_min[axis_index] < min[axis_index])
        {
          min[axis_index] = element_min[axis_index];
        }

        if (element_max[axis_index] > max[axis_index])
        {
          max[axis_index] = element_max[axis_index];
        }
      }
    }
  }
}

void map_get_selection_first_vertex(vec3 v)
{
  const uint32_t element_count = util_get_vector_element_count(elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_selected(element_index))
    {
      continue;
    }

    const struct Element* element = util_get_vector_element(elements, element_index);
    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);
      glm_vec3_copy(vertices->vertices[0].position, v);
    }
    else if (element->type == ElementType_Entity)
    {
      glm_vec3_copy(util_get_vector_element(entity_vertices, element->vertices_index), v);
    }

    return;
  }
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

static void update_block_uvs(struct Element* block)
{
  const float scale = 4.0f;

  struct BlockVertices* vertices = util_get_vector_element(block_vertices, block->vertices_index);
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
  const uint32_t element_count = util_get_vector_element_count(elements);
  uint32_t first_selected_element_index;
  vec3 first_anchor; // The first vertex of the first selected element is the anchor for the move operation
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(elements, element_index);
    if (!element->selected)
    {
      continue;
    }

    first_selected_element_index = element_index;

    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);
      glm_vec3_copy(vertices->vertices[0].position, first_anchor);
    }
    else if (element->type == ElementType_Entity)
    {
      glm_vec3_copy(util_get_vector_element(entity_vertices, element->vertices_index), first_anchor);
    }

    break;
  }

  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    struct Element* element = util_get_vector_element(elements, element_index);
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
        struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);
        glm_vec3_copy(vertices->vertices[0].position, block_anchor);
      }
      else if (element->type == ElementType_Entity)
      {
        glm_vec3_copy(util_get_vector_element(entity_vertices, element->vertices_index), block_anchor);
      }

      vec3 first_to_block;
      glm_vec3_sub(block_anchor, first_anchor, first_to_block);
      glm_vec3_add(first_vertex_position, first_to_block, relative_first_vertex_position);
    }
    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);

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
      glm_vec3_copy(relative_first_vertex_position, util_get_vector_element(entity_vertices, element->vertices_index));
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

  const uint32_t element_count = util_get_vector_element_count(elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(elements, element_index);
    if (!element->selected)
    {
      continue;
    }

    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);
      for (uint32_t vertex_index = 0; vertex_index < VERTEX_COUNT_PER_BLOCK; ++vertex_index)
      {
        glm_vec3_add(vertices->vertices[vertex_index].position, nudge, vertices->vertices[vertex_index].position);
      }
    }
    else if (element->type == ElementType_Entity)
    {
      glm_vec3_add(util_get_vector_element(entity_vertices, element->vertices_index), nudge,
                   util_get_vector_element(entity_vertices, element->vertices_index));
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

  const uint32_t element_count = util_get_vector_element_count(elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    struct Element* element = util_get_vector_element(elements, element_index);
    if (!element->selected)
    {
      continue;
    }

    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);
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
                   util_get_vector_element(entity_vertices, element->vertices_index));
    }
  }
}

void map_rotate_selection(float degrees)
{
  const uint32_t element_count = util_get_vector_element_count(elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    struct Element* element = util_get_vector_element(elements, element_index);
    if (!element->selected || element->type != ElementType_Block)
    {
      continue;
    }

    vec3 center;
    map_get_block_center(element_index, center);

    struct BlockVertices* vertices = util_get_vector_element(block_vertices, element->vertices_index);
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

static void set_block(struct Element* block, vec3 min, vec3 max)
{
  struct BlockVertices* vertices = util_get_vector_element(block_vertices, block->vertices_index);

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

static void add_empty_block()
{
  struct Element block;

  block.selected = false;
  block.type = ElementType_Block;

  calc_random_block_color(block.block.color);

  struct BlockVertices vertices;
  util_append_vector_element(block_vertices, &vertices);
  block.vertices_index = util_get_vector_element_count(block_vertices) - 1;

  util_append_vector_element(elements, &block);
}

void map_add_block(vec3 min, vec3 max)
{
  add_empty_block();

  struct Element* new_block = util_get_vector_element(elements, map_get_last_added_element_index());
  set_block(new_block, min, max);
}

void map_add_block_vertices(vec3 positions[24], vec3 normals[24], vec2 uvs[24])
{
  add_empty_block();

  struct Element* new_block = util_get_vector_element(elements, map_get_last_added_element_index());
  struct BlockVertices* vertices = util_get_vector_element(block_vertices, new_block->vertices_index);

  for (uint32_t vertex_index = 0; vertex_index < 24; ++vertex_index)
  {
    glm_vec3_copy(positions[vertex_index], vertices->vertices[vertex_index].position);
    glm_vec3_copy(normals[vertex_index], vertices->vertices[vertex_index].normal);
    glm_vec2_copy(uvs[vertex_index], vertices->vertices[vertex_index].uv);
  }
}

static void add_empty_entity()
{
  struct Element entity;

  entity.selected = false;
  entity.type = ElementType_Entity;

  sprintf(entity.entity.id, "ent_undefined");

  vec3 position;
  util_append_vector_element(entity_vertices, &position);
  entity.vertices_index = util_get_vector_element_count(entity_vertices) - 1;

  util_append_vector_element(elements, &entity);
}

void map_add_entity(vec3 position, const char id[128])
{
  add_empty_entity();

  struct Element* new_entity = util_get_vector_element(elements, map_get_last_added_element_index());
  glm_vec3_copy(position, util_get_vector_element(entity_vertices, new_entity->vertices_index));

  memcpy(new_entity->entity.id, id, 128);
}

void map_duplicate_selection()
{
  // Find the first selected element
  const uint32_t original_element_count = util_get_vector_element_count(elements);
  for (uint32_t element_index = 0; element_index < original_element_count; ++element_index)
  {
    struct Element* element = util_get_vector_element(elements, element_index);
    if (!element->selected)
    {
      continue;
    }

    // Deselect the selected element, add a new element, copy the data and select that
    element->selected = false;

    vec3 min, max;
    map_get_element_bbox(element_index, min, max);

    struct Element* duplicated_element;
    if (element->type == ElementType_Block)
    {
      add_empty_block();

      duplicated_element = util_get_vector_element(elements, map_get_last_added_element_index());
      set_block(duplicated_element, min, max);
    }
    else if (element->type == ElementType_Entity)
    {
      add_empty_entity();

      duplicated_element = util_get_vector_element(elements, map_get_last_added_element_index());
      glm_vec3_copy(min, util_get_vector_element(entity_vertices, duplicated_element->vertices_index));
    }

    duplicated_element->selected = true;
  }
}

static void delete_element(uint32_t index)
{
  const struct Element* element = util_get_vector_element(elements, index);

  struct Vector* vertices_vector = NULL;
  if (element->type == ElementType_Block)
  {
    vertices_vector = block_vertices;
  }
  else if (element->type == ElementType_Entity)
  {
    vertices_vector = entity_vertices;
  }

  // Find the element that owns the last vertex entry
  const uint32_t last_vertex_index = util_get_vector_element_count(vertices_vector) - 1;
  if (element->vertices_index != last_vertex_index)
  {
    const uint32_t element_count = util_get_vector_element_count(elements);

    bool found = false;
    for (uint32_t candidate_index = 0; candidate_index < element_count; ++candidate_index)
    {
      struct Element* candidate = util_get_vector_element(elements, candidate_index);
      if (candidate->type == element->type && candidate->vertices_index == last_vertex_index)
      {
        candidate->vertices_index = element->vertices_index;
        found = true;
        break;
      }
    }
    assert(found);
  }

  util_remove_vector_element(vertices_vector, element->vertices_index);
  util_remove_vector_element(elements, index);
}

void map_delete_selection()
{
  // Deleting from the back is faster so reverse it
  const uint32_t element_count = util_get_vector_element_count(elements);
  for (uint32_t element_index = element_count; element_index > 0; --element_index)
  {
    const uint32_t corrected_element_index = element_index - 1;
    const struct Element* element = util_get_vector_element(elements, corrected_element_index);
    if (element->selected)
    {
      delete_element(corrected_element_index);
    }
  }
}
