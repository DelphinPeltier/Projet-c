#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL_ttf.h>
#include <time.h>
#include <sys/stat.h>
#include <string.h>
#include "../include/system_metrics.h"
#include "../include/memory.h"
#include "../include/cpu.h"
#include "../include/disk.h"
#include "../include/network.h"
#include "../include/process.h"
#include "../include/gui.h"
#include "../include/snapshot.h"
#include "../include/history.h"
#include "../include/config.h"


int main(int argc, char *argv[]) {
    const char *config_path = (argc > 1) ? argv[1] : "etc/config.ini";
    AppConfig cfg;
    config_load(config_path, &cfg);

    // initialisation fenetre
    if (getenv("WAYLAND_DISPLAY") != NULL) {
        setenv("SDL_VIDEODRIVER", "wayland", 0);
    }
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
    SDL_Cursor *cursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_ARROW);
    if (cursor != NULL) {
        SDL_SetCursor(cursor);
    }
    SDL_ShowCursor(SDL_ENABLE);
    HistoryList history;
    history_init(&history, cfg.history_size);
    SystemSnapshot snap = {0};
    Uint32 last_update = SDL_GetTicks();
    get_cpu_info(&snap);
    get_memory_info(&snap);
    get_disk_info(&snap);
    get_network_info(&snap);
    get_process_info(&snap);

    //initialisation texte
    TTF_Font *font_large = TTF_OpenFont(cfg.font_path, 26);
    if (!font_large) {
        printf("Erreur chargement police: %s\n", TTF_GetError());
    }
    TTF_Font *font_small = TTF_OpenFont(cfg.font_path, 13);
    if (!font_small) {
        printf("Erreur chargement police: %s\n", TTF_GetError());
    }
    //dosier snapshot
    mkdir(cfg.export_dir, 0755);

    //boucle principale
    bool running = true;
    int scroll_offset = 0;   
    bool is_live = true;
    SDL_Rect table_proc = {16, 231, 928, 393};
    SDL_Event event;
    while (running) {
        SDL_Rect btn_import = (SDL_Rect){685, 6, 85, 26};
        SDL_Rect btn_export = (SDL_Rect){780, 6, 165, 26};
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }else if (event.type == SDL_MOUSEWHEEL) {
                scroll_offset -= event.wheel.y * 3;
            }else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_DOWN) scroll_offset++;
                if (event.key.keysym.sym == SDLK_UP) scroll_offset--;
            }else if (event.type == SDL_MOUSEBUTTONDOWN) {
                SDL_Point click = {event.button.x, event.button.y};
                if (event.button.button == SDL_BUTTON_LEFT) {
                    if (SDL_PointInRect(&click, &btn_export)) {
                        snap.timestamp = time(NULL);

                        char filename[256], date_str[32];
                        struct tm *t = localtime(&snap.timestamp);
                        strftime(date_str, sizeof(date_str), "%Y%m%d_%H%M%S", t);
                        snprintf(filename, sizeof(filename),"%s/snapshot_%s.csv",cfg.export_dir, date_str);

                        if (snapshot_export_csv(&snap, filename) == 0) {
                            printf("Snapshot exporte : %s\n", filename);
                        }
                    }
                    if (SDL_PointInRect(&click, &btn_import)) {
                        if (!is_live) {
                            is_live = true; // Retour au mode Live
                        } else {
                            char cmd[256];
                            snprintf(cmd, sizeof(cmd),"zenity --file-selection --title=\"Choisir un snapshot CSV\" --filename=\"%s/\" --file-filter=\"*.csv\" 2>/dev/null",cfg.export_dir);
                            FILE *pipe = popen(cmd, "r");
                            if (pipe != NULL) {
                                char path[512] = {0};
                                if (fgets(path, sizeof(path), pipe) != NULL) {
                                    path[strcspn(path, "\r\n")] = '\0';
                                    if (snapshot_import_csv(&snap, path) == 0) {
                                        is_live = false;
                                        scroll_offset = 0;
                                        printf("Snapshot importe : %s\n", path);
                                    }
                                }
                                pclose(pipe);
                            }
                            SDL_RaiseWindow(window);
                            SDL_ShowCursor(SDL_ENABLE);
                        }                    
                    }
                }
            }
        }
        Uint32 now = SDL_GetTicks();
        if (now - last_update>=(Uint32)cfg.refresh_ms && is_live){
            get_cpu_info(&snap);
            get_memory_info(&snap);

            get_disk_info(&snap);
            get_network_info(&snap);
            get_process_info(&snap);
            history_push(&history, time(NULL), snap.cpu_total_usage, (float)snap.mem_used_pourcentage);
            last_update = now;
        }
        // Apres la collecte : le nombre de processus a pu changer
        scroll_offset = limiter_scroll(scroll_offset, snap.process_count, table_proc.h);

        SDL_SetRenderDrawColor(renderer, 30, 30, 36, 255);
        SDL_RenderClear(renderer);
        draw_topbar(renderer,font_small,btn_export,btn_import,is_live);
        draw_cpu_card(renderer,font_small,font_large,&snap,16,54,223,165);
        draw_ram_card(renderer,font_small,font_large,&snap,251,54,223,165);
        draw_disk_card(renderer,font_small,font_large,&snap,486,54,223,165);
        draw_network_card(renderer,font_small,font_large,&snap,721,54,223,165);
        draw_history_graph(renderer, &history, 251 +12, 54 + 90, 223 - 24, 38, (SDL_Color){52, 152, 219, 255});
        draw_process_table(renderer, font_small, &snap, table_proc, scroll_offset);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    if (cursor != NULL) {
        SDL_FreeCursor(cursor);
    }
    TTF_CloseFont(font_large);
    TTF_CloseFont(font_small);
    TTF_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    history_free(&history);
    return 0;
}

