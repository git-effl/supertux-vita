//  SuperTux
//  Copyright (C) 2003 Tobias Glaesser <tobi.web@gmx.de>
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


#include <config.h>

#include "supertux/gameconfig.hpp"
#include "supertux/globals.hpp"
#include "video/color.hpp"
#include "video/sdl/sdl_texture.hpp"
#include "video/sdl/sdl_renderer.hpp"
#include "util/log.hpp"
#include "math/random_generator.hpp"

#include <assert.h>
#include <algorithm>
#include <SDL.h>

namespace {

SDL_Surface* vita_scale_surface_nearest(SDL_Surface* src, int dst_w, int dst_h)
{
  if (!src || dst_w <= 0 || dst_h <= 0)
    return nullptr;

  SDL_Surface* dst = SDL_CreateRGBSurfaceWithFormat(0, dst_w, dst_h, 32, SDL_PIXELFORMAT_ABGR8888);
  if (!dst)
    return nullptr;

  const uint32_t* src_pixels = static_cast<const uint32_t*>(src->pixels);
  uint32_t* dst_pixels = static_cast<uint32_t*>(dst->pixels);
  const int src_pitch = src->pitch / 4;
  const int dst_pitch = dst->pitch / 4;

  for (int y = 0; y < dst_h; ++y)
  {
    int sy = (y * src->h) / dst_h;
    const uint32_t* srow = src_pixels + sy * src_pitch;
    uint32_t* drow = dst_pixels + y * dst_pitch;
    for (int x = 0; x < dst_w; ++x)
    {
      int sx = (x * src->w) / dst_w;
      drow[x] = srow[sx];
    }
  }

  return dst;
}

} // namespace

SDLTexture::SDLTexture(SDL_Surface* image) :
  m_texture(),
  m_width(image->w),
  m_height(image->h)
{
  SDL_Renderer* renderer = static_cast<SDLRenderer&>(VideoSystem::current()->get_renderer()).get_sdl_renderer();
  bool has_alpha = (image->format->Amask != 0) || (SDL_HasColorKey(image) == SDL_TRUE);

  SDL_Surface* converted = SDL_ConvertSurfaceFormat(image, SDL_PIXELFORMAT_ABGR8888, 0);
  SDL_Surface* working = converted ? converted : image;

  // Scale down non-tile artwork (>64px) by 0.65x and clamp anything larger than 480x272
  // so title logos, cutscene portraits, and large UI graphics fit comfortably on 480x272.
  const int max_w = 480;
  const int max_h = 272;
  SDL_Surface* scaled = nullptr;

  if (working->w > 64 || working->h > 64)
  {
    float scale = 0.65f;
    if (working->w * scale > max_w)
      scale = static_cast<float>(max_w) / static_cast<float>(working->w);
    if (working->h * scale > max_h)
      scale = std::min(scale, static_cast<float>(max_h) / static_cast<float>(working->h));

    int new_w = std::max(1, static_cast<int>(working->w * scale));
    int new_h = std::max(1, static_cast<int>(working->h * scale));

    if (new_w != working->w || new_h != working->h)
    {
      scaled = vita_scale_surface_nearest(working, new_w, new_h);
      if (scaled)
      {
        m_width = new_w;
        m_height = new_h;
        working = scaled;
      }
    }
  }

  m_texture = SDL_CreateTextureFromSurface(renderer, working);

  if (scaled)
    SDL_FreeSurface(scaled);
  if (converted)
    SDL_FreeSurface(converted);

  if (!m_texture)
  {
    std::ostringstream msg;
    msg << "couldn't create texture: " << SDL_GetError();
    throw std::runtime_error(msg.str());
  }

  SDL_SetTextureBlendMode(m_texture, has_alpha ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
}

SDLTexture::~SDLTexture()
{
  SDL_DestroyTexture(m_texture);
}

/* EOF */
