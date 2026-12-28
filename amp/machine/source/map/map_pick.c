#include "map_pick.h"

#include "block_render_data.h"
#include "entity_render_data.h"
#include "map.h"
#include "viewport/camera.h"
#include "viewport/viewport.h"

#include <cglm/vec2.h>
#include <cglm/vec3.h>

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
  {
    t = 0.0f;
  }
  else if (t > 1.0f)
  {
    t = 1.0f;
  }

  vec2 closest = { a[0] + t * ab[0], a[1] + t * ab[1] };

  const float dx = p[0] - closest[0];
  const float dy = p[1] - closest[1];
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

  bool element_found = false;
  *out_distance = 0.0f;
  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const bool selected = map_is_element_selected(element_index);
    if (selection_filter == ElementSelectionFilter_OnlySelected && !selected)
    {
      continue;
    }
    else if (selection_filter == ElementSelectionFilter_OnlyUnselected && selected)
    {
      continue;
    }

    const enum ElementType type = map_get_element_type(element_index);
    if (type == ElementType_Block)
    {
      // Check for block center
      if (area_filter != BlockAreaFilter_OnlyEdges)
      {
        vec3 center_world;
        map_get_element_center(element_index, center_world);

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
        for (uint32_t edge_index = 0; edge_index < 12; ++edge_index)
        {
          vec3 from, to;
          block_render_data_get_wireframe_edge(element_index, edge_index, from, to);

          vec2 proj_from, proj_to;
          camera_world_to_screen(viewport_get_camera(viewport), from, proj_from);
          camera_world_to_screen(viewport_get_camera(viewport), to, proj_to);

          const float dist = distance_point_segment(mouse_position_viewport, proj_from, proj_to);
          if (!element_found || dist < *out_distance)
          {
            *out_element_index = element_index;
            *out_distance = dist;
            element_found = true;
          }
        }
      }
    }
    else if (type == ElementType_Entity)
    {
      vec3 center_world;
      entity_render_data_get_position(element_index, center_world);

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
  bool element_found = false;
  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    bool hit;
    float distance;

    const enum ElementType type = map_get_element_type(element_index);
    if (type == ElementType_Block)
    {
      // Find the axes of the block
      vec3 block_anchor, axis_x, axis_y, axis_z;
      {
        vec3 x, y, z;
        block_render_data_get_vertex_position(element_index, 0, block_anchor);
        block_render_data_get_vertex_position(element_index, 3, x);
        block_render_data_get_vertex_position(element_index, 1, y);
        block_render_data_get_vertex_position(element_index, 7, z);

        glm_vec3_sub(x, block_anchor, axis_x);
        glm_vec3_sub(y, block_anchor, axis_y);
        glm_vec3_sub(z, block_anchor, axis_z);
      }

      // Transform the mouse ray into the local space of the block
      vec3 local_origin, local_direction;
      {
        vec3 offset;
        glm_vec3_sub(ray_origin, block_anchor, offset);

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
    else if (type == ElementType_Entity)
    {
      vec3 entity_position;
      entity_render_data_get_position(element_index, entity_position);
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