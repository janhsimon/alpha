#include "map.h"

#include "model_manager.h"

#include <amp/amp.h>

#include <cglm/vec3.h>

#include <string.h>

static struct AMPMap* map = NULL;

static vec3 player_spawn_position = GLM_VEC3_ZERO_INIT;
static float player_spawn_yaw = -90.0f;

static vec3* enemy_spawn_positions = NULL;
static uint32_t enemy_spawn_position_count = 0;

static vec3* nav_node_positions = NULL;
static uint32_t nav_node_position_count = 0;

bool load_map()
{
  const enum AMPLoadResult result = amp_load("maps/az_arena2.amp", &map);
  if (result != AMPLoadResult_Success)
  {
    return false;
  }

  const uint32_t entity_count = amp_get_entity_count(map);

  // Scan entities to store the last player spawn position and count the enemy spawn and nav node positions
  enemy_spawn_position_count = 0;
  nav_node_position_count = 0;
  for (uint32_t entity_index = 0; entity_index < entity_count; ++entity_index)
  {
    vec3 position;
    amp_string id;
    amp_get_entity(map, entity_index, position, id);

    if (strcmp(id, "az_player_spawn") == 0)
    {
      glm_vec3_copy(position, player_spawn_position);
    }
    else if (strcmp(id, "az_enemy_spawn") == 0)
    {
      ++enemy_spawn_position_count;
      ++nav_node_position_count;
    }
    else if (strcmp(id, "az_nav_node") == 0)
    {
      ++nav_node_position_count;
    }
  }

  // Store the enemy spawn and nav node positions
  {
    enemy_spawn_positions = malloc(sizeof(*enemy_spawn_positions) * enemy_spawn_position_count);
    if (!enemy_spawn_positions)
    {
      return false;
    }

    nav_node_positions = malloc(sizeof(*nav_node_positions) * nav_node_position_count);
    if (!nav_node_positions)
    {
      return false;
    }

    uint32_t enemy_spawn_position_index = 0, nav_node_position_index = 0;
    for (uint32_t entity_index = 0; entity_index < entity_count; ++entity_index)
    {
      vec3 position;
      amp_string id;
      amp_get_entity(map, entity_index, position, id);

      if (strcmp(id, "az_enemy_spawn") == 0)
      {
        glm_vec3_copy(position, enemy_spawn_positions[enemy_spawn_position_index++]);
        glm_vec3_copy(position, nav_node_positions[nav_node_position_index++]);
      }
      else if (strcmp(id, "az_nav_node") == 0)
      {
        glm_vec3_copy(position, nav_node_positions[nav_node_position_index++]);
      }
    }
  }

  return true;
}

void free_map()
{
  free(enemy_spawn_positions);
  free(nav_node_positions);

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
  glm_vec3_copy(player_spawn_position, position);
  *yaw = player_spawn_yaw;
}

void get_current_map_random_enemy_spawn(vec3 position, float* yaw)
{
  const uint32_t picked_index = rand() % enemy_spawn_position_count;
  glm_vec3_copy(enemy_spawn_positions[picked_index], position);

  *yaw = (float)(rand() % 360);
}

uint32_t get_current_map_nav_node_count()
{
  return nav_node_position_count;
}

void get_current_map_nav_node(uint32_t nav_node_index, vec3 position)
{
  glm_vec3_copy(nav_node_positions[nav_node_index], position);
}