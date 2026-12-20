/*
 * vue_monde.c — Vue « Factorio » de la réserve (vue par défaut de la version graphique)
 *
 * - Le sol est une seule image, calculée au premier affichage : herbe nuancée, lacs, forêts et
 *   zones rocheuses aux bords arrondis (pas de cases visibles).
 * - Arbres, montagnes, bâtiments et engins ont du relief : ils sont triés de haut en bas pour que
 *   ce qui est plus bas sur l'écran passe devant.
 * - Toute la réserve est visible, sur tout l'espace à gauche du panneau (pas de zoom).
 * Les cases du moteur ne changent pas : seul le dessin est arrondi. Le cadre de survol montre
 * la vraie case visée.
 * Monde : 1 case = TAILLE_CASE unités, comme dans la fenêtre virtuelle.
 *
 * Fonctions raylib utilisées ici (en plus de celles de raylib_outils.c) :
 *   LoadTextureFromImage, UnloadTexture, UnloadImage, DrawTexturePro, BeginScissorMode,
 *   EndScissorMode.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "raylib_outils.h"

#define TC              ((float) TAILLE_CASE)
#define ECH_TERRAIN     2                      /* pixels de l'image du sol par unité du monde */
#define MAX_DECOR       (NB_LIGNES * NB_COLONNES * 4)
#define MAX_DESSINS     (MAX_DECOR + MAX_DECHETS + 16)

static float pollution_vue = 0.0f;            /* pollution de 0 à 1, pour teinter le dessin */
static int monde_pret = 0;
static Texture2D tex_sol;
static Texture2D tex_eau;   /* forme des lacs (blanc = eau), pour les teinter quand la réserve est polluée */

/* Éléments de décor en relief, placés une fois pour toutes */
typedef enum { D_ARBRE, D_MONTAGNE } t_type_decor;
typedef struct {
    t_type_decor type;
    float x, y;          /* pied de l'objet (dans le monde) */
    float a, b, c;       /* arbre : taille, teinte ; montagne : largeur, hauteur, décalage du sommet */
} t_decor;
static t_decor decor[MAX_DECOR];
static int nb_decor = 0;

/* Nombre au hasard entre 0 et 1, toujours le même pour une case et un "sel" */
static float hasard01(int lig, int col, int sel)
{
    return (float) (hasard_case(lig, col, sel) % 10000) / 10000.0f;
}

/* --- Image du sol ---
 * Le sol est dessiné une seule fois, pixel par pixel, dans une image (texture).
 * Pour que les lacs, forêts et rochers aient des bords arrondis au lieu de carrés :
 *   1) pour chaque case, on calcule la "part" d'un terrain autour d'elle : la moitié vient de la
 *      case elle-même, l'autre moitié de la moyenne de ses 8 voisines (valeur entre 0 et 1) ;
 *   2) pour chaque pixel, on mélange les parts des 4 cases les plus proches, selon la distance
 *      (plus une case est proche, plus elle compte) ;
 *   3) au-dessus d'un seuil, le pixel prend la couleur du terrain.
 */

static float part_foret[NB_LIGNES][NB_COLONNES];
static float part_roche[NB_LIGNES][NB_COLONNES];
static float part_eau[NB_LIGNES][NB_COLONNES];
static float nuance_herbe[NB_LIGNES][NB_COLONNES];   /* herbe plus claire ou plus foncée, au hasard */

/* 1) part du terrain "type" autour de chaque case, avec un peu de hasard pour des bords irréguliers */
static void calculer_parts(const t_simulation *sim, t_case type, float part[NB_LIGNES][NB_COLONNES])
{
    int l, c, dl, dc, voisines, du_type;

    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            voisines = 0;
            du_type = 0;
            for (dl = -1; dl <= 1; dl++) {
                for (dc = -1; dc <= 1; dc++) {
                    if ((dl != 0 || dc != 0) && est_dans_grille(l + dl, c + dc)) {
                        voisines++;
                        if (sim->grille[l + dl][c + dc] == type) {
                            du_type++;
                        }
                    }
                }
            }
            part[l][c] = 0.5f * (float) du_type / (float) voisines;
            if (sim->grille[l][c] == type) {
                part[l][c] = part[l][c] + 0.5f;
            }
            part[l][c] = part[l][c] + (hasard01(l, c, 900 + type) - 0.5f) * 0.15f;
        }
    }
}

/* Lit une case du tableau, en restant dans la grille (près des bords, on prend la case du bord) */
static float lire_part(float part[NB_LIGNES][NB_COLONNES], int l, int c)
{
    if (l < 0) l = 0;
    if (l >= NB_LIGNES) l = NB_LIGNES - 1;
    if (c < 0) c = 0;
    if (c >= NB_COLONNES) c = NB_COLONNES - 1;
    return part[l][c];
}

