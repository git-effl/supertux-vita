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

#ifndef GL_ZERO
#define GL_ZERO 0
#define GL_ONE 1
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_DST_COLOR 0x0306
#endif

#include "video/sdl/sdl_painter.hpp"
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
} // namespace

void
SDLPainter::draw_surface(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const Surface* surface = static_cast<const SurfaceRequest*>(request.request_data)->surface;
  std::shared_ptr<SDLTexture> sdltexture = std::dynamic_pointer_cast<SDLTexture>(surface->get_texture());

  SDL_Rect dst_rect;
  dst_rect.x = static_cast<int>(request.pos.x);
  dst_rect.y = static_cast<int>(request.pos.y);
  dst_rect.w = sdltexture->get_image_width();
  dst_rect.h = sdltexture->get_image_height();

  Uint8 r = static_cast<Uint8>(request.color.red * 255);
  Uint8 g = static_cast<Uint8>(request.color.green * 255);
  Uint8 b = static_cast<Uint8>(request.color.blue * 255);
  Uint8 a = static_cast<Uint8>(request.color.alpha * request.alpha * 255);
  SDL_SetTextureColorMod(sdltexture->get_texture(), r, g, b);
  SDL_SetTextureAlphaMod(sdltexture->get_texture(), a);
  SDL_SetTextureBlendMode(sdltexture->get_texture(), blend2sdl(request.blend));

  SDL_RendererFlip flip = SDL_FLIP_NONE;
  if (surface->get_flipx() || request.drawing_effect & HORIZONTAL_FLIP)
    flip = static_cast<SDL_RendererFlip>(flip | SDL_FLIP_HORIZONTAL);
  if (request.drawing_effect & VERTICAL_FLIP)
    flip = static_cast<SDL_RendererFlip>(flip | SDL_FLIP_VERTICAL);

  if (flip == SDL_FLIP_NONE && fabsf(request.angle) < 0.01f)
    SDL_RenderCopy(renderer, sdltexture->get_texture(), NULL, &dst_rect);
  else
    SDL_RenderCopyEx(renderer, sdltexture->get_texture(), NULL, &dst_rect, request.angle, NULL, flip);
}

void
SDLPainter::draw_surface_part(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const SurfacePartRequest* surface = static_cast<const SurfacePartRequest*>(request.request_data);
  const SurfacePartRequest* surfacepartrequest = static_cast<SurfacePartRequest*>(request.request_data);
  std::shared_ptr<SDLTexture> sdltexture = std::dynamic_pointer_cast<SDLTexture>(surface->surface->get_texture());

  SDL_Rect src_rect;
  src_rect.x = static_cast<int>(surfacepartrequest->srcrect.p1.x);
  src_rect.y = static_cast<int>(surfacepartrequest->srcrect.p1.y);
  src_rect.w = static_cast<int>(surfacepartrequest->srcrect.get_width());
  src_rect.h = static_cast<int>(surfacepartrequest->srcrect.get_height());

  SDL_Rect dst_rect;
  dst_rect.x = static_cast<int>(request.pos.x);
  dst_rect.y = static_cast<int>(request.pos.y);
  dst_rect.w = static_cast<int>(surfacepartrequest->dstsize.width);
  dst_rect.h = static_cast<int>(surfacepartrequest->dstsize.height);

  Uint8 r = static_cast<Uint8>(request.color.red * 255);
  Uint8 g = static_cast<Uint8>(request.color.green * 255);
  Uint8 b = static_cast<Uint8>(request.color.blue * 255);
  Uint8 a = static_cast<Uint8>(request.color.alpha * request.alpha * 255);
  SDL_SetTextureColorMod(sdltexture->get_texture(), r, g, b);
  SDL_SetTextureAlphaMod(sdltexture->get_texture(), a);
  SDL_SetTextureBlendMode(sdltexture->get_texture(), blend2sdl(request.blend));

  SDL_RendererFlip flip = SDL_FLIP_NONE;
  if (surface->surface->get_flipx() || request.drawing_effect & HORIZONTAL_FLIP)
    flip = static_cast<SDL_RendererFlip>(flip | SDL_FLIP_HORIZONTAL);
  if (request.drawing_effect & VERTICAL_FLIP)
    flip = static_cast<SDL_RendererFlip>(flip | SDL_FLIP_VERTICAL);

  if (flip == SDL_FLIP_NONE && fabsf(request.angle) < 0.01f)
    SDL_RenderCopy(renderer, sdltexture->get_texture(), &src_rect, &dst_rect);
  else
    SDL_RenderCopyEx(renderer, sdltexture->get_texture(), &src_rect, &dst_rect, request.angle, NULL, flip);
}

