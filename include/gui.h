#ifndef GUI_H
#define GUI_H
#include <stdbool.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "system_metrics.h"
#include "history.h"

void draw_text(SDL_Renderer *renderer, TTF_Font *font,const char *text, int x, int y,SDL_Color color);
void draw_bar(SDL_Renderer *renderer, int x, int y, int width, int height, float fill_percentage);
void draw_card(SDL_Renderer *renderer, int x, int y, int w, int h);
void draw_ram_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h);
void draw_cpu_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h);
void draw_disk_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h);
void draw_network_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h);
int limiter_scroll(int scroll, int total, int hauteur_tableau);
void draw_process_table(SDL_Renderer *renderer, TTF_Font *font, const SystemSnapshot *snap, SDL_Rect zone, int scroll);
void draw_topbar(SDL_Renderer *renderer,TTF_Font *font,SDL_Rect btn_export, SDL_Rect btn_import,bool is_live);
void draw_button(SDL_Renderer *renderer, TTF_Font *font, SDL_Rect rect, const char *label, SDL_Color bg_color);
void draw_history_graph(SDL_Renderer *renderer, const HistoryList *history, int x, int y, int w, int h,SDL_Color color);
#endif