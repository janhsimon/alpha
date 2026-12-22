#include "map_select.h"

#include "map.h"
#include "map_block.h"
#include "map_data.h"
#include "map_element.h"
#include "map_entity.h"
#include "tool/tool_state.h"
#include "viewport/camera.h"
#include "viewport/viewport.h"

#include <util/util.h>

#include <assert.h>

void map_deselect_element(uint32_t element_index)
{
  struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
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

  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    map_deselect_element(element_index);
  }
}

bool map_is_element_selected(uint32_t element_index)
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
  return element->selected;
}

void map_select_element(uint32_t element_index)
{
  struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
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
  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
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

  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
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
  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  bool first_selected_element = true;
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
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
  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_selected(element_index))
    {
      continue;
    }

    const struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
    if (element->type == ElementType_Block)
    {
      struct BlockVertices* vertices =
        util_get_vector_element(get_current_map()->block_vertices, element->vertices_index);
      glm_vec3_copy(vertices->vertices[0].position, v);
    }
    else if (element->type == ElementType_Entity)
    {
      glm_vec3_copy(util_get_vector_element(get_current_map()->entity_vertices, element->vertices_index), v);
    }

    return;
  }
}

void map_duplicate_selection()
{
  // Find the first selected element
  const uint32_t original_element_count = util_get_vector_element_count(get_current_map()->elements);
  for (uint32_t element_index = 0; element_index < original_element_count; ++element_index)
  {
    struct Element* element = util_get_vector_element(get_current_map()->elements, element_index);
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

      duplicated_element = util_get_vector_element(get_current_map()->elements, map_get_last_added_element_index());
      set_block(duplicated_element, min, max);
    }
    else if (element->type == ElementType_Entity)
    {
      add_empty_entity();

      duplicated_element = util_get_vector_element(get_current_map()->elements, map_get_last_added_element_index());
      glm_vec3_copy(min,
                    util_get_vector_element(get_current_map()->entity_vertices, duplicated_element->vertices_index));
    }

    duplicated_element->selected = true;
  }
}

static void delete_element(uint32_t index)
{
  const struct Element* element = util_get_vector_element(get_current_map()->elements, index);

  struct Vector* vertices_vector = NULL;
  if (element->type == ElementType_Block)
  {
    vertices_vector = get_current_map()->block_vertices;
  }
  else if (element->type == ElementType_Entity)
  {
    vertices_vector = get_current_map()->entity_vertices;
  }

  // Find the element that owns the last vertex entry
  const uint32_t last_vertex_index = util_get_vector_element_count(vertices_vector) - 1;
  if (element->vertices_index != last_vertex_index)
  {
    const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);

    bool found = false;
    for (uint32_t candidate_index = 0; candidate_index < element_count; ++candidate_index)
    {
      struct Element* candidate = util_get_vector_element(get_current_map()->elements, candidate_index);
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
  util_remove_vector_element(get_current_map()->elements, index);
}

void map_delete_selection()
{
  // Deleting from the back is faster so reverse it
  const uint32_t element_count = util_get_vector_element_count(get_current_map()->elements);
  for (uint32_t element_index = element_count; element_index > 0; --element_index)
  {
    const uint32_t corrected_element_index = element_index - 1;
    const struct Element* element = util_get_vector_element(get_current_map()->elements, corrected_element_index);
    if (element->selected)
    {
      delete_element(corrected_element_index);
    }
  }
}