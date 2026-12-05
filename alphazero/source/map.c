#include "map.h"

#include "model_manager.h"

#include <amp/amp.h>

#include <cglm/vec3.h>

#include <string.h>

static struct AMPMap* map = NULL;

bool load_map()
{
  const enum AMPLoadResult result = amp_load("maps/arena.amp", &map);
  if (result != AMPLoadResult_Success)
  {
    return false;
  }

  return true;
}

void free_map()
{
  amp_finish_load(map);
  amp_free(map);
}

struct AMPMap* get_map()
{
  return map;
}

uint32_t get_map_collision_triangle_count()
{
  return amp_get_triangle_count(map);
}

void get_map_collision_triangle(uint32_t triangle_index, vec3 v0, vec3 v1, vec3 v2, vec3 n)
{
  amp_get_triangle(map, triangle_index, v0, v1, v2, n);
}

void get_current_map_player_spawn(vec3 position, float* yaw)
{
  // if (current_map == Map_TestLevel)
  {
    glm_vec3_copy((vec3){ -10.0f, 3.0f, 0.0f }, position);
    *yaw = -90.0f;
  }
  // else if (current_map == Map_Sponza)
  //{
  //   glm_vec3_copy((vec3){ 5.0f, 3.0f, 0.0f }, position);
  //   *yaw = 180.0f;
  // }
}

void get_current_map_random_enemy_spawn(vec3 position, float* yaw)
{
  const int rnd = rand() % 14;

  // Left row
  if (rnd >= 0 && rnd <= 5)
  {
    glm_vec3_copy((vec3){ -10.0f + rnd * 4.0f, 0.0f, -5.0f }, position);
    *yaw = 270.0f;
  }
  // Right row
  else if (rnd >= 6 && rnd <= 11)
  {
    glm_vec3_copy((vec3){ -10.0f + (rnd - 6) * 4.0f, 0.0f, 5.0f }, position);
    *yaw = 90.0f;
  }
  // Low end
  else if (rnd == 12)
  {
    glm_vec3_copy((vec3){ 17.0f, 0.0f, -1.0f }, position);
    *yaw = 180.0f;
  }
  // Car end
  else
  {
    glm_vec3_copy((vec3){ -13.4f, 0.0f, 0.0f }, position);
    *yaw = 0.0f;
  }
}

uint32_t get_current_map_nav_node_count()
{
  return 14;
}

void get_current_map_nav_node(uint32_t nav_node_index, vec3 position)
{
  if (nav_node_index >= 0 && nav_node_index <= 5)
  {
    glm_vec3_copy((vec3){ -10.0f + nav_node_index * 4.0f, 0.1f, -5.0f }, position);
  }
  // Right row
  else if (nav_node_index >= 6 && nav_node_index <= 11)
  {
    glm_vec3_copy((vec3){ -10.0f + (nav_node_index - 6) * 4.0f, 0.1f, 5.0f }, position);
  }
  // Low end
  else if (nav_node_index == 12)
  {
    glm_vec3_copy((vec3){ 17.0f, 0.1f, -1.0f }, position);
  }
  // Car end
  else
  {
    glm_vec3_copy((vec3){ -13.4f, 0.1f, 0.0f }, position);
  }
}