/* 2) valeur au point (x, y) : mélange des 4 cases les plus proches */
static float part_au_point(float part[NB_LIGNES][NB_COLONNES], float x, float y)
{
    float gx = x / TC - 0.5f, gy = y / TC - 0.5f;   /* position en "cases", depuis le centre de la case (0, 0) */
    int c0 = (int) floorf(gx), l0 = (int) floorf(gy);
    float fx = gx - c0, fy = gy - l0;                /* de 0 à 1 : où on est entre deux centres de cases */
    float haut = lire_part(part, l0, c0) * (1 - fx) + lire_part(part, l0, c0 + 1) * fx;
    float bas = lire_part(part, l0 + 1, c0) * (1 - fx) + lire_part(part, l0 + 1, c0 + 1) * fx;

    return haut * (1 - fy) + bas * fy;
}

/* 3) de 0 à 1 autour du seuil : 0 en dessous, 1 au-dessus, et un passage court (bord sans escalier) */
static float au_dessus(float valeur, float seuil)
{
    float t = (valeur - (seuil - 0.03f)) / 0.06f;

    if (t < 0.0f) {
        return 0.0f;
    }
    if (t > 1.0f) {
        return 1.0f;
    }
    return t;
}

/* Rapproche la couleur (r, g, b) de la couleur c, d'une part k (0 = rien, 1 = complètement) */
static void melanger(float *r, float *g, float *b, Color c, float k)
{
    *r = *r + (c.r - *r) * k;
    *g = *g + (c.g - *g) * k;
    *b = *b + (c.b - *b) * k;
}

static void preparer_sol(const t_simulation *sim)
{
    int largeur = NB_COLONNES * TAILLE_CASE * ECH_TERRAIN, hauteur = NB_LIGNES * TAILLE_CASE * ECH_TERRAIN;
    int px, py, l, c;
    Color *pixels = (Color *) malloc(sizeof(Color) * largeur * hauteur);
    Color *pixels_eau = (Color *) malloc(sizeof(Color) * largeur * hauteur);
    Image img;

    if (pixels == NULL || pixels_eau == NULL) {
        free(pixels);
        free(pixels_eau);
        return;   /* pas assez de mémoire : on dessinera sans le sol */
    }
    calculer_parts(sim, FORET, part_foret);
    calculer_parts(sim, FALAISE, part_roche);
    calculer_parts(sim, EAU, part_eau);
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            nuance_herbe[l][c] = hasard01(l, c, 1);
        }
    }

    for (py = 0; py < hauteur; py++) {
        for (px = 0; px < largeur; px++) {
            float x = (px + 0.5f) / ECH_TERRAIN, y = (py + 0.5f) / ECH_TERRAIN;   /* position dans le monde */
            float r = 148, g = 200, b = 98;                                        /* vert de l'herbe */
            float nuance = part_au_point(nuance_herbe, x, y), v;

            if (nuance > 0.5f) {
                melanger(&r, &g, &b, rgb(172, 214, 112), (nuance - 0.5f) * 0.9f);   /* herbe plus claire */
            } else {
                melanger(&r, &g, &b, rgb(118, 172, 76), (0.5f - nuance) * 0.9f);    /* herbe plus foncée */
            }
            v = part_au_point(part_foret, x, y);
            melanger(&r, &g, &b, rgb(74, 135, 64), au_dessus(v, 0.40f));      /* sous-bois */
            melanger(&r, &g, &b, rgb(62, 120, 56), au_dessus(v, 0.65f));
            v = part_au_point(part_roche, x, y);
            melanger(&r, &g, &b, rgb(168, 158, 139), au_dessus(v, 0.40f));    /* sol rocheux */
            melanger(&r, &g, &b, rgb(147, 138, 121), au_dessus(v, 0.65f));
            v = part_au_point(part_eau, x, y);
            melanger(&r, &g, &b, rgb(217, 207, 154), au_dessus(v, 0.36f));    /* rive de sable */
            melanger(&r, &g, &b, rgb(74, 152, 218), au_dessus(v, 0.45f));     /* eau */
            melanger(&r, &g, &b, rgb(59, 133, 200), au_dessus(v, 0.80f));     /* eau profonde */
            pixels[py * largeur + px] = rgb((int) r, (int) g, (int) b);
            pixels_eau[py * largeur + px] = rgba(255, 255, 255, (int) (255 * au_dessus(v, 0.45f)));
        }
    }

    img.data = pixels;
    img.width = largeur;
    img.height = hauteur;
    img.mipmaps = 1;
    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    tex_sol = LoadTextureFromImage(img);
    SetTextureFilter(tex_sol, TEXTURE_FILTER_BILINEAR);
    UnloadImage(img);   /* libère aussi "pixels" */

    img.data = pixels_eau;
    tex_eau = LoadTextureFromImage(img);
    SetTextureFilter(tex_eau, TEXTURE_FILTER_BILINEAR);
    UnloadImage(img);
}

