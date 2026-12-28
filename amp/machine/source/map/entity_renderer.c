#include "entity_renderer.h"

#include "entity_render_data.h"

#include <util/util.h>

#include <cglm/vec3.h>
#include <cglm/vec4.h>

#include <glad/gl.h>

static GLuint vertex_array;
static GLuint vertex_buffers[2]; // 0: shape data, 1: instance data
static GLuint shader_program, texture;

// Vertex layout: x/y, u/v
static const vec4 vertices[] = { { -1.0f, -1.0f, 0.0f, 1.0f },
                                 { -1.0f, +1.0f, 0.0f, 0.0f },
                                 { +1.0f, -1.0f, 1.0f, 1.0f },
                                 { +1.0f, +1.0f, 1.0f, 0.0f } };

static struct
{
  GLint view, proj;
} uniforms;

bool generate_entity_renderer()
{
  // Generate map vertex array
  {
    glGenVertexArrays(1, &vertex_array);
    glBindVertexArray(vertex_array);

    // Generate both vertex buffers
    glGenBuffers(2, vertex_buffers);

    // Fill a vertex buffer for the entity shape and apply the appropriate vertex definition
    {
      glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[0]);
      glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

      // Position
      glEnableVertexAttribArray(0);
      glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(vec4), (void*)(sizeof(float) * 0));

      // UV
      glEnableVertexAttribArray(1);
      glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(vec4), (void*)(sizeof(float) * 2));
    }

    // Bind a vertex buffer for the instance data and apply the appropriate vertex definition
    {
      glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[1]);

      // Position
      glEnableVertexAttribArray(2);
      glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(vec3) * 2, (void*)(sizeof(float) * 0));

      // Texture tint
      glEnableVertexAttribArray(3);
      glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(vec3) * 2, (void*)(sizeof(float) * 3));
    }

    // Set up instanced rendering
    glVertexAttribDivisor(2, 1);
    glVertexAttribDivisor(3, 1);
  }

  // Generate shader program
  {
    GLuint vertex_shader, fragment_shader;
    if (!util_load_shader("shaders/entity.vert.glsl", GL_VERTEX_SHADER, &vertex_shader))
    {
      return false;
    }

    if (!util_load_shader("shaders/entity_wireframe.frag.glsl", GL_FRAGMENT_SHADER, &fragment_shader))
    {
      return false;
    }

    if (!util_generate_shader_program(vertex_shader, fragment_shader, NULL, &shader_program))
    {
      return false;
    }

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    glUseProgram(shader_program);

    // Retrieve uniform locations
    uniforms.view = util_get_uniform_location(shader_program, "view");
    uniforms.proj = util_get_uniform_location(shader_program, "proj");

    // Set constant uniforms
    glUniform2f(util_get_uniform_location(shader_program, "billboard_size"), 1.0f, 1.0f);
    glUniform1i(util_get_uniform_location(shader_program, "tex"), 0);
  }

  // Load a texture
  if (!util_load_texture("textures/entities.png", UtilTextureWrapMode_ClampToEdge, &texture))
  {
    return false;
  }

  return true;
}

void destroy_entity_renderer()
{
  util_free_texture(texture);

  glDeleteProgram(shader_program);
  glDeleteBuffers(2, vertex_buffers);
  glDeleteVertexArrays(1, &vertex_array);
}

static void draw_entities_wireframe(const mat4 view_matrix, const mat4 proj_matrix, uint32_t entity_count)
{
  glUseProgram(shader_program);
  glUniformMatrix4fv(uniforms.view, 1, GL_FALSE, (float*)view_matrix);
  glUniformMatrix4fv(uniforms.proj, 1, GL_FALSE, (float*)proj_matrix);

  glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, entity_count);
}

void draw_map_entities(const mat4 view_matrix, const mat4 proj_matrix, enum DrawMapEntitiesMode mode)
{
  const uint32_t entity_count = entity_render_data_get_entity_count();
  if (entity_count <= 0)
  {
    return;
  }

  glEnable(GL_BLEND);

  glBindVertexArray(vertex_array);

  // Update instance data in the appropriate vertex buffer
  glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[1]);
  glBufferData(GL_ARRAY_BUFFER, entity_render_data_get_size(), entity_render_data_get_raw(), GL_STREAM_DRAW);

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture);

  // if (mode == DrawMapMode_Wireframe)
  {
    draw_entities_wireframe(view_matrix, proj_matrix, entity_count);
  }

  glDisable(GL_BLEND);
}