#ifndef GUI_H
#define GUI_H
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "system_metrics.h"

void draw_text(SDL_Renderer *renderer, TTF_Font *font,const char *text, int x, int y,SDL_Color color);
void draw_bar(SDL_Renderer *renderer, int x, int y, int width, int height, float fill_percentage);
void draw_card(SDL_Renderer *renderer, int x, int y, int w, int h);
void draw_ram_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h);
void draw_cpu_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h);
#endif