/* Ajoute un élément de décor (s'il reste de la place dans le tableau) */
static void ajouter_decor(t_type_decor type, float x, float y, float a, float b, float c)
{
    if (nb_decor < MAX_DECOR) {
        decor[nb_decor].type = type;
        decor[nb_decor].x = x;
        decor[nb_decor].y = y;
        decor[nb_decor].a = a;
        decor[nb_decor].b = b;
        decor[nb_decor].c = c;
        nb_decor++;
    }
}

/* Arbres et sommets, placés au hasard (mais toujours au même endroit) dans leurs cases */
static void preparer_decor(const t_simulation *sim)
{
    int l, c, k, nb_arbres;
    float x, y, taille, teinte, largeur, hauteur;

    nb_decor = 0;
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            if (sim->grille[l][c] == FORET) {
                nb_arbres = 3 + hasard_case(l, c, 60) % 2;   /* 3 ou 4 arbres par case */
                for (k = 0; k < nb_arbres; k++) {
                    x = (c + 0.15f + hasard01(l, c, 61 + k) * 0.7f) * TC;
                    y = (l + 0.25f + hasard01(l, c, 71 + k) * 0.7f) * TC;
                    taille = 0.7f + hasard01(l, c, 81 + k) * 0.45f;
                    teinte = hasard01(l, c, 91 + k);
                    ajouter_decor(D_ARBRE, x, y, taille, teinte, 0.0f);
                }
            }
            if (sim->grille[l][c] == FALAISE) {
                /* un grand sommet par case... */
                x = (c + 0.35f + hasard01(l, c, 101) * 0.3f) * TC;
                y = (l + 0.75f + hasard01(l, c, 111) * 0.2f) * TC;
                largeur = TC * (1.25f + hasard01(l, c, 121) * 0.45f);
                hauteur = TC * (0.75f + hasard01(l, c, 131) * 0.45f);
                ajouter_decor(D_MONTAGNE, x, y, largeur, hauteur, hasard01(l, c, 141));
                /* ...et parfois une petite colline au pied */
                if (hasard_case(l, c, 150) % 2 == 1) {
                    x = (c + 0.1f + hasard01(l, c, 151) * 0.8f) * TC;
                    y = (l + 0.95f) * TC;
                    largeur = TC * (0.7f + hasard01(l, c, 152) * 0.3f);
                    hauteur = TC * (0.3f + hasard01(l, c, 153) * 0.2f);
                    ajouter_decor(D_MONTAGNE, x, y, largeur, hauteur, hasard01(l, c, 154));
                }
            }
        }
    }
}

/* Le sol, la mini-carte et le décor sont calculés une fois par réserve : on garde une copie de la
 * grille pour savoir si la réserve a changé (nouvelle partie sur une réserve aléatoire). */
static t_case grille_preparee[NB_LIGNES][NB_COLONNES];

static void preparer_monde(const t_simulation *sim)
{
    if (monde_pret && memcmp(grille_preparee, sim->grille, sizeof(grille_preparee)) == 0) {
        return;   /* même réserve : déjà prêt */
    }
    liberer_monde();
    memcpy(grille_preparee, sim->grille, sizeof(grille_preparee));
    preparer_sol(sim);
    preparer_decor(sim);
    monde_pret = 1;
}

void liberer_monde(void)
{
    if (monde_pret) {
        UnloadTexture(tex_sol);
        UnloadTexture(tex_eau);
        monde_pret = 0;
    }
}

/* --- Dessins en relief (unités du monde : une case = 32) --- */

static void ombre_douce(float cx, float cy, float rx, float ry)
{
    DrawEllipse((int) cx, (int) cy, rx, ry, Fade(rgb(10, 30, 15), 0.28f));
}

static void arbre_monde(float x, float y, float k, float teinte)
{
    /* 3 teintes de vert possibles, pour que la forêt ne soit pas uniforme */
    Color fonce = rgb(36, 95, 42), moyen = rgb(60, 130, 54);

    if (teinte < 0.33f) {
        fonce = rgb(27, 84, 48);
        moyen = rgb(46, 116, 64);
    } else if (teinte < 0.66f) {
        fonce = rgb(32, 92, 44);
        moyen = rgb(53, 125, 59);
    }
    /* avec la pollution, les arbres jaunissent et brunissent */
    fonce = melanger_couleurs(fonce, rgb(88, 72, 38), 0.85f * pollution_vue);
    moyen = melanger_couleurs(moyen, rgb(140, 118, 60), 0.85f * pollution_vue);

    ombre_douce(x + 6 * k, y + 1.5f * k, 9 * k, 3.5f * k);
    DrawRectangleRec(rect(x - 1.5f * k, y - 7 * k, 3 * k, 8 * k), rgb(110, 78, 50));
    DrawCircleV(point(x, y - 13 * k), 8.5f * k, fonce);
    DrawCircleV(point(x + 3.5f * k, y - 11 * k), 5.5f * k, fonce);
    DrawCircleV(point(x - 1.5f * k, y - 14.5f * k), 6.8f * k, moyen);
    DrawCircleV(point(x - 3.5f * k, y - 17 * k), 2.8f * k, melanger_couleurs(rgb(104, 173, 88), rgb(170, 150, 80),
                                                                         0.7f * pollution_vue));
}

