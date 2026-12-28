#include "map_select.h"

#include "block_render_data.h"
#include "entity_render_data.h"
#include "map.h"
#include "tool/tool_state.h"
#include "viewport/camera.h"
#include "viewport/viewport.h"

#include <cglm/vec2.h>
#include <cglm/vec3.h>

void map_select_element(uint32_t element_index)
{
  map_set_element_selected(element_index, true);

  const enum ElementType type = map_get_element_type(element_index);
  if (type == ElementType_Block)
  {
    block_render_data_set_wireframe_color(element_index, (vec3){ 1.0f, 0.0f, 0.0f });
    block_render_data_set_texture_tint(element_index, (vec3){ 1.0f, 0.0f, 0.0f });
  }
  else if (type == ElementType_Entity)
  {
    entity_render_data_set_texture_tint(element_index, (vec3){ 1.0f, 0.0f, 0.0f });
  }
}

void map_select_elements_in_bbox(vec3 min, vec3 max)
{
  const uint32_t element_count = map_get_element_count();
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

void map_deselect_element(uint32_t element_index)
{
  map_set_element_selected(element_index, false);

  const enum ElementType type = map_get_element_type(element_index);
  if (type == ElementType_Block)
  {
    // Copy the wireframe color from the block to the render data
    vec3 wireframe_color;
    map_get_block_wireframe_color(element_index, wireframe_color);
    block_render_data_set_wireframe_color(element_index, wireframe_color);

    block_render_data_set_texture_tint(element_index, GLM_VEC3_ONE);
  }
  else if (type == ElementType_Entity)
  {
    entity_render_data_set_texture_tint(element_index, GLM_VEC3_ONE);
  }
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

  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    map_deselect_element(element_index);
  }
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

enum MapSelectionInfo map_get_selection_info(uint32_t* single_selected_element_index)
{
  enum MapSelectionInfo info = MapSelectionInfo_None;

  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (map_is_element_selected(element_index))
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
  const uint32_t element_count = map_get_element_count();
  bool first_selected_element = true;
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_selected(element_index))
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
      block_render_data_get_vertex_position(element_index, 0, v);
    }
    else if (type == ElementType_Entity)
    {
      entity_render_data_get_position(element_index, v);
    }

    return;
  }
}

void map_duplicate_selection()
{
  const uint32_t original_element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < original_element_count; ++element_index)
  {
    if (!map_is_element_selected(element_index))
    {
      continue;
    }

    // Deselect the selected element, add a new element, copy the data and select that
    map_deselect_element(element_index);

    vec3 min, max;
    map_get_element_bbox(element_index, min, max);

    uint32_t duplicated_element_index;
    const enum ElementType type = map_get_element_type(element_index);
    if (type == ElementType_Block)
    {
      map_add_empty_block();
      duplicated_element_index = map_get_last_added_element_index();
      block_render_data_set_block_bbox(duplicated_element_index, min, max);
    }
    else if (type == ElementType_Entity)
    {
      map_add_empty_entity();
      duplicated_element_index = map_get_last_added_element_index();
      entity_render_data_set_position(duplicated_element_index, min);
    }

    map_select_element(duplicated_element_index);
  }
}

void map_delete_selection()
{
  // Deleting from the back is faster so reverse it
  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = element_count; element_index > 0; --element_index)
  {
    const uint32_t corrected_element_index = element_index - 1;
    if (map_is_element_selected(corrected_element_index))
    {
      map_delete_element(corrected_element_index);
    }
  }
}