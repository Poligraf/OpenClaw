// Force-included in the game's own sources (-include) for the Pandory DX.
// The engine passes empty (NULL) textures to SDL: textures never created, or 0 pixels wide. Desktop
// SDL just returns an error; the device's SDL 2.0.7 asserts. Behave like the desktop one.
#ifndef PANDORY_SDL207_COMPAT_H
#define PANDORY_SDL207_COMPAT_H
#ifdef __cplusplus
#include <SDL2/SDL.h>

static inline void pdx_DestroyTexture(SDL_Texture* texture)
{
    if (texture) SDL_DestroyTexture(texture);
}
static inline int pdx_RenderCopy(SDL_Renderer* renderer, SDL_Texture* texture, const SDL_Rect* src, const SDL_Rect* dst)
{
    return texture ? SDL_RenderCopy(renderer, texture, src, dst) : -1;
}
#define SDL_DestroyTexture pdx_DestroyTexture
#define SDL_RenderCopy pdx_RenderCopy
#endif
#endif
