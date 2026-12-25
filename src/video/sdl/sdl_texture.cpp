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

#include <config.h>

#include "supertux/gameconfig.hpp"
#include "supertux/globals.hpp"
#include "video/color.hpp"
#include "video/sdl/sdl_texture.hpp"
#include "video/sdl/sdl_renderer.hpp"
#include "util/log.hpp"
#include "math/random_generator.hpp"

#include <assert.h>
#include <SDL.h>

SDLTexture::SDLTexture(SDL_Surface* image) :
  m_texture(),
  m_width(image->w),
  m_height(image->h)
{
  SDL_Renderer* renderer = static_cast<SDLRenderer&>(VideoSystem::current()->get_renderer()).get_sdl_renderer();
  bool has_alpha = (image->format->Amask != 0) || (SDL_HasColorKey(image) == SDL_TRUE);

  SDL_Surface* converted = SDL_ConvertSurfaceFormat(image, SDL_PIXELFORMAT_ABGR8888, 0);
  if (converted)
  {
    m_texture = SDL_CreateTextureFromSurface(renderer, converted);
    SDL_FreeSurface(converted);
  }
  else
  {
    m_texture = SDL_CreateTextureFromSurface(renderer, image);
  }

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
