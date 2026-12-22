#include "map_pick.h"

#include "map.h"
#include "map_block.h"
#include "map_data.h"
#include "map_element.h"
#include "viewport/camera.h"
#include "viewport/viewport.h"

#include <util/util.h>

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

  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  bool element_found = false;
  *out_distance = 0.0f;
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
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
        struct BlockVertices* vertices =
          util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);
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
      glm_vec3_copy(util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index), center_world);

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
        const float temp = t1;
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

static bool
ray_intersects_sphere(vec3 origin, vec3 direction, vec3 sphere_position, float sphere_radius, float* distance)
{
  vec3 oc;
  glm_vec3_sub(origin, sphere_position, oc);

  const float a = glm_vec3_dot(direction, direction);
  const float b = 2.0f * glm_vec3_dot(oc, direction);
  const float c = glm_vec3_dot(oc, oc) - sphere_radius * sphere_radius;

  const float discriminant = b * b - 4.0f * a * c;

  if (discriminant < 0.0f)
  {
    return false;
  }

  const float sqrt_discriminant = sqrtf(discriminant);
  const float t1 = (-b - sqrt_discriminant) / (2.0f * a);
  const float t2 = (-b + sqrt_discriminant) / (2.0f * a);

  if (t1 >= 0.0f)
  {
    *distance = t1;
    return true;
  }

  if (t2 >= 0.0f)
  {
    *distance = t2;
    return true;
  }

  return false;
}

bool map_pick_element_at(vec3 ray_origin, vec3 ray_direction, uint32_t* out_element_index, float* out_distance)
{
  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  bool element_found = false;
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    bool hit;
    float distance;

    const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices =
        util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);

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

      hit = ray_intersects_aabb(local_origin, local_direction, &distance);
    }
    else if (element->type == ElementType_Entity)
    {
      vec3 entity_position;
      glm_vec3_copy(util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index),
                    entity_position);
      hit = ray_intersects_sphere(ray_origin, ray_direction, entity_position, 1.0f, &distance);
    }

    if (!hit)
    {
      continue;
    }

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

  return element_found;
}