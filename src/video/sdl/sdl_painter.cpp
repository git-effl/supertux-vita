//  SuperTux
//  Copyright (C) 2014 Ingo Ruhnke <grumbel@gmail.com>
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

#include "video/sdl/sdl_painter.hpp"
#include "video/glutil.hpp"

#ifndef GL_ZERO
#define GL_ZERO 0
#endif
#ifndef GL_DST_COLOR
#define GL_DST_COLOR 0x0306
#endif

#include "SDL.h"
#include "util/log.hpp"
#include "video/drawing_request.hpp"
#include "video/sdl/sdl_texture.hpp"
#include <cmath>
#include <algorithm>
#include <vector>

namespace {
SDL_BlendMode blend2sdl(const Blend& blend)
{
  if (blend.sfactor == GL_ONE && blend.dfactor == GL_ZERO)
    return SDL_BLENDMODE_NONE;
  else if (blend.sfactor == GL_SRC_ALPHA && blend.dfactor == GL_ONE_MINUS_SRC_ALPHA)
    return SDL_BLENDMODE_BLEND;
  else if (blend.sfactor == GL_SRC_ALPHA && blend.dfactor == GL_ONE)
    return SDL_BLENDMODE_ADD;
  else if (blend.sfactor == GL_DST_COLOR && blend.dfactor == GL_ZERO)
    return SDL_BLENDMODE_MOD;
  else
    return SDL_BLENDMODE_BLEND;
}
}

void SDLPainter::draw_surface(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const Surface* surface = ((const SurfaceRequest*)request.request_data)->surface;
  SDLTexture* sdltexture = (SDLTexture*)surface->get_texture().get();
  SDL_Texture* tex = sdltexture->get_texture();

  SDL_Rect dst_rect = {
    (int)request.pos.x,
    (int)request.pos.y,
    (int)sdltexture->get_image_width(),
    (int)sdltexture->get_image_height()
  };

  SDL_SetTextureColorMod(tex, (Uint8)(request.color.red * 255), (Uint8)(request.color.green * 255), (Uint8)(request.color.blue * 255));
  SDL_SetTextureAlphaMod(tex, (Uint8)(request.color.alpha * request.alpha * 255));
  SDL_SetTextureBlendMode(tex, blend2sdl(request.blend));

  int flip = SDL_FLIP_NONE;
  if (surface->get_flipx() || (request.drawing_effect & HORIZONTAL_FLIP))
    flip |= SDL_FLIP_HORIZONTAL;
  if (request.drawing_effect & VERTICAL_FLIP)
    flip |= SDL_FLIP_VERTICAL;

  if (flip == SDL_FLIP_NONE && fabsf(request.angle) < 0.01f)
    SDL_RenderCopy(renderer, tex, NULL, &dst_rect);
  else
    SDL_RenderCopyEx(renderer, tex, NULL, &dst_rect, request.angle, NULL, (SDL_RendererFlip)flip);
}

void SDLPainter::draw_surface_part(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const SurfacePartRequest* req = (const SurfacePartRequest*)request.request_data;
  SDLTexture* sdltexture = (SDLTexture*)req->surface->get_texture().get();
  SDL_Texture* tex = sdltexture->get_texture();

  SDL_Rect src_rect = {
    (int)req->srcrect.p1.x,
    (int)req->srcrect.p1.y,
    (int)req->srcrect.get_width(),
    (int)req->srcrect.get_height()
  };

  SDL_Rect dst_rect = {
    (int)request.pos.x,
    (int)request.pos.y,
    (int)req->dstsize.width,
    (int)req->dstsize.height
  };

  SDL_SetTextureColorMod(tex, (Uint8)(request.color.red * 255), (Uint8)(request.color.green * 255), (Uint8)(request.color.blue * 255));
  SDL_SetTextureAlphaMod(tex, (Uint8)(request.color.alpha * request.alpha * 255));
  SDL_SetTextureBlendMode(tex, blend2sdl(request.blend));

  int flip = SDL_FLIP_NONE;
  if (req->surface->get_flipx() || (request.drawing_effect & HORIZONTAL_FLIP))
    flip |= SDL_FLIP_HORIZONTAL;
  if (request.drawing_effect & VERTICAL_FLIP)
    flip |= SDL_FLIP_VERTICAL;

  if (flip == SDL_FLIP_NONE && fabsf(request.angle) < 0.01f)
    SDL_RenderCopy(renderer, tex, &src_rect, &dst_rect);
  else
    SDL_RenderCopyEx(renderer, tex, &src_rect, &dst_rect, request.angle, NULL, (SDL_RendererFlip)flip);
}

void SDLPainter::draw_gradient(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const GradientRequest* grad = (const GradientRequest*)request.request_data;
  const Color& top = grad->top;
  const Color& bottom = grad->bottom;
  const Rectf& region = grad->region;

  int n = (int)(std::max(std::max(fabsf(top.red - bottom.red), fabsf(top.green - bottom.green)),
                         std::max(fabsf(top.blue - bottom.blue), fabsf(top.alpha - bottom.alpha))) * 255);
  if (n < 1) n = 1;
  if (n > 32) n = 32;

  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  for (int i = 0; i < n; ++i)
  {
    SDL_Rect rect;
    if (grad->direction == VERTICAL || grad->direction == VERTICAL_SECTOR)
    {
      rect.x = (int)region.p1.x;
      rect.y = (int)(region.p2.y * i / n);
      rect.w = (int)region.p2.x;
      rect.h = (int)(region.p2.y * (i + 1) / n) - rect.y;
    }
    else
    {
      rect.x = (int)(region.p2.x * i / n);
      rect.y = (int)region.p1.y;
      rect.w = (int)(region.p2.x * (i + 1) / n) - rect.x;
      rect.h = (int)region.p2.y;
    }

    float p = (float)(i + 1) / (float)n;
    float bp = (grad->direction == HORIZONTAL_SECTOR || grad->direction == VERTICAL_SECTOR) ? (-region.p1.x / region.p2.x) : 0.0f;
    Uint8 r = (Uint8)(((1.0f - bp - p) * top.red + (p + bp) * bottom.red) * 255);
    Uint8 g = (Uint8)(((1.0f - bp - p) * top.green + (p + bp) * bottom.green) * 255);
    Uint8 b = (Uint8)(((1.0f - bp - p) * top.blue + (p + bp) * bottom.blue) * 255);
    Uint8 a = (Uint8)(((1.0f - bp - p) * top.alpha + (p + bp) * bottom.alpha) * 255);

    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    SDL_RenderFillRect(renderer, &rect);
  }
}

void SDLPainter::draw_filled_rect(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const FillRectRequest* req = (const FillRectRequest*)request.request_data;
  SDL_Rect rect = { (int)request.pos.x, (int)request.pos.y, (int)req->size.x, (int)req->size.y };
  Uint8 r = (Uint8)(req->color.red * 255);
  Uint8 g = (Uint8)(req->color.green * 255);
  Uint8 b = (Uint8)(req->color.blue * 255);
  Uint8 a = (Uint8)(req->color.alpha * 255);
  int radius = std::min(std::min(rect.h / 2, rect.w / 2), (int)req->radius);

  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);

  if (radius > 0)
  {
    std::vector<SDL_Rect> rects;
    rects.reserve(2 * radius + 1);
    for (int i = 0; i < radius; ++i)
    {
      float p = ((float)i + 0.5f) / (float)radius;
      int xoff = radius - (int)(sqrtf(1.0f - p * p) * radius);
      SDL_Rect t1 = { rect.x + xoff, rect.y + (radius - i), rect.w - 2 * xoff, 1 };
      rects.push_back(t1);
      SDL_Rect t2 = { rect.x + xoff, rect.y + rect.h - radius + i, rect.w - 2 * xoff, 1 };
      if (t2.y != t1.y) rects.push_back(t2);
    }
    if (2 * radius < rect.h)
      rects.push_back({ rect.x, rect.y + radius + 1, rect.w, rect.h - 2 * radius - 1 });
    SDL_RenderFillRects(renderer, rects.data(), rects.size());
  }
  else if (rect.w != 0 && rect.h != 0)
  {
    SDL_RenderFillRect(renderer, &rect);
  }
}

void SDLPainter::draw_inverse_ellipse(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const InverseEllipseRequest* ellipse = (const InverseEllipseRequest*)request.request_data;
  float x = request.pos.x, w = ellipse->size.x, h = ellipse->size.y;
  int top = (int)(request.pos.y - (h / 2));

  const int max_slices = 256;
  SDL_Rect rects[2 * max_slices + 2];
  int slices = std::min((int)h, max_slices);
  for (int i = 0; i < slices; ++i)
  {
    float p = (((float)i + 0.5f) / (float)slices) * 2.0f - 1.0f;
    int xoff = (int)(sqrtf(1.0f - p * p) * w / 2);
    rects[2 * i] = { 0, top + (int)(i * h / slices), (int)(x - xoff), (int)((i + 1) * h / slices) - (int)(i * h / slices) };
    rects[2 * i + 1] = { (int)(x + xoff), rects[2 * i].y, SCREEN_WIDTH - (int)(x + xoff), rects[2 * i].h };
  }
  rects[2 * slices] = { 0, 0, SCREEN_WIDTH, top };
  rects[2 * slices + 1] = { 0, (int)(top + h), SCREEN_WIDTH, (int)(SCREEN_HEIGHT - (top + h)) };

  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  SDL_SetRenderDrawColor(renderer, (Uint8)(ellipse->color.red * 255), (Uint8)(ellipse->color.green * 255), (Uint8)(ellipse->color.blue * 255), (Uint8)(ellipse->color.alpha * 255));
  SDL_RenderFillRects(renderer, rects, 2 * slices + 2);
}
/* EOF */
