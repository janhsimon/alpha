#include "grid.h"
#include "gui/gui.h"
#include "input.h"
#include "map/block_renderer.h"
#include "map/entity_renderer.h"
#include "map/map.h"
#include "reader.h"
#include "tool/tool_state.h"
#include "viewport/gizmo.h"
#include "viewport/viewport.h"
#include "writer.h"

#include <glad/gl.h>
#include <glfw/glfw3.h>
#include <nfdx/nfdx.h>

#include <stdio.h>
#include <stdlib.h>

static const char window_title[] = "Alpha Machine";
static int window_width = 1280;
static int window_height = 800;

static struct GLFWwindow* window = NULL;

static struct Viewport* viewports[4] = { NULL, NULL, NULL, NULL };

void file_open_callback()
{
  char* filepath = NULL;
  nfdfilteritem_t filter[1] = { { "Machine projects", "mpr" } };
  nfdresult_t result = NFD_OpenDialog(&filepath, filter, 1, NULL);
  if (result == NFD_CANCEL)
  {
    return;
  }
  else if (result == NFD_ERROR)
  {
    printf("Error: %s\n", NFD_GetError());
    return;
  }

  read_map(filepath);
  NFD_FreePath(filepath);
}

void file_save_callback()
{
  char* filepath = NULL;
  nfdfilteritem_t filter[1] = { { "Machine projects", "mpr" } };
  nfdresult_t result = NFD_SaveDialog(&filepath, filter, 1, NULL, NULL);
  if (result == NFD_CANCEL)
  {
    return;
  }
  else if (result == NFD_ERROR)
  {
    printf("Error: %s\n", NFD_GetError());
    return;
  }

  write_map(filepath);
  NFD_FreePath(filepath);
}

void window_resize_callback(GLFWwindow* window, int width, int height)
{
  window_width = width;
  window_height = height;
}

void framebuffer_resize_callback(GLFWwindow* window, int width, int height)
{
  glViewport(0, 0, width, height);
}

int main(int argc, char* argv[])
{
  // Create window and load OpenGL
  {
    if (!glfwInit())
    {
      printf("Failed to initialize GLFW\n");
      return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    window = glfwCreateWindow(window_width, window_height, window_title, NULL, NULL);
    if (!window)
    {
      printf("Failed to create window");
      glfwTerminate();
      return EXIT_FAILURE;
    }

    glfwSetMouseButtonCallback(window, input_mouse_button_callback);
    glfwSetCursorPosCallback(window, input_mouse_position_callback);
    glfwSetScrollCallback(window, input_mouse_scroll_callback);
    glfwSetKeyCallback(window, input_key_callback);
    glfwSetWindowSizeCallback(window, window_resize_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_resize_callback);

    glfwMakeContextCurrent(window);
    if (gladLoadGL() == 0)
    {
      printf("Failed to load OpenGL\n");
      return EXIT_FAILURE;
    }

    glEnable(GL_DEPTH_TEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDisable(GL_CULL_FACE);
  }

  // Load NFD
  if (NFD_Init() == NFD_ERROR)
  {
    printf("Error: %s\n", NFD_GetError());
    return;
  }

  init_tool_state();

  if (!load_input(window, file_open_callback, file_save_callback))
  {
    printf("Failed to load input system\n");
    return EXIT_FAILURE;
  }

  if (!init_gui(window, file_open_callback, file_save_callback))
  {
    return EXIT_FAILURE;
  }

  if (!generate_grid())
  {
    return EXIT_FAILURE;
  }

  for (uint32_t viewport_index = 0; viewport_index < 4; ++viewport_index)
  {
    if (!make_viewport(&viewports[viewport_index], viewport_index, 0, 0, 64, 64))
    {
      printf("Failed to load viewport\n");
      return EXIT_FAILURE;
    }
  }

  if (!generate_viewport_gizmo())
  {
    printf("Failed to generate viewport gizmo\n");
    return EXIT_FAILURE;
  }

  generate_map();

  if (!generate_block_renderer())
  {
    printf("Failed to generate block renderer\n");
    return EXIT_FAILURE;
  }

  if (!generate_entity_renderer())
  {
    printf("Failed to generate entity renderer\n");
    return EXIT_FAILURE;
  }

  double prev_time = glfwGetTime(); // In seconds

  // Main loop
  while (!glfwWindowShouldClose(window))
  {
    // Update
    {
      // Calculate delta time
      const double now_time = glfwGetTime(); // In seconds
      const float delta_time = (float)(now_time - prev_time);
      prev_time = now_time;

      input_tick_callback(delta_time);

      update_gui(viewports);
    }

    // Render
    {
      for (uint32_t viewport_index = 0; viewport_index < 4; ++viewport_index)
      {
        viewport_render(viewports[viewport_index]);
      }
      glBindFramebuffer(GL_FRAMEBUFFER, 0);

      render_gui();

      glfwSwapBuffers(window);
      glfwPollEvents();

      const int error = glGetError();
      if (error != GL_NO_ERROR)
      {
        printf("OpenGL error code: %d\n", error);
      }
    }
  }

  for (uint32_t viewport_index = 0; viewport_index < 4; ++viewport_index)
  {
    destroy_viewport(viewports[viewport_index]);
  }

  destroy_entity_renderer();
  destroy_block_renderer();
  destroy_map();
  destroy_viewport_gizmo();
  destroy_grid();
  destroy_gui();
  destroy_input();

  NFD_Quit();

  glfwTerminate();
  return EXIT_SUCCESS;
}