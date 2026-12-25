//  SuperTux
//  Copyright (C) 2006 Matthias Braun <matze@braunis.de>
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
//
//  MODIFIED BY EFFL

#include <iostream>

#include "video/sdl/sdl_lightmap.hpp"
#include "video/sdl/sdl_surface_data.hpp"
#include "video/sdl/sdl_texture.hpp"
#include "video/sdl/sdl_renderer.hpp"
#include "video/sdl/sdl_painter.hpp"

namespace {
  Uint8 s_amb_r = 255;
  Uint8 s_amb_g = 255;
  Uint8 s_amb_b = 255;
  bool s_has_light_items = false;
}

SDLLightmap::SDLLightmap() :
  m_renderer(static_cast<SDLRenderer&>(VideoSystem::current()->get_renderer()).get_sdl_renderer()),
  m_texture(),
  m_width(SCREEN_WIDTH),
  m_height(SCREEN_HEIGHT),
  m_LIGHTMAP_DIV(8)
{
  m_texture = SDL_CreateTexture(m_renderer,
                                SDL_PIXELFORMAT_ABGR8888,
                                SDL_TEXTUREACCESS_TARGET,
                                m_width / m_LIGHTMAP_DIV,
                                m_height / m_LIGHTMAP_DIV);
  if (!m_texture)
  {
    std::stringstream msg;
    msg << "Couldn't create lightmap texture: " << SDL_GetError();
    throw std::runtime_error(msg.str());
  }
}

SDLLightmap::~SDLLightmap()
{
  SDL_DestroyTexture(m_texture);
}

void
SDLLightmap::start_draw(const Color &ambient_color)
{
  s_amb_r = static_cast<Uint8>(ambient_color.red * 255.0f);
  s_amb_g = static_cast<Uint8>(ambient_color.green * 255.0f);
  s_amb_b = static_cast<Uint8>(ambient_color.blue * 255.0f);
  s_has_light_items = false;

  if (s_amb_r >= 250 && s_amb_g >= 250 && s_amb_b >= 250)
  {
    return;
  }

  SDL_SetRenderTarget(m_renderer, m_texture);
  SDL_SetRenderDrawColor(m_renderer, s_amb_r, s_amb_g, s_amb_b, 255);
  SDL_RenderClear(m_renderer);
  SDL_RenderSetScale(m_renderer, 1.0f / m_LIGHTMAP_DIV, 1.0f / m_LIGHTMAP_DIV);
}

void
SDLLightmap::end_draw()
{
  if (s_amb_r >= 250 && s_amb_g >= 250 && s_amb_b >= 250 && !s_has_light_items)
  {
    return;
  }
  SDL_RenderSetScale(m_renderer, 1.0f, 1.0f);
  SDL_SetRenderTarget(m_renderer, NULL);
}

void
SDLLightmap::do_draw()
{
  /* Skip expensive full-screen CPU multiply pass in normal daylight */
  if (s_amb_r >= 250 && s_amb_g >= 250 && s_amb_b >= 250 && !s_has_light_items)
  {
    return;
  }

  SDL_SetTextureBlendMode(m_texture, SDL_BLENDMODE_MOD);
  SDL_Rect dst_rect = { 0, 0, m_width, m_height };
  SDL_RenderCopy(m_renderer, m_texture, NULL, &dst_rect);
}

void
SDLLightmap::draw_surface(const DrawingRequest& request)
{
  s_has_light_items = true;
  SDLPainter::draw_surface(m_renderer, request);
}

void
SDLLightmap::draw_surface_part(const DrawingRequest& request)
{
  s_has_light_items = true;
  SDLPainter::draw_surface_part(m_renderer, request);
}

void
SDLLightmap::draw_gradient(const DrawingRequest& request)
{
  s_has_light_items = true;
  SDLPainter::draw_gradient(m_renderer, request);
}

void
SDLLightmap::draw_filled_rect(const DrawingRequest& request)
{
  s_has_light_items = true;
  SDLPainter::draw_filled_rect(m_renderer, request);
}

void
SDLLightmap::draw_inverse_ellipse(const DrawingRequest& request)
{
  s_has_light_items = true;
  SDLPainter::draw_inverse_ellipse(m_renderer, request);
}

void
SDLLightmap::get_light(const DrawingRequest& request) const
{
  const GetLightRequest* getlightrequest = static_cast<const GetLightRequest*>(request.request_data);
  if (s_amb_r >= 250 && s_amb_g >= 250 && s_amb_b >= 250 && !s_has_light_items)
  {
    *(getlightrequest->color_ptr) = Color(1.0f, 1.0f, 1.0f);
    return;
  }

  SDL_Rect rect = {
    static_cast<int>(request.pos.x / m_LIGHTMAP_DIV),
    static_cast<int>((m_height - request.pos.y) / m_LIGHTMAP_DIV),
    1, 1
  };

  SDL_SetRenderTarget(m_renderer, m_texture);
  Uint8 pixel[4] = { 255, 255, 255, 255 };
  SDL_RenderReadPixels(m_renderer, &rect, SDL_PIXELFORMAT_ABGR8888, pixel, 4);
  SDL_SetRenderTarget(m_renderer, 0);

  *(getlightrequest->color_ptr) = Color(pixel[0] / 255.0f,
                                        pixel[1] / 255.0f,
                                        pixel[2] / 255.0f);
}

/* EOF */
