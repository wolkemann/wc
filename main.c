/*
 * This example code creates an SDL window and renderer, and then clears the
 * window to a different color every frame, so you'll effectively get a window
 * that's smoothly fading between colors.
 *
 * This code is public domain. Feel free to use it for any purpose!
 */

#define SDL_MAIN_USE_CALLBACKS 1  /* use the callbacks instead of main() */
#define SDL_BYTEORDER SDL_BIG_ENDIAN
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "wpng/wpng.h"

/* We will use this renderer to draw into this window every frame. */
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
raw_png_obj *png = NULL;
SDL_Surface *surface = NULL;
SDL_Texture *texture = NULL;

/* This function runs once at startup. */
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    SDL_SetAppMetadata("Example Renderer Clear", "1.0", "com.example.renderer-clear");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    png = decode_png("portrait.png");
    

    if(surface == NULL) {
        SDL_GetError();
    }


    if (!SDL_CreateWindowAndRenderer("examples/renderer/clear", png->HDR.width, png->HDR.height, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderLogicalPresentation(renderer, png->HDR.width, png->HDR.height, SDL_LOGICAL_PRESENTATION_LETTERBOX);


    SDL_PixelFormat format = (png->HDR.color_type == TRUECOLOR_ALPHA)
                             ? SDL_PIXELFORMAT_RGBA32
                             : SDL_PIXELFORMAT_RGB24;
    int pitch = (int)(png->size / png->HDR.height);

    SDL_Surface *surface = SDL_CreateSurfaceFrom(png->HDR.width, png->HDR.height,
                                                 format, png->data, pitch);
    if (surface == NULL) {
        SDL_Log("Couldn't create surface: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (texture == NULL) {
        SDL_Log("Couldn't create texture: %s", SDL_GetError());
    }

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;  /* end the program, reporting success to the OS. */
    }
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void *appstate)
{
    
    SDL_FRect dst_rect = { 0.0f, 0.0f, (float)png->HDR.width, (float)png->HDR.height };

    /* clear the window to the draw color. */
    SDL_RenderClear(renderer);

    SDL_RenderTexture(renderer, texture, NULL, &dst_rect);

    /* put the newly-cleared rendering on the screen. */
    SDL_RenderPresent(renderer);

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    /* SDL will clean up the window/renderer for us. */
}