// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdio.h>
#include <SDL.h>
#include <png.h>

/* The engine maps the window icon to a PNG. Keep the legacy BMP colour
 * key only for bitmaps, as magenta can be an opaque colour in RGBA. */
static SDL_Surface *swfx_load_icon(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        SDL_SetError("Cannot open window icon %s", path);
        return NULL;
    }
    unsigned char signature[8];
    size_t count = fread(signature, 1, sizeof signature, file);
    rewind(file);
    if (count != sizeof signature || png_sig_cmp(signature, 0, sizeof signature)) {
        SDL_RWops *rw = SDL_RWFromFP(file, SDL_TRUE);
        if (!rw) {
            fclose(file);
            return NULL;
        }
        SDL_Surface *bmp = SDL_LoadBMP_RW(rw, 1);
        if (bmp && SDL_SetColorKey(bmp, SDL_TRUE, SDL_MapRGB(bmp->format, 255, 0, 255)) < 0) {
            SDL_FreeSurface(bmp);
            return NULL;
        }
        return bmp;
    }

    png_image png = {0};
    png.version = PNG_IMAGE_VERSION;
    SDL_Surface *image = NULL;
    if (!png_image_begin_read_from_stdio(&png, file)) {
        SDL_SetError("Window icon PNG: %s", png.message);
    } else if (png.width > 512 || png.height > 512) {
        SDL_SetError("Window icon PNG exceeds 512x512");
    } else {
        png.format = PNG_FORMAT_RGBA;
        image = SDL_CreateRGBSurfaceWithFormat(0, png.width, png.height, 32, SDL_PIXELFORMAT_RGBA32);
        if (image && !png_image_finish_read(&png, NULL, image->pixels, image->pitch, NULL)) {
            SDL_SetError("Window icon PNG: %s", png.message);
            SDL_FreeSurface(image);
            image = NULL;
        }
    }
    png_image_free(&png);
    fclose(file);
    return image;
}
