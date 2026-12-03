#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <SDL2/SDL_ttf.h>
#include "../include/system_metrics.h"
#include "../include/memory.h"
#include "../include/cpu.h"
#include "../include/disk.h"
#include "../include/gui.h"


int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    // initialisation fenetre 
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("Error: %s\n", SDL_GetError());
        return 1;
    }

    if (TTF_Init() != 0) {
        printf("TTF_Init Error: %s\n", TTF_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow(
        "Linux System Monitor",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        960, 640,
        SDL_WINDOW_SHOWN
    );

    if (window == NULL) {
        printf("Error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL) {
        printf("Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SystemSnapshot snap = {0};
    Uint32 last_update = SDL_GetTicks();
    get_cpu_info(&snap);
    get_memory_info(&snap);
    get_disk_info(&snap);

    //initialisation texte
    TTF_Font *font_large = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 26);
    if (!font_large) {
        printf("Erreur chargement police: %s\n", TTF_GetError());
    }
    TTF_Font *font_small = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 13);
    if (!font_small) {
        printf("Erreur chargement police: %s\n", TTF_GetError());
    }
    //boucle principale
    bool running = true;
    SDL_Event event;
    while (running) {
        SDL_Rect btn_import = (SDL_Rect){685, 6, 85, 26};
        SDL_Rect btn_export = (SDL_Rect){780, 6, 165, 26};
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }else if (event.type == SDL_MOUSEBUTTONDOWN) {
                SDL_Point click = {event.button.x, event.button.y};
                if (event.button.button == SDL_BUTTON_LEFT) {
                    if (SDL_PointInRect(&click, &btn_export)) {
                        printf("Export\n");
                    }
                    if (SDL_PointInRect(&click, &btn_import)) {
                        printf("Import\n");
                    }
                }
            }
        }
        Uint32 now = SDL_GetTicks();
        if (now - last_update>=1000){
            get_cpu_info(&snap);
            get_memory_info(&snap);
            get_disk_info(&snap);
            last_update = now;
        }

        SDL_SetRenderDrawColor(renderer, 30, 30, 36, 255);
        SDL_RenderClear(renderer);
        draw_topbar(renderer,font_small,btn_export,btn_import);
        draw_cpu_card(renderer,font_small,font_large,&snap,16,54,223,165);
        draw_ram_card(renderer,font_small,font_large,&snap,251,54,223,165);
        draw_disk_card(renderer,font_small,font_large,&snap,486,54,223,165);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    TTF_CloseFont(font_large);
    TTF_CloseFont(font_small);
    TTF_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