/* Montagne : face éclairée à gauche, face à l'ombre à droite, arête, neige au sommet */
static void montagne_monde(const t_decor *m)
{
    float x = m->x, y = m->y, w = m->a, h = m->b;
    float sx = x + (m->c - 0.5f) * w * 0.25f, sy = y - h, n = 0.3f;
    Vector2 s = {sx, sy}, g = {x - w / 2, y}, mil = {x + w * 0.05f, y}, d = {x + w / 2, y};

    triangle(g, point(sx + h * 0.45f, sy + h * 0.75f), point(x + w / 2 + h * 0.5f, y + 4),
             Fade(rgb(10, 30, 15), 0.22f));                                  /* ombre portée */
    triangle(s, g, mil, rgb(185, 175, 161));                                  /* face éclairée */
    triangle(s, mil, d, rgb(133, 122, 109));                                  /* face à l'ombre */
    ligne(sx, sy, mil.x, mil.y, 0.8f, Fade(rgb(60, 52, 45), 0.35f));          /* arête */
    if (h >= TC * 0.6f) {   /* neige, avec un bord en dents de scie */
        Vector2 g1 = {sx + (g.x - sx) * n, sy + h * n}, d1 = {sx + (d.x - sx) * n, sy + h * n};
        triangle(s, g1, point(sx - w * 0.03f, sy + h * n * 0.8f), rgb(242, 240, 234));
        triangle(s, point(sx - w * 0.03f, sy + h * n * 0.8f), point(sx + w * 0.05f, sy + h * n * 1.05f),
                 rgb(242, 240, 234));
        triangle(s, point(sx + w * 0.05f, sy + h * n * 1.05f), d1, rgb(214, 216, 224));
        triangle(g1, point(g1.x + w * 0.06f, g1.y - h * 0.04f), point(sx - w * 0.03f, sy + h * n * 0.8f),
                 rgb(242, 240, 234));
    }
}

/* Boîte vue de 3/4 : dessus (profondeur d) et face avant (hauteur h) ; (x, y) = coin avant gauche du sol */
static void boite(float x, float y, float w, float d, float h, Color dessus, float rayon)
{
    rect_arrondi(x + w * 0.12f, y - d * 0.2f, w, d * 0.75f, rayon, Fade(rgb(10, 30, 15), 0.25f));
    rect_arrondi(x, y - h - d * 0.5f, w, h + d * 0.5f, rayon, plus_sombre(dessus, 0.72f));
    rect_arrondi(x, y - h - d, w, d, rayon, dessus);
}

static void batiment_monde(t_case terrain, int lig, int col)
{
    float x = col * TC, y = lig * TC, cx = x + TC / 2;

    if (terrain == STATION) {
        float lueur = 0.12f + 0.12f * (0.5f + 0.5f * sinf(temps() * 3.0f));
        DrawEllipse((int) cx, (int) (y + TC / 2), 19, 15, Fade(C_STATION, lueur));
        boite(x + 3.5f, y + 27, 25, 21, 3, C_STATION, 5);
        rect_arrondi(x + 6, y + 6, 20, 15, 3.5f, C_SOCLE);
        triangle(point(cx + 2, y + 7), point(cx - 4, y + 14.5f), point(cx, y + 14.5f), C_STATION);
        triangle(point(cx, y + 12.5f), point(cx - 2, y + 20), point(cx + 4, y + 12.5f), C_STATION);
    } else if (est_centre(terrain)) {
        t_type_dechet t = type_du_centre(terrain);
        boite(x + 2.5f, y + 29, 27, 16, 14, C_TYPE[t], 3);
        rect_arrondi(x + 1.5f, y - 3, 29, 6, 2, plus_sombre(C_TYPE[t], 0.72f));   /* toit */
        texte_c(LETTRE_CENTRE[t], cx, y + 7, 14, 1, WHITE);
    } else if (terrain == MAISON) {
        boite(x + 5, y + 28, 22, 11, 12, C_MUR, 1.5f);
        triangle(point(x + 2, y + 8), point(cx, y - 4), point(x + 30, y + 8), C_TOIT);
        DrawRectangleRec(rect(x + 2, y + 8, 28, 4), C_TOIT);
        DrawRectangleRec(rect(x + 2, y + 10, 28, 2), plus_sombre(C_TOIT, 0.8f));
        DrawRectangleRec(rect(cx - 2.5f, y + 21, 5, 7), C_BOIS);
        DrawRectangleRec(rect(x + 8, y + 19, 3.5f, 3.5f), C_VITRE);
        DrawRectangleRec(rect(x + 20.5f, y + 19, 3.5f, 3.5f), C_VITRE);
    }
}

/* Petites touffes d'herbe, fleurs et buissons, seulement sur l'herbe et seulement à l'écran */
static void herbes_monde(const t_simulation *sim)
{
    int n;

    for (n = 0; n < 1600; n++) {
        float x = hasard01(n, 5, 15) * NB_COLONNES * TC, y = hasard01(n, 6, 16) * NB_LIGNES * TC;
        float k = 0.6f + hasard01(n, 7, 17) * 0.7f;
        int l = (int) (y / TC), c = (int) (x / TC);
        if (sim->grille[l][c] != LIBRE) {
            continue;
        }
        if (n % 9 == 0) {        /* fleur */
            DrawCircleV(point(x, y), 1.5f, couleur_si((n / 9) % 2 == 1, C_FLEUR, C_FLEUR2));
        } else if (n % 23 == 0) { /* buisson */
            ombre_douce(x + 2.5f, y + 2, 4.5f, 2);
            DrawCircleV(point(x, y - 1.5f), 3.5f, rgb(79, 148, 64));
            DrawCircleV(point(x + 3, y - 0.5f), 3, rgb(79, 148, 64));
            DrawCircleV(point(x - 1, y - 3), 1.5f, rgb(108, 179, 84));
        } else {                  /* touffe */
            Color c2 = Fade(rgb(90, 145, 55), 0.8f);
            ligne(x, y, x - 1.5f * k, y - 4 * k, 1.0f, c2);
            ligne(x + 2 * k, y, x + 2 * k, y - 5 * k, 1.0f, c2);
            ligne(x + 4 * k, y, x + 5.5f * k, y - 3.5f * k, 1.0f, c2);
        }
    }
}

static void vagues_monde(const t_simulation *sim)
{
    float t = temps();
    int l, c;

    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            unsigned int h = hasard_case(l, c, 1);
            float o, x, y;
            if (sim->grille[l][c] != EAU || h % 3 == 0) {
                continue;
            }
            o = 3.0f * sinf(t * 1.2f + c * 0.9f + l * 0.6f);
            x = c * TC + 9 + (float) (h % 13) + o;
            y = l * TC + 10 + (float) ((h / 64) % 13);
            ligne(x - 5, y + 1.5f, x, y - 1, 1.3f, Fade(rgb(200, 232, 255), 0.55f + 0.25f * sinf(t * 2 + h)));
            ligne(x, y - 1, x + 5, y + 1.5f, 1.3f, Fade(rgb(200, 232, 255), 0.55f + 0.25f * sinf(t * 2 + h)));
        }
    }
}

/* Pollution : la réserve devient terne et brunâtre (jusqu'à 55 % de voile à 100 % de pollution) */
void voile_pollution(const t_simulation *sim, Rectangle zone)
{
    float p = (float) sim->pollution / POLLUTION_MAX;

    if (p > 0.0f) {
        DrawRectangleRec(zone, Fade(rgb(104, 86, 46), 0.55f * p));   /* jusqu'à 55 % de voile brun */
    }
}

/* Alerte rouge (pollution à 100 %) : la carte clignote en rouge, avec un cadre et un bandeau.
 * Dessinée en dernier, par-dessus tout le reste. */
void alerte_rouge(const t_simulation *sim, Rectangle zone)
{
    float clignote = 0.5f + 0.5f * sinf((float) GetTime() * 6.0f);   /* va et vient entre 0 et 1 */
    float cx = zone.x + zone.width / 2;

    if (pollution_pourcent(sim) == 100) {
        DrawRectangleRec(zone, Fade(rgb(220, 30, 30), 0.08f + 0.14f * clignote));
        DrawRectangleLinesEx(zone, 10, Fade(rgb(230, 40, 40), 0.5f + 0.5f * clignote));
        rect_arrondi(cx - 300, zone.y + 22, 600, 52, 14, Fade(rgb(200, 24, 32), 0.92f));
        texte_c("ALERTE ROUGE : pollution 100 %", cx, zone.y + 40, 28, 1, WHITE);
        texte_c("Ramassez les déchets au sol, vite !", cx, zone.y + 62, 17, 0, rgb(255, 220, 220));
    }
}

