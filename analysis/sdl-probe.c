/* Exercise the 32-bit SDL2 window-surface path without opening a visible window. */
#include <stdio.h>
#include <SDL.h>
int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) goto fail;
    SDL_Window *w = SDL_CreateWindow("SWFX test", SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,1280,720,SDL_WINDOW_HIDDEN);
    if (!w) goto fail;
    SDL_Surface *s = SDL_GetWindowSurface(w);
    if (!s || SDL_FillRect(s,NULL,0) < 0 || SDL_UpdateWindowSurface(w) < 0) goto fail;
    SDL_Renderer *r = SDL_GetRenderer(w);
    SDL_RendererInfo info;
    if (r && SDL_GetRendererInfo(r,&info)==0)
        printf("driver=%s renderer=%s accelerated=%d\n", SDL_GetCurrentVideoDriver(),
           info.name, !!(info.flags & SDL_RENDERER_ACCELERATED));
    else printf("driver=%s surface without exposed renderer\n",SDL_GetCurrentVideoDriver());
    SDL_DestroyWindow(w);
    SDL_Quit();
    return 0;
fail:
    fprintf(stderr,"%s\n",SDL_GetError());
    SDL_Quit();
    return 1;
}
