#include "map.h"

#include "map_data.h"

#include <util/util.h>

static struct Map map;

void generate_map()
{
  map.elements = util_make_vector(sizeof(struct Element), 1000);
  map.block_vertices = util_make_vector(sizeof(struct BlockVertices), 1000);
  map.entity_vertices = util_make_vector(sizeof(vec3), 1000);
}

void destroy_map()
{
  util_destroy_vector(map.elements);
  util_destroy_vector(map.block_vertices);
  util_destroy_vector(map.entity_vertices);
}

struct Map* get_current_map()
{
  return &map;
}