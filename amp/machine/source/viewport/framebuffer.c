#include "framebuffer.h"

#include <glad/gl.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define MSAA_SAMPLE_COUNT 4

struct ViewportFramebuffer
{
  struct
  {
    GLuint framebuffer, color_attachment, depth_attachment;
  } msaa_pass;

  struct
  {
    GLuint framebuffer, color_attachment;
  } resolve_pass;

  uint32_t width, height;
};

static void resize_texture(struct ViewportFramebuffer* framebuffer, uint32_t width, uint32_t height)
{
  framebuffer->width = width;
  framebuffer->height = height;

  // MSAA pass
  {
    // Color attachment
    glBindRenderbuffer(GL_RENDERBUFFER, framebuffer->msaa_pass.color_attachment);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, MSAA_SAMPLE_COUNT, GL_RGBA8, width, height);

    // Depth attachment
    glBindRenderbuffer(GL_RENDERBUFFER, framebuffer->msaa_pass.depth_attachment);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, MSAA_SAMPLE_COUNT, GL_DEPTH_COMPONENT24, width, height);
  }

  // Resolve pass
  {
    glBindTexture(GL_TEXTURE_2D, framebuffer->resolve_pass.color_attachment);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  }
}

bool make_viewport_framebuffer(struct ViewportFramebuffer** framebuffer, uint32_t width, uint32_t height)
{
  *framebuffer = malloc(sizeof(struct ViewportFramebuffer));
  if (!(*framebuffer))
  {
    return false;
  }

  // MSAA pass
  glGenFramebuffers(1, &(*framebuffer)->msaa_pass.framebuffer);
  glGenRenderbuffers(1, &(*framebuffer)->msaa_pass.color_attachment); // Color attachment
  glGenRenderbuffers(1, &(*framebuffer)->msaa_pass.depth_attachment); // Depth texture

  // Resolve pass
  {
    glGenFramebuffers(1, &(*framebuffer)->resolve_pass.framebuffer);

    // Color attachment
    glGenTextures(1, &(*framebuffer)->resolve_pass.color_attachment);
    glBindTexture(GL_TEXTURE_2D, (*framebuffer)->resolve_pass.color_attachment);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  }

  // Allocate textures with the correct initial resolution
  resize_texture((*framebuffer), width, height);

  // Bind attachments to framebuffer in MSAA pass
  {
    glBindFramebuffer(GL_FRAMEBUFFER, (*framebuffer)->msaa_pass.framebuffer);

    // Color attachment
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER,
                              (*framebuffer)->msaa_pass.color_attachment);

    // Depth attachment
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
                              (*framebuffer)->msaa_pass.depth_attachment);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
      return false;
    }
  }

  // Bind attachments to framebuffer in resolve pass
  {
    glBindFramebuffer(GL_FRAMEBUFFER, (*framebuffer)->resolve_pass.framebuffer);

    // Color attachment
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           (*framebuffer)->resolve_pass.color_attachment, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
      return false;
    }
  }

  return true;
}

void destroy_viewport_framebuffer(struct ViewportFramebuffer* framebuffer)
{
  // MSAA pass
  glDeleteRenderbuffers(1, &framebuffer->msaa_pass.color_attachment);
  glDeleteRenderbuffers(1, &framebuffer->msaa_pass.depth_attachment);
  glDeleteFramebuffers(1, &framebuffer->msaa_pass.framebuffer);

  // Resolve pass
  glDeleteTextures(1, &framebuffer->resolve_pass.color_attachment);
  glDeleteFramebuffers(1, &framebuffer->resolve_pass.framebuffer);
}

void viewport_framebuffer_start_rendering(struct ViewportFramebuffer* framebuffer)
{
  glViewport(0, 0, framebuffer->width, framebuffer->height);
  glBindFramebuffer(GL_FRAMEBUFFER, framebuffer->msaa_pass.framebuffer);
}

void viewport_framebuffer_finish_rendering(struct ViewportFramebuffer* framebuffer)
{
  glBindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer->msaa_pass.framebuffer);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebuffer->resolve_pass.framebuffer);

  glBlitFramebuffer(0, 0, framebuffer->width, framebuffer->height, 0, 0, framebuffer->width, framebuffer->height,
                    GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void viewport_framebuffer_on_resize(struct ViewportFramebuffer* framebuffer, uint32_t width, uint32_t height)
{
  if (width != framebuffer->width || height != framebuffer->height)
  {
    resize_texture(framebuffer, width, height);
  }
}

uint32_t viewport_framebuffer_get_texture(const struct ViewportFramebuffer* framebuffer)
{
  return framebuffer->resolve_pass.color_attachment;
}