void
SDLPainter::draw_gradient(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const GradientRequest* gradientrequest = static_cast<GradientRequest*>(request.request_data);
  const Color& top = gradientrequest->top;
  const Color& bottom = gradientrequest->bottom;
  const GradientDirection& direction = gradientrequest->direction;
  const Rectf& region = gradientrequest->region;

  int n = static_cast<int>(std::max(std::max(fabsf(top.red - bottom.red), fabsf(top.green - bottom.green)),
                                    std::max(fabsf(top.blue - bottom.blue), fabsf(top.alpha - bottom.alpha))) * 255);
  n = std::max(n, 1);
  if (n > 32) n = 32;

  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  for(int i = 0; i < n; ++i)
  {
    SDL_Rect rect;
    if(direction == VERTICAL || direction == VERTICAL_SECTOR)
    {
      rect.x = static_cast<int>(region.p1.x);
      rect.y = static_cast<int>(region.p2.y * i / n);
      rect.w = static_cast<int>(region.p2.x);
      rect.h = static_cast<int>(region.p2.y * (i+1) / n) - rect.y;
    }
    else
    {
      rect.x = static_cast<int>(region.p2.x * i / n);
      rect.y = static_cast<int>(region.p1.y);
      rect.w = static_cast<int>(region.p2.x * (i+1) / n) - rect.x;
      rect.h = static_cast<int>(region.p2.y);
    }

    float p = static_cast<float>(i+1) / static_cast<float>(n);
    Uint8 r, g, b, a;
    if(direction == HORIZONTAL_SECTOR || direction == VERTICAL_SECTOR)
    {
      float begin_percentage = region.p1.x * -1 / region.p2.x;
      r = static_cast<Uint8>(((1.0f - begin_percentage - p) * top.red + (p + begin_percentage) * bottom.red) * 255);
      g = static_cast<Uint8>(((1.0f - begin_percentage - p) * top.green + (p + begin_percentage) * bottom.green) * 255);
      b = static_cast<Uint8>(((1.0f - begin_percentage - p) * top.blue + (p + begin_percentage) * bottom.blue) * 255);
      a = static_cast<Uint8>(((1.0f - begin_percentage - p) * top.alpha + (p + begin_percentage) * bottom.alpha) * 255);
    }
    else
    {
      r = static_cast<Uint8>(((1.0f - p) * top.red + p * bottom.red) * 255);
      g = static_cast<Uint8>(((1.0f - p) * top.green + p * bottom.green) * 255);
      b = static_cast<Uint8>(((1.0f - p) * top.blue + p * bottom.blue) * 255);
      a = static_cast<Uint8>(((1.0f - p) * top.alpha + p * bottom.alpha) * 255);
    }
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    SDL_RenderFillRect(renderer, &rect);
  }
}

void
SDLPainter::draw_filled_rect(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const FillRectRequest* fillrectrequest = static_cast<FillRectRequest*>(request.request_data);
  SDL_Rect rect = { static_cast<int>(request.pos.x), static_cast<int>(request.pos.y),
                    static_cast<int>(fillrectrequest->size.x), static_cast<int>(fillrectrequest->size.y) };
  Uint8 r = static_cast<Uint8>(fillrectrequest->color.red * 255);
  Uint8 g = static_cast<Uint8>(fillrectrequest->color.green * 255);
  Uint8 b = static_cast<Uint8>(fillrectrequest->color.blue * 255);
  Uint8 a = static_cast<Uint8>(fillrectrequest->color.alpha * 255);
  int radius = std::min(std::min(rect.h / 2, rect.w / 2), static_cast<int>(fillrectrequest->radius));

  if (radius)
  {
    std::vector<SDL_Rect> rects;
    rects.reserve(2*radius + 1);
    for(int i = 0; i < radius; ++i)
    {
      float p = (static_cast<float>(i) + 0.5f) / static_cast<float>(radius);
      int xoff = radius - static_cast<int>(sqrtf(1.0f - p*p) * radius);
      SDL_Rect tmp = { rect.x + xoff, rect.y + (radius - i), rect.w - 2*xoff, 1 };
      rects.push_back(tmp);
      SDL_Rect tmp2 = { rect.x + xoff, rect.y + rect.h - radius + i, rect.w - 2*xoff, 1 };
      if (tmp2.y != tmp.y) rects.push_back(tmp2);
    }
    if (2*radius < rect.h)
      rects.push_back({ rect.x, rect.y + radius + 1, rect.w, rect.h - 2*radius - 1 });
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    SDL_RenderFillRects(renderer, rects.data(), rects.size());
  }
  else if ((rect.w != 0) && (rect.h != 0))
  {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    SDL_RenderFillRect(renderer, &rect);
  }
}

void
SDLPainter::draw_inverse_ellipse(SDL_Renderer* renderer, const DrawingRequest& request)
{
  const InverseEllipseRequest* ellipse = static_cast<const InverseEllipseRequest*>(request.request_data);
  float x = request.pos.x, w = ellipse->size.x, h = ellipse->size.y;
  int top = static_cast<int>(request.pos.y - (h / 2));
  const int max_slices = 256;
  SDL_Rect rects[2*max_slices+2];
  int slices = std::min(static_cast<int>(ellipse->size.y), max_slices);
  for(int i = 0; i < slices; ++i)
  {
    float p = ((static_cast<float>(i) + 0.5f) / static_cast<float>(slices)) * 2.0f - 1.0f;
    int xoff = static_cast<int>(sqrtf(1.0f - p*p) * w / 2);
    SDL_Rect& left = rects[2*i+0];
    SDL_Rect& right = rects[2*i+1];
    left = { 0, static_cast<int>(top + (i * h / slices)), static_cast<int>(x - xoff), static_cast<int>((top + ((i+1) * h / slices)) - (top + (i * h / slices))) };
    right = { static_cast<int>(x + xoff), left.y, SCREEN_WIDTH - static_cast<int>(x + xoff), left.h };
  }
  rects[2*slices+0] = { 0, 0, SCREEN_WIDTH, top };
  rects[2slices+1] = { 0, static_cast(top + h), SCREEN_WIDTH, static_cast(SCREEN_HEIGHT - (top + h)) };
SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
SDL_SetRenderDrawColor(renderer, static_cast(ellipse->color.red * 255), static_cast(ellipse->color.green * 255),
static_cast(ellipse->color.blue * 255), static_cast(ellipse->color.alpha * 255));
SDL_RenderFillRects(renderer, rects, 2slices+2);
}
/* EOF */
