#include "entity_renderer.h"

#include "map.h"
#include "map_element.h"
#include "map_entity.h"
#include "map_select.h"

#include <util/util.h>

#include <cglm/vec3.h>

#include <glad/gl.h>

static GLuint vertex_array, vertex_buffer;
static GLuint wireframe_shader_program, lit_shader_program;

static struct
{
  GLint viewproj, color;
} wireframe_uniforms;

static struct
{
  GLint viewproj, color;
} lit_uniforms;

bool generate_entity_renderer()
{
  // Generate map vertex array
  {
    glGenVertexArrays(1, &vertex_array);
    glBindVertexArray(vertex_array);

    // Generate and fill a vertex buffer
    {
      glGenBuffers(1, &vertex_buffer);
      glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
    }

    // Apply the vertex definition
    {
      // Position
      glEnableVertexAttribArray(0);
      glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)(sizeof(float) * 0));
    }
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

    if (!util_generate_shader_program(vertex_shader, fragment_shader, NULL, &wireframe_shader_program))
    {
      return false;
    }

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    glUseProgram(wireframe_shader_program);

    // Retrieve uniform locations
    wireframe_uniforms.viewproj = util_get_uniform_location(wireframe_shader_program, "viewproj");
    wireframe_uniforms.color = util_get_uniform_location(wireframe_shader_program, "color");
  }

  return true;
}

void destroy_entity_renderer()
{
  glDeleteProgram(wireframe_shader_program);
  glDeleteBuffers(1, &vertex_buffer);
  glDeleteVertexArrays(1, &vertex_array);
}

static void draw_entities_wireframe(struct Camera* camera, vec2 viewport_size, const mat4 viewproj_matrix)
{
  glUseProgram(wireframe_shader_program);

  glUniformMatrix4fv(wireframe_uniforms.viewproj, 1, GL_FALSE, (float*)viewproj_matrix);

  const uint32_t element_count = map_get_element_count();
  for (uint32_t element_index = 0; element_index < element_count; ++element_index)
  {
    if (!map_is_element_entity(element_index))
    {
      continue;
    }

    vec3 color;
    if (map_is_element_selected(element_index))
    {
      glm_vec3_copy((vec3){ 1.0f, 0.0f, 0.0f }, color);
    }
    else
    {
      glm_vec3_copy((vec3){ 1.0f, 1.0f, 1.0f }, color);
    }

    glUniform3fv(wireframe_uniforms.color, 1, (float*)color);

    glPointSize(10.0f);
    glDrawArrays(GL_POINTS, map_get_element_vertices_index(element_index), 1);
  }
}

void draw_map_entities(struct Camera* camera,
                       vec2 viewport_size,
                       const mat4 viewproj_matrix,
                       enum DrawMapEntitiesMode mode)
{
  const uint32_t entity_count = map_get_entity_count();
  if (entity_count <= 0)
  {
    return;
  }

  glBindVertexArray(vertex_array);
  glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vec3) * entity_count, map_get_raw_entity_vertex_data(), GL_DYNAMIC_DRAW);

  // if (mode == DrawMapMode_Wireframe)
  {
    draw_entities_wireframe(camera, viewport_size, viewproj_matrix);
  }
}