//  SuperTux
//  Copyright (C) 2006 Matthias Braun <matze@braunis.de>
//	Updated by GiBy 2013 for SDL2 <giby_the_kid@yahoo.fr>
//
//  This program is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <http://www.gnu.org/licenses/>.

#include "video/sdl/sdl_renderer.hpp"

#include "util/log.hpp"
#include "video/drawing_request.hpp"
#include "video/sdl/sdl_surface_data.hpp"
#include "video/sdl/sdl_texture.hpp"
#include "video/sdl/sdl_painter.hpp"

#include <iomanip>
#include <iostream>
#include <physfs.h>
#include <sstream>
#include <stdexcept>
#include "SDL2/SDL_video.h"

#include "video/util.hpp"
#include "vita_fb.h"
static SDL_Surface* g_vita_cpu_surf = nullptr;

SDLRenderer::SDLRenderer() :
  m_window(),
  m_renderer(),
  m_viewport(),
  m_desktop_size(960, 544),
  m_scale(0.5f, 0.5f)
{
  log_info << "creating SDLRenderer (960x544 logical -> 480x272 fast surface -> 960x544 VRAM)" << std::endl;

  SCREEN_WIDTH = 960;
  SCREEN_HEIGHT = 544;

  m_viewport.x = 0;
  m_viewport.y = 0;
  m_viewport.w = 480;
  m_viewport.h = 272;

  /* Keep "0" (nearest-neighbor) so 0.5x software blits run fast without CPU bilinear filtering */
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

  vita_fb_init();
  g_vita_cpu_surf = SDL_CreateRGBSurfaceWithFormat(0, 480, 272, 32, SDL_PIXELFORMAT_ABGR8888);
  m_window = nullptr;
  m_renderer = g_vita_cpu_surf ? SDL_CreateSoftwareRenderer(g_vita_cpu_surf) : nullptr;
  int ret = m_renderer ? 0 : -1;

  if(ret != 0) {
    std::stringstream msg;
    msg << "Couldn't set video mode (960x544 -> 480x272): " << SDL_GetError();
    throw std::runtime_error(msg.str());
  }

  g_config->window_size = Size(960, 544);
  g_config->fullscreen_size = Size(960, 544);
  apply_config();
}

SDLRenderer::~SDLRenderer()
{
  SDL_DestroyRenderer(m_renderer);
  if (m_window) SDL_DestroyWindow(m_window);
  if (g_vita_cpu_surf) { SDL_FreeSurface(g_vita_cpu_surf); g_vita_cpu_surf = nullptr; }
  vita_fb_shutdown();
}

void
SDLRenderer::start_draw()
{
  SDL_RenderSetScale(m_renderer, m_scale.x, m_scale.y);
}

void
SDLRenderer::end_draw()
{
}

void
SDLRenderer::draw_surface(const DrawingRequest& request)
{
  SDLPainter::draw_surface(m_renderer, request);
}

void
SDLRenderer::draw_surface_part(const DrawingRequest& request)
{
  SDLPainter::draw_surface_part(m_renderer, request);
}

void
SDLRenderer::draw_gradient(const DrawingRequest& request)
{
  SDLPainter::draw_gradient(m_renderer, request);
}

void
SDLRenderer::draw_filled_rect(const DrawingRequest& request)
{
  SDLPainter::draw_filled_rect(m_renderer, request);
}

void
SDLRenderer::draw_inverse_ellipse(const DrawingRequest& request)
{
  SDLPainter::draw_inverse_ellipse(m_renderer, request);
}

void
SDLRenderer::do_take_screenshot()
{
  int width;
  int height;
  if (SDL_GetRendererOutputSize(m_renderer, &width, &height) != 0)
  {
    log_warning << "SDL_GetRenderOutputSize failed: " << SDL_GetError() << std::endl;
  }
  else
  {
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
    Uint32 rmask = 0xff000000;
    Uint32 gmask = 0x00ff0000;
    Uint32 bmask = 0x0000ff00;
    Uint32 amask = 0x000000ff;
#else
    Uint32 rmask = 0x000000ff;
    Uint32 gmask = 0x0000ff00;
    Uint32 bmask = 0x00ff0000;
    Uint32 amask = 0xff000000;
#endif
    SDL_Surface* surface = SDL_CreateRGBSurface(0, width, height, 32,
                                                rmask, gmask, bmask, amask);
    if (!surface)
    {
      log_warning << "SDL_CreateRGBSurface failed: " << SDL_GetError() << std::endl;
    }
    else
    {
      int ret = SDL_RenderReadPixels(m_renderer, NULL,
                                     SDL_PIXELFORMAT_ABGR8888,
                                     surface->pixels,
                                     surface->pitch);
      if (ret != 0)
      {
        log_warning << "SDL_RenderReadPixels failed: " << SDL_GetError() << std::endl;
      }
      else
      {
        static const std::string writeDir = PHYSFS_getWriteDir();
        static const std::string dirSep = PHYSFS_getDirSeparator();
        static const std::string baseName = "screenshot";
        static const std::string fileExt = ".bmp";
        std::string fullFilename;
        for (int num = 0; num < 1000; num++) {
          std::ostringstream oss;
          oss << baseName;
          oss << std::setw(3) << std::setfill('0') << num;
          oss << fileExt;
          std::string fileName = oss.str();
          fullFilename = writeDir + dirSep + fileName;
          if (!PHYSFS_exists(fileName.c_str())) {
            SDL_SaveBMP(surface, fullFilename.c_str());
            log_info << "Wrote screenshot to \"" << fullFilename << "\"" << std::endl;
            return;
          }
        }
        log_warning << "Did not save screenshot, because all files up to \"" << fullFilename << "\" already existed" << std::endl;
      }
    }
  }
}

void
SDLRenderer::flip()
{
  if (g_vita_cpu_surf) vita_fb_present(static_cast<const uint32_t*>(g_vita_cpu_surf->pixels), g_vita_cpu_surf->w, g_vita_cpu_surf->h); else SDL_RenderPresent(m_renderer);
}

void
SDLRenderer::resize(int w , int h)
{
  g_config->window_size = Size(960, 544);
  apply_config();
}

void
SDLRenderer::apply_video_mode()
{
  if (!m_window) return;
}

void
SDLRenderer::apply_viewport()
{
  /* 960x544 logical camera/UI mapped 0.5x onto the 480x272 physical software surface */
  m_scale.x = 0.5f;
  m_scale.y = 0.5f;
  m_viewport.x = 0;
  m_viewport.y = 0;
  m_viewport.w = 480;
  m_viewport.h = 272;
  SCREEN_WIDTH = 960;
  SCREEN_HEIGHT = 544;

  SDL_RenderSetViewport(m_renderer, &m_viewport);
  SDL_RenderSetScale(m_renderer, m_scale.x, m_scale.y);
}

void
SDLRenderer::apply_config()
{
  apply_video_mode();
  apply_viewport();
}

Vector
SDLRenderer::to_logical(int physical_x, int physical_y)
{
  return Vector(static_cast<float>(physical_x) * SCREEN_WIDTH / 960.0f,
                static_cast<float>(physical_y) * SCREEN_HEIGHT / 544.0f);
}

void
SDLRenderer::set_gamma(float gamma)
{
  if (!m_window) return;
  Uint16 ramp[256];
  SDL_CalculateGammaRamp(gamma, ramp);
  SDL_SetWindowGammaRamp(m_window, ramp, ramp, ramp);
}

/* EOF */

/* EOF */
