// SPDX-License-Identifier: GPL-3.0-or-later
#include <assert.h>
#include <unistd.h>
#include "window_icon.h"

int main(void)
{
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_Window *window = SDL_CreateWindow("Icon test", 0, 0, 32, 32, SDL_WINDOW_HIDDEN);
    assert(window);
    char path[] = "icon-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0 && close(fd) == 0);
    unsigned char rgba[] = {
        255,0,255,255, 0,7,128,64, 18,228,49,0,
        120,12,32,1, 200,90,3,155, 1,2,3,255
    };
    png_image png = {0};
    png.version = PNG_IMAGE_VERSION;
    png.width = 3;
    png.height = 2;
    png.format = PNG_FORMAT_RGBA;
    assert(png_image_write_to_file(&png, path, 0, rgba, 0, NULL));
    for (int i = 0; i < 16; ++i) {
        SDL_Surface *image = swfx_load_icon(path);
        assert(image && image->w == 3 && image->h == 2);
        assert(image->format->format == SDL_PIXELFORMAT_RGBA32);
        assert(!SDL_HasColorKey(image));
        for (int y = 0; y < 2; ++y)
            assert(!SDL_memcmp((Uint8 *)image->pixels + y * image->pitch, rgba + y * 12, 12));
        SDL_SetWindowIcon(window, image);
        SDL_FreeSurface(image);
    }
    SDL_Surface *bmp = SDL_CreateRGBSurfaceWithFormat(0, 3, 2, 24, SDL_PIXELFORMAT_RGB24);
    assert(bmp && SDL_SaveBMP(bmp, path) == 0);
    SDL_FreeSurface(bmp);
    bmp = swfx_load_icon(path);
    Uint32 key;
    assert(bmp && SDL_GetColorKey(bmp, &key) == 0);
    assert(key == SDL_MapRGB(bmp->format, 255, 0, 255));
    SDL_FreeSurface(bmp);

    unsigned char row[513 * 4] = {0};
    png.width = 513;
    png.height = 1;
    assert(png_image_write_to_file(&png, path, 0, row, 0, NULL));
    assert(!swfx_load_icon(path) && SDL_strstr(SDL_GetError(), "512x512"));
    FILE *bad = fopen(path, "wb");
    assert(bad && fwrite("\x89PNG\r\n\x1a\n", 1, 8, bad) == 8);
    assert(fclose(bad) == 0);
    assert(!swfx_load_icon(path) && SDL_strstr(SDL_GetError(), "PNG"));
    assert(remove(path) == 0);
    assert(!swfx_load_icon(path));
    SDL_DestroyWindow(window);
    SDL_Quit();
    puts("SDL icon RGBA=16 BMP=1 oversized=1 truncated=1 missing=1");
    return 0;
}