/* L'eau devient trouble et verdâtre avec la pollution : on redessine la forme des lacs, teintée */
static void eau_polluee(void)
{
    if (pollution_vue > 0.0f) {
        DrawTexturePro(tex_eau, rect(0, 0, (float) tex_eau.width, (float) tex_eau.height),
                       rect(0, 0, NB_COLONNES * TC, NB_LIGNES * TC), point(0, 0), 0.0f,
                       Fade(rgb(96, 110, 52), 0.65f * pollution_vue));
    }
}

/* Tache de terre morte autour d'un déchet repéré qui pollue (elle grandit avec le temps passé au sol) */
static void tache_pollution(const t_dechet *w, Vector2 p, float k)
{
    float vieux = (float) (w->age - DELAI_POLLUTION) / (2.0f * DELAI_POLLUTION);   /* 0 au début, 1 après 40 s */

    if (vieux > 0.0f) {
        if (vieux > 1.5f) {
            vieux = 1.5f;
        }
        DrawEllipse((int) p.x, (int) (p.y + 4 * k), (12.0f + 16.0f * vieux) * k, (7.0f + 9.0f * vieux) * k,
                    Fade(rgb(92, 66, 36), 0.35f + 0.2f * vieux));
        DrawEllipse((int) p.x, (int) (p.y + 4 * k), (6.0f + 8.0f * vieux) * k, (3.5f + 4.5f * vieux) * k,
                    Fade(rgb(70, 50, 28), 0.35f + 0.2f * vieux));
    }
}

/* Petite fumée grise qui monte au-dessus d'un déchet qui pollue */
static void fumee_pollution(const t_dechet *w, Vector2 p, float k)
{
    int i;
    float phase;

    if (w->age < DELAI_POLLUTION) {
        return;
    }
    for (i = 0; i < 3; i++) {
        phase = temps() * 0.5f + i / 3.0f + w->pos.col * 0.13f;
        phase = phase - (int) phase;   /* garde la partie après la virgule : de 0 à 1, puis recommence */
        DrawCircleV(point(p.x + 3 * k * sinf(phase * 6.0f + i), p.y - (8 + phase * 26) * k), (2.5f + 4.0f * phase) * k,
                    Fade(rgb(80, 80, 76), 0.6f * (1.0f - phase)));
    }
}

static void drone_monde(Vector2 sol, Color couleur, float cap, int vole)
{
    float t = temps();
    float z = nombre_si(vole, 17.0f + 2.0f * sinf(t * 4.0f), 4.0f);   /* hauteur de vol (il flotte un peu) */
    Vector2 c = {sol.x, sol.y - z};
    int i;

    ombre_douce(sol.x + 7, sol.y + 5, 9, 4);                    /* l'ombre reste au sol */
    for (i = 0; i < 4; i++) {
        float a = cap + PI / 4 + i * PI / 2;
        Vector2 r = {c.x + cosf(a) * 10.0f, c.y + sinf(a) * 8.2f};
        float pale = nombre_si(vole, t * 22.0f + i, 0.6f);
        ligne(c.x, c.y, r.x, r.y, 2.0f, C_METAL_FONCE);
        DrawCircleV(r, 5.5f, Fade(WHITE, 0.5f));
        ligne(r.x - cosf(pale) * 5, r.y - sinf(pale) * 5, r.x + cosf(pale) * 5, r.y + sinf(pale) * 5, 1.3f, C_METAL_FONCE);
        DrawCircleV(r, 1.3f, C_METAL_FONCE);
    }
    DrawPoly(point(c.x, c.y + 0.8f), 4, 7.5f, cap * RAD2DEG + 45.0f, plus_sombre(couleur, 0.72f));
    DrawPoly(c, 4, 7.0f, cap * RAD2DEG + 45.0f, couleur);
    DrawCircleV(point(c.x + cosf(cap) * 4.5f, c.y + sinf(cap) * 4.5f), 1.4f, rgb(255, 236, 120));   /* avant */
    DrawCircleV(c, 1.6f, WHITE);
}

/* Coins de sélection autour de l'engin piloté, comme dans Factorio */
static void coins_selection(Vector2 c)
{
    float a = 0.55f + 0.4f * fabsf(sinf(temps() * 3.0f)), s = 15.0f, k = 5.0f;
    Color col = Fade(WHITE, a);
    int i;

    for (i = 0; i < 4; i++) {
        float sx = nombre_si(i % 2 == 1, 1.0f, -1.0f);   /* coin de droite ou de gauche */
        float sy = nombre_si(i / 2 == 1, 1.0f, -1.0f);   /* coin du bas ou du haut */
        float x = c.x + sx * s, y = c.y + 3 + sy * s;
        ligne(x, y, x - sx * k, y, 1.6f, col);
        ligne(x, y, x, y - sy * k, 1.6f, col);
    }
}

/* --- Dessin trié en profondeur --- */

typedef enum { O_DECOR, O_BATIMENT, O_DECHET, O_ROBOT, O_TECHNICIEN } t_type_objet;
typedef struct {
    float y;               /* plus grand = plus bas = dessiné après */
    t_type_objet type;
    int a, b;              /* indice, ou ligne/colonne */
} t_dessin;
static t_dessin dessins[MAX_DESSINS];

/* Ajoute un objet à dessiner à la fin du tableau */
static void ajouter_dessin(int *n, float y, t_type_objet type, int a, int b)
{
    if (*n < MAX_DESSINS) {
        dessins[*n].y = y;
        dessins[*n].type = type;
        dessins[*n].a = a;
        dessins[*n].b = b;
        *n = *n + 1;
    }
}

/* Tri par insertion, du plus haut (y petit) au plus bas (y grand) sur l'écran :
 * on prend chaque objet et on le fait reculer tant que celui d'avant est plus bas que lui. */
static void trier_dessins(int n)
{
    int i, j;
    t_dessin courant;

    for (i = 1; i < n; i++) {
        courant = dessins[i];
        j = i - 1;
        while (j >= 0 && dessins[j].y > courant.y) {
            dessins[j + 1] = dessins[j];
            j--;
        }
        dessins[j + 1] = courant;
    }
}

void dessiner_vue_monde(const t_simulation *sim, t_position *survol)
{
    const t_engin *e = sim->engins;   /* e[DRONE], e[ROBOT], e[DRONE_2], e[ROBOT_2] */
    const t_engin *pilote = &e[sim->engin_actif];
    t_suivi *s[NB_ENGINS + 1] = {NULL};   /* positions affichées (NULL : technicien dans sa maison) */
    Camera2D cm;
    int n = 0, i, l, c;

    pollution_vue = (float) sim->pollution / POLLUTION_MAX;
    preparer_monde(sim);
    for (i = 0; i < NB_ENGINS; i++) {
        s[i] = suivre(i, e[i].pos);
    }
    if (sim->technicien.etat != A_LA_MAISON) {
        s[SUIVI_TECH] = suivre(SUIVI_TECH, sim->technicien.pos);
    } else {
        suivis[SUIVI_TECH].connu = 0;   /* il est dans sa maison */
    }

    /* caméra du monde = caméra de la fenêtre virtuelle, décalée sous le bandeau ;
     * on ne dessine que dans le rectangle de la carte (BeginScissorMode) */
    cm.target = point(0, 0);
    cm.offset = point(camera.offset.x, camera.offset.y + bandeau * camera.zoom);
    cm.rotation = 0.0f;
    cm.zoom = camera.zoom;
    EndMode2D();
    BeginScissorMode((int) camera.offset.x, (int) (camera.offset.y + bandeau * camera.zoom),
                     (int) (LARGEUR_GRILLE * camera.zoom + 1), (int) (HAUTEUR_GRILLE * camera.zoom + 1));
    ClearBackground(rgb(14, 26, 18));
    BeginMode2D(cm);

    /* le sol, puis l'eau qui bouge, les petites herbes et la pollution */
    DrawRectangleRec(rect(0, NB_LIGNES * TC, NB_COLONNES * TC, 6), rgb(28, 54, 36));
    DrawTexturePro(tex_sol, rect(0, 0, (float) tex_sol.width, (float) tex_sol.height),
                   rect(0, 0, NB_COLONNES * TC, NB_LIGNES * TC), point(0, 0), 0.0f, WHITE);
    vagues_monde(sim);
    herbes_monde(sim);
    eau_polluee();
    voile_pollution(sim, rect(0, 0, NB_COLONNES * TC, NB_LIGNES * TC));

    /* case survolée : cadre blanc, ou rouge si l'engin ne peut pas y aller */
    if (survol != NULL) {
        int ok = case_franchissable(sim, survol->lig, survol->col);
        DrawRectangleLinesEx(rect(survol->col * TC + 1, survol->lig * TC + 1, TC - 2, TC - 2), 1.5f,
                             couleur_si(ok, Fade(WHITE, 0.85f), C_BAT_FAIBLE));
    }

    /* trajet prévu : un point par case, et un anneau sur la destination */
    if (pilote->a_destination) {
        t_position p = pilote->pos, suivant;
        Color couleur = couleur_engin(sim->engin_actif);
        Vector2 d;
        int pas;
        for (pas = 0; pas < NB_LIGNES * NB_COLONNES; pas++) {
            suivant = prochain_pas(sim, p, pilote->destination, 0);
            if (meme_position(suivant, p)) break;
            p = suivant;
            DrawCircleV(centre_case(p), 2.6f, Fade(WHITE, 0.85f));
            DrawCircleV(centre_case(p), 1.7f, couleur);
        }
        d = centre_case(pilote->destination);
        DrawRing(d, 7.0f + 1.5f * sinf(temps() * 4), 9.0f + 1.5f * sinf(temps() * 4), 0, 360, 32, couleur);
    }

    /* tout ce qui a du relief, trié de haut en bas */
    for (i = 0; i < nb_decor; i++) {
        ajouter_dessin(&n, decor[i].y, O_DECOR, i, 0);
    }
    for (l = 0; l < NB_LIGNES; l++) {
        for (c = 0; c < NB_COLONNES; c++) {
            t_case t = sim->grille[l][c];
            if (t == STATION) ajouter_dessin(&n, l * TC + 4, O_BATIMENT, l, c);
            else if (t == MAISON || est_centre(t)) ajouter_dessin(&n, (l + 1) * TC - 2, O_BATIMENT, l, c);
        }
    }
    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif && sim->dechets[i].detecte) {
            ajouter_dessin(&n, (sim->dechets[i].pos.lig + 0.5f) * TC + 5, O_DECHET, i, 0);
        }
    }
    for (i = 0; i < NB_ENGINS; i++) {   /* les robots (les drones volent : dessinés à la fin) */
        if (!est_un_drone(&e[i]) && e[i].etat != TRANSPORTE) {
            ajouter_dessin(&n, s[i]->p.y + 9, O_ROBOT, i, 0);
        }
    }
    if (s[SUIVI_TECH] != NULL) ajouter_dessin(&n, s[SUIVI_TECH]->p.y + 7, O_TECHNICIEN, 0, 0);
    trier_dessins(n);

    for (i = 0; i < n; i++) {
        const t_dessin *d = &dessins[i];
        switch (d->type) {
            case O_DECOR:
                if (decor[d->a].type == D_ARBRE) arbre_monde(decor[d->a].x, decor[d->a].y, decor[d->a].a, decor[d->a].b);
                else montagne_monde(&decor[d->a]);
                break;
            case O_BATIMENT:
                batiment_monde(sim->grille[d->a][d->b], d->a, d->b);
                break;
            case O_DECHET: {
                const t_dechet *w = &sim->dechets[d->a];
                Vector2 p = centre_case(w->pos);
                float t = temps() + (float) (w->pos.lig * 3 + w->pos.col);
                tache_pollution(w, p, 1.0f);
                fumee_pollution(w, p, 1.0f);
                DrawEllipse((int) p.x, (int) (p.y + 5), 10.0f + sinf(t * 2.5f), 6.0f, Fade(C_TYPE[w->type], 0.25f));
                ombre_douce(p.x + 2.5f, p.y + 5, 4, 1.8f);
                p.y += sinf(t * 2.0f);
                icone_dechet(p, w->type, 1.0f);
                break;
            }
            case O_ROBOT: {   /* a = ROBOT ou ROBOT_2 */
                const t_engin *r = &e[d->a];
                Vector2 p = s[d->a]->p;
                Color coul = couleur_si(r->etat == EN_PANNE, C_EN_PANNE, couleur_engin(r->type));
                ombre_douce(p.x + 4, p.y + 9, 13, 4.5f);
                dessiner_etat(r, p, 0);
                if (r == pilote && r->etat == OPERATIONNEL) coins_selection(p);
                icone_robot(p, coul, 1.0f, r->charge, s[d->a]->sens);
                break;
            }
            case O_TECHNICIEN: {
                Vector2 p = s[SUIVI_TECH]->p;
                ombre_douce(p.x + 3, p.y + 12, 6, 2.5f);
                if (sim->technicien.etat == RAMENE) {   /* il porte l'engin en panne au-dessus de sa tête */
                    const t_engin *porte = &e[sim->technicien.cible];
                    if (est_un_drone(porte)) drone_monde(point(p.x, p.y - 14), C_EN_PANNE, 0, 0);
                    else icone_robot(point(p.x, p.y - 18), C_EN_PANNE, 0.75f, porte->charge, 1.0f);
                }
                icone_technicien(p, 1.0f, 1);
                break;
            }
        }
    }

    /* les drones volent au-dessus de tout */
    for (i = 0; i < NB_ENGINS; i++) {
        if (est_un_drone(&e[i]) && e[i].etat != TRANSPORTE) {
            dessiner_etat(&e[i], s[i]->p, 0);
            if (&e[i] == pilote && e[i].etat == OPERATIONNEL) {
                coins_selection(point(s[i]->p.x, s[i]->p.y - 12));   /* autour du drone, qui vole */
            }
            drone_monde(s[i]->p, couleur_si(e[i].etat == EN_PANNE, C_EN_PANNE, couleur_engin(e[i].type)),
                        s[i]->cap, e[i].etat == OPERATIONNEL);
        }
    }
    alerte_rouge(sim, rect(0, 0, NB_COLONNES * TC, NB_LIGNES * TC));

    EndMode2D();
    EndScissorMode();
    BeginMode2D(camera);
}
