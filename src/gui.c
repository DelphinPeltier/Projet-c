#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "../include/gui.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "../include/history.h"


void draw_ram_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h){
    draw_card(renderer,x,y,w,h);
    draw_text(renderer,font_small,"MEMOIRE RAM",x+12,y+12,(SDL_Color){128,128,128,255});
    
    char buffer[64];
    snprintf(buffer,sizeof(buffer),"%.1f %%",snap->mem_used_pourcentage);
    draw_text(renderer,font_large,buffer,x+12,y+40,(SDL_Color){255,255,255,255});
    
    double used_go = snap->mem_used_kb /1048576.0;
    double total_go = snap->mem_total_kb /1048576.0;
    snprintf(buffer,sizeof(buffer),"%.1f Go / %.1f Go",used_go,total_go);
    draw_text(renderer,font_small,buffer,x+12,y+70,(SDL_Color){200,200,200,255});

    draw_bar(renderer,x+12,y+135,w-24,12,snap->mem_used_pourcentage);
    
}

void draw_cpu_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h){
    draw_card(renderer,x,y,w,h);
    char buffer[64];
    snprintf(buffer,sizeof(buffer),"CPU (%d coeurs)",snap->cpu_core_count);
    draw_text(renderer,font_small,buffer,x+12,y+12,(SDL_Color){128,128,128,255});
    
    snprintf(buffer,sizeof(buffer),"%.1f %%",snap->cpu_total_usage);
    draw_text(renderer,font_large,buffer,x+12,y+34,(SDL_Color){255,255,255,255});
    
    snprintf(buffer,sizeof(buffer),"%.0f MHz",snap->cpu_frequency_mhz);
    draw_text(renderer,font_small,buffer,x+12,y+68,(SDL_Color){200,200,200,255});

    draw_bar(renderer,x+12,y+90,w-24,10,snap->cpu_total_usage);

    
    int bar_w=46;
    int bar_h=12;
    int bar_spacing=5;
    for(int i =0;i < snap->cpu_core_count;i++){
        int col=i%4;
        int row=i/4;
        int bar_x=x+12+col*(bar_w+bar_spacing);
        int bar_y=y+108+row*(bar_h+bar_spacing);
        draw_bar(renderer, bar_x, bar_y, bar_w, bar_h, snap->cpu_cores_usage[i]);
    }
}

void draw_disk_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h){
    draw_card(renderer,x,y,w,h);
    char buffer[64];
    snprintf(buffer,sizeof(buffer),"STOCKAGE (%s)",snap->disk_mount_point);
    draw_text(renderer,font_small,buffer,x+12,y+12,(SDL_Color){128,128,128,255});

    // Cast en double pour eviter la division entiere ; total a 0 si la lecture a echoue
    double pourcentage = 0;
    if (snap->disk_total_mb > 0) {
        pourcentage = (double)snap->disk_used_mb / snap->disk_total_mb * 100;
    }
    snprintf(buffer,sizeof(buffer),"%.1f %%",pourcentage);
    draw_text(renderer,font_large,buffer,x+12,y+40,(SDL_Color){255,255,255,255});

    double used_go = snap->disk_used_mb / 1024.0;
    double total_go = snap->disk_total_mb / 1024.0;
    snprintf(buffer,sizeof(buffer),"%.1f Go / %.1f Go",used_go,total_go);
    draw_text(renderer,font_small,buffer,x+12,y+70,(SDL_Color){200,200,200,255});

    draw_bar(renderer,x+12,y+135,w-24,12,pourcentage);
}

// Ecrit un debit lisible dans buffer : en Ko/s, ou en Mo/s a partir de 1024 Ko/s
static void format_debit(char *buffer, size_t taille, float kbs){
    if (kbs >= 1024) {
        snprintf(buffer,taille,"%.2f Mo/s",kbs/1024);
    } else {
        snprintf(buffer,taille,"%.1f Ko/s",kbs);
    }
}

void draw_network_card(SDL_Renderer *renderer,TTF_Font *font_small,TTF_Font *font_large,const SystemSnapshot *snap,int x,int y,int w,int h){
    draw_card(renderer,x,y,w,h);
    char buffer[64];
    const char *interface = snap->net_interface[0] ? snap->net_interface : "aucune";
    snprintf(buffer,sizeof(buffer),"RESEAU (%s)",interface);
    draw_text(renderer,font_small,buffer,x+12,y+12,(SDL_Color){128,128,128,255});

    draw_text(renderer,font_small,"Reception (RX)",x+12,y+38,(SDL_Color){200,200,200,255});
    format_debit(buffer,sizeof(buffer),snap->net_rx_kbs);
    draw_text(renderer,font_large,buffer,x+12,y+54,(SDL_Color){16,185,129,255});

    draw_text(renderer,font_small,"Envoi (TX)",x+12,y+96,(SDL_Color){200,200,200,255});
    format_debit(buffer,sizeof(buffer),snap->net_tx_kbs);
    draw_text(renderer,font_large,buffer,x+12,y+112,(SDL_Color){59,130,246,255});
}

#define PROC_LIGNE_H 20      // hauteur d'une ligne du tableau
#define PROC_ENTETE_H 62     // titre + noms des colonnes

static int lignes_visibles(int hauteur_tableau){
    return (hauteur_tableau - PROC_ENTETE_H) / PROC_LIGNE_H;
}

// Ramene scroll entre 0 et la derniere position qui remplit encore le tableau
int limiter_scroll(int scroll, int total, int hauteur_tableau){
    int max = total - lignes_visibles(hauteur_tableau);
    if (scroll > max) scroll = max;
    if (scroll < 0) scroll = 0;   // en dernier : max est negatif si tout tient a l'ecran
    return scroll;
}

void draw_process_table(SDL_Renderer *renderer, TTF_Font *font, const SystemSnapshot *snap, SDL_Rect zone, int scroll){
    const char *titres[] = {"PID", "NOM", "UTILISATEUR", "% CPU", "% RAM", "STATUT"};
    const int colonnes[] = {12, 92, 352, 532, 632, 732};   // position x dans le tableau
    const SDL_Color gris = {128,128,128,255};
    const SDL_Color clair = {200,200,200,255};
    const SDL_Color blanc = {255,255,255,255};
    const SDL_Color vert = {16,185,129,255};
    char buffer[64];

    draw_card(renderer, zone.x, zone.y, zone.w, zone.h);

    int fin = scroll + lignes_visibles(zone.h);
    if (fin > snap->process_count) fin = snap->process_count;

    snprintf(buffer,sizeof(buffer),"PROCESSUS ACTIFS : %d - %d / %d",
             fin > 0 ? scroll + 1 : 0, fin, snap->process_count);
    draw_text(renderer,font,buffer,zone.x+12,zone.y+10,blanc);
    draw_text(renderer,font,"Molette ou fleches pour defiler",zone.x+zone.w-220,zone.y+10,gris);

    for (int c = 0; c < 6; c++) {
        draw_text(renderer,font,titres[c],zone.x+colonnes[c],zone.y+36,gris);
    }
    SDL_SetRenderDrawColor(renderer, 56, 56, 70, 255);
    SDL_RenderDrawLine(renderer, zone.x, zone.y+56, zone.x+zone.w-1, zone.y+56);

    for (int i = scroll; i < fin; i++) {
        const ProcessInfo *p = &snap->processes[i];
        int y = zone.y + PROC_ENTETE_H + (i - scroll) * PROC_LIGNE_H;

        snprintf(buffer,sizeof(buffer),"%d",p->pid);
        draw_text(renderer,font,buffer,zone.x+colonnes[0],y,clair);
        // %.28s coupe les noms trop longs ; SDL_ttf refuse une chaine vide, d'ou le "?"
        snprintf(buffer,sizeof(buffer),"%.28s",p->name[0] ? p->name : "?");
        draw_text(renderer,font,buffer,zone.x+colonnes[1],y,blanc);
        snprintf(buffer,sizeof(buffer),"%.18s",p->user[0] ? p->user : "?");
        draw_text(renderer,font,buffer,zone.x+colonnes[2],y,clair);
        snprintf(buffer,sizeof(buffer),"%.1f %%",p->cpu_percent);
        draw_text(renderer,font,buffer,zone.x+colonnes[3],y,clair);
        snprintf(buffer,sizeof(buffer),"%.1f %%",p->mem_percent);
        draw_text(renderer,font,buffer,zone.x+colonnes[4],y,clair);
        bool actif = strcmp(p->status,"Running") == 0;
        draw_text(renderer,font,p->status[0] ? p->status : "?",zone.x+colonnes[5],y,actif ? vert : clair);
    }
}

void draw_topbar(SDL_Renderer *renderer,TTF_Font *font,SDL_Rect btn_export, SDL_Rect btn_import, bool is_live) {
    draw_card(renderer, 0, 0, 960, 38);
    draw_text(renderer,font,"Linux System Monitor",12,12,(SDL_Color){255,255,255,255});
    if(is_live){
        draw_text(renderer,font,"Live (1s)",185,12,(SDL_Color){16,185,129,255});
    }
    else{
        draw_text(renderer,font,"Archive",185,12,(SDL_Color){245,158,11,255});
    }
    draw_button(renderer, font, btn_export, "Export Snapshot", (SDL_Color){37, 99, 235, 255});
    if(is_live){
        draw_button(renderer, font, btn_import, "Import", (SDL_Color){56, 56, 70, 255});
    }
    else{
        draw_button(renderer, font, btn_import, "Live", (SDL_Color){16, 185, 129, 255});
    }
    
}

void draw_card(SDL_Renderer *renderer,int x, int y, int w, int h){
    
    SDL_Rect rect = {x, y, w, h};
    SDL_SetRenderDrawColor(renderer, 40, 40, 50, 255);
    SDL_RenderFillRect(renderer, &rect);
    SDL_SetRenderDrawColor(renderer, 56, 56, 70, 255);
    SDL_RenderDrawRect(renderer, &rect);
}

void draw_text(SDL_Renderer *renderer, TTF_Font *font,const char *text, int x, int y,SDL_Color color) {
    SDL_Surface *surface = TTF_RenderText_Blended(font, text, color);
    if (!surface) {
        printf("Erreur chargement surface: %s\n", TTF_GetError());
        return;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        printf("Erreur chargement texture: %s\n", SDL_GetError());
        SDL_FreeSurface(surface);
        return;
    }
    SDL_Rect text_rect;
    text_rect.x = x; 
    text_rect.y = y; 
    text_rect.w = surface->w; 
    text_rect.h = surface->h; 
    SDL_FreeSurface(surface);

    SDL_RenderCopy(renderer, texture, NULL, &text_rect);
    SDL_DestroyTexture(texture);
}

void draw_bar(SDL_Renderer *renderer, int x, int y, int width, int height, float fill_percentage) {
    SDL_Rect bg_rect;
    SDL_Rect fill_rect;
    SDL_Color color;
    if (fill_percentage < 25) {
        color = (SDL_Color){0, 255, 0, 255};
    } else if (fill_percentage < 50) {
        color = (SDL_Color){255, 255, 0, 255};
    } else if (fill_percentage < 75) {
        color = (SDL_Color){255, 0, 0, 255};
    } else {
        color = (SDL_Color){255, 0, 0, 255};
    }

    if (fill_percentage < 0) fill_percentage = 0;
    if (fill_percentage > 100) fill_percentage = 100;
    bg_rect.x = x;
    bg_rect.y = y;
    bg_rect.w = width;
    bg_rect.h = height;
    fill_rect.x = x;
    fill_rect.y = y;
    fill_rect.w = (int) (width * fill_percentage)/100;
    fill_rect.h = height;
    SDL_SetRenderDrawColor(renderer, 60, 60, 60, 255);
    SDL_RenderFillRect(renderer, &bg_rect);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &fill_rect);
    SDL_RenderDrawRect(renderer, &bg_rect);
}

void draw_button(SDL_Renderer *renderer, TTF_Font *font, SDL_Rect rect, const char *label, SDL_Color bg_color) {
    SDL_SetRenderDrawColor(renderer, bg_color.r, bg_color.g, bg_color.b, bg_color.a);
    SDL_RenderFillRect(renderer, &rect);
    SDL_SetRenderDrawColor(renderer, 255,255,255,255);
    SDL_RenderDrawRect(renderer, &rect);

    int text_w = 0, text_h = 0;
    TTF_SizeUTF8(font, label, &text_w, &text_h);
    int text_x = rect.x + (rect.w - text_w) / 2;
    int text_y = rect.y + (rect.h - text_h) / 2;
    draw_text(renderer, font, label, text_x, text_y, (SDL_Color){255, 255, 255, 255});
}

void draw_history_graph(SDL_Renderer *renderer, const HistoryList *history, int x, int y, int w, int h,SDL_Color color){
    SDL_Rect rect = {x,y,w,h};
    SDL_SetRenderDrawColor(renderer, 26, 26, 34, 255);
    SDL_RenderFillRect(renderer, &rect);
    SDL_SetRenderDrawColor(renderer, 56, 56, 70, 255);
    SDL_RenderDrawRect(renderer, &rect);
    if(history== NULL || history->count < 2){
        return;
    }
    SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,color.a);
    HistoryNode *curr = history->head;
    int i= 0;
    while (curr != NULL && curr->next != NULL){
        int x1 = x + (i * w) / (history->max_size - 1);
        int y1 = y + h - (curr->ram_usage * h) / 100;
        int x2 = x + ((i + 1) * w) / (history->max_size - 1);
        int y2 = y + h - (curr->next->ram_usage * h) / 100;
        SDL_RenderDrawLine(renderer,x1,y1,x2,y2);
        curr=curr->next;
        i++;
    }

}