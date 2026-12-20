#include "add_entity_tool.h"

#include "grid.h"
#include "gui/gui.h"
#include "input.h"
#include "map/map.h"
#include "tool_state.h"
#include "viewport/camera.h"
#include "viewport/gizmo.h"
#include "viewport/viewport.h"

#include <cglm/vec2.h>
#include <cglm/vec3.h>

static bool is_adding = false;

static vec3 entity_spawn_position; // Spawn position of the new entity in world space

void add_entity_tool_on_tool_activate()
{
  map_deselect_all_elements();
}

static void update_entity_spawn_position(struct Viewport* viewport, vec2 mouse_position, bool initial)
{
  struct Camera* camera = viewport_get_camera(viewport);

  vec3 world_pos;
  camera_screen_to_world_2d(camera, mouse_position, world_pos);

  vec3 camera_forward;
  camera_get_forward(camera, camera_forward);

  for (int i = 0; i < 3; ++i)
  {
    if (camera_forward[i] == 0.0f)
    {
      entity_spawn_position[i] = world_pos[i];
    }
  }

  // Find depth-component
  if (initial)
  {
    vec3 last_selection_bbox_min, last_selection_bbox_max;
    get_last_selection_bbox(last_selection_bbox_min, last_selection_bbox_max);

    vec3 center;
    glm_vec3_add(last_selection_bbox_min, last_selection_bbox_max, center);
    glm_vec3_scale(center, 0.5f, center);

    vec3 camera_forward;
    camera_get_forward(camera, camera_forward);
    for (int i = 0; i < 3; ++i)
    {
      if (camera_forward[i] != 0.0f)
      {
        entity_spawn_position[i] = center[i];
      }
    }
  }

  // Snap to grid
  grid_snap(entity_spawn_position, entity_spawn_position);
}

bool add_entity_tool_on_mouse_button_pressed(struct Viewport* viewport, enum MouseButton button, vec2 mouse_position)
{
  if (button != MouseButton_Left)
  {
    return false;
  }

  input_use_draw_cursor();
  is_adding = true;

  update_entity_spawn_position(viewport, mouse_position, true);

  return true;
}

bool add_entity_tool_on_mouse_button_clicked(struct Viewport* viewport, enum MouseButton button, vec2 mouse_position)
{
  if (!is_adding)
  {
    return false;
  }

  is_adding = false;

  map_add_entity(entity_spawn_position, get_active_entity_id());
  map_select_element(map_get_last_added_element_index());

  activate_tool(Tool_Scale);

  return true;
}

bool add_entity_tool_on_mouse_moved(struct Viewport* viewport, vec2 mouse_position)
{
  return false;
}

bool add_entity_tool_on_mouse_dragged(struct Viewport* viewport, enum MouseButton button, vec2 mouse_position)
{
  if (button != MouseButton_Left)
  {
    return false;
  }

  update_entity_spawn_position(viewport, mouse_position, false);

  return true;
}

bool add_entity_tool_on_mouse_drag_finished(struct Viewport* viewport, enum MouseButton button, vec2 mouse_position)
{
  if (!is_adding)
  {
    return false;
  }

  is_adding = false;

  map_add_entity(entity_spawn_position, get_active_entity_id());
  map_select_element(map_get_last_added_element_index());

  activate_tool(Tool_Scale);

  return true;
}

void add_entity_tool_draw_gizmo(const struct Viewport* viewport)
{
  if (!is_adding)
  {
    return;
  }

  // Get the entity position in clip space
  vec2 entity_clip;
  {
    struct Camera* camera = viewport_get_camera(viewport);
    camera_world_to_clip(camera, entity_spawn_position, entity_clip);
  }

  // Get the viewport size
  vec2 viewport_size;
  {
    uint32_t w, h;
    viewport_get_resolution(viewport, &w, &h);
    glm_vec2_copy((vec2){ (float)w, (float)h }, viewport_size);
  }

  vec2 line_points[4];
  glm_vec2_copy((vec2){ -1.0f, entity_clip[1] }, line_points[0]);
  glm_vec2_copy((vec2){ 1.0f, entity_clip[1] }, line_points[1]);
  glm_vec2_copy((vec2){ entity_clip[0], -1.0f }, line_points[2]);
  glm_vec2_copy((vec2){ entity_clip[0], 1.0f }, line_points[3]);

  viewport_gizmo_draw_line(&line_points[0], 2, viewport_size, LineDrawMode_Dashed, (vec3){ 1.0f, 1.0f, 1.0f });
  viewport_gizmo_draw_line(&line_points[2], 2, viewport_size, LineDrawMode_Dashed, (vec3){ 1.0f, 1.0f, 1.0f });
}