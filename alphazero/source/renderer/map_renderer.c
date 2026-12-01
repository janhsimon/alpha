#include "map_renderer.h"

#include <amp/amp.h>
#include <util/util.h>

#include <glad/gl.h>

#include <stdint.h>
#include <stdlib.h>

static GLuint vertex_array;
static GLuint vertex_buffer, index_buffer;

static uint32_t total_vertex_count = 0, total_index_count = 0;

static GLuint placeholder_material[3];

void load_map_renderer(const struct AMPMap* map)
{
  total_vertex_count = amp_get_vertex_count(map);
  total_index_count = amp_get_index_count(map);

  glGenVertexArrays(1, &vertex_array);
  glBindVertexArray(vertex_array);

  glGenBuffers(1, &vertex_buffer);
  glGenBuffers(1, &index_buffer);

  glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer);

  glBufferData(GL_ARRAY_BUFFER, total_vertex_count * AMP_VERTEX_SIZE, amp_get_vertex_buffer(map), GL_STATIC_DRAW);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, total_index_count * AMP_INDEX_SIZE, amp_get_index_buffer(map), GL_STATIC_DRAW);

  // Apply the vertex definition
  {
    // Position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, AMP_VERTEX_SIZE, (void*)(0 * 4));

    // Normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, AMP_VERTEX_SIZE, (void*)(3 * 4));

    // Tangent
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, AMP_VERTEX_SIZE, (void*)(6 * 4));

    // Bitangent
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, AMP_VERTEX_SIZE, (void*)(9 * 4));

    // UV
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 2, GL_FLOAT, GL_FALSE, AMP_VERTEX_SIZE, (void*)(12 * 4));
  }

  if (!util_load_texture("textures/placeholder_bc.png", UtilTextureWrapMode_Repeat, &placeholder_material[0]))
  {
    return;
  }

  if (!util_load_texture("textures/placeholder_n.png", UtilTextureWrapMode_Repeat, &placeholder_material[1]))
  {
    return;
  }

  if (!util_load_texture("textures/placeholder_pbr.png", UtilTextureWrapMode_Repeat, &placeholder_material[2]))
  {
    return;
  }
}

void free_map_renderer()
{
  util_free_texture(placeholder_material[0]);
  util_free_texture(placeholder_material[1]);
  util_free_texture(placeholder_material[2]);

  glDeleteBuffers(1, &vertex_buffer);
  glDeleteBuffers(1, &index_buffer);

  glDeleteVertexArrays(1, &vertex_array);
}

void render_map()
{
  glBindVertexArray(vertex_array);

  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, placeholder_material[0]);

  glActiveTexture(GL_TEXTURE2);
  glBindTexture(GL_TEXTURE_2D, placeholder_material[1]);

  glActiveTexture(GL_TEXTURE3);
  glBindTexture(GL_TEXTURE_2D, placeholder_material[2]);

  glDrawElements(GL_TRIANGLES, total_index_count, GL_UNSIGNED_INT, NULL);
}