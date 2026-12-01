/*
 * affichage_raylib.c — Affichage graphique avec raylib (partie IHM, mode graphique)
 *
 * Tout est dessiné avec des formes simples de raylib (rectangles, cercles, anneaux, triangles,
 * lignes) : aucune image externe. Le texte utilise la police Poppins, intégrée au programme
 * (polices.h), pour être net et lisible à toutes les tailles.
 *
 * Fonctions raylib utilisées :
 *   BeginDrawing, EndDrawing, BeginMode2D, EndMode2D, ClearBackground, GetScreenWidth,
 *   GetScreenHeight, GetMousePosition, GetScreenToWorld2D, GetTime, GetFrameTime,
 *   DrawRectangle, DrawRectangleRec, DrawRectangleLinesEx, DrawRectangleRounded,
 *   DrawCircle, DrawCircleV, DrawCircleLines, DrawEllipse, DrawRing, DrawTriangle, DrawLineEx,
 *   LoadFontFromMemory, UnloadFont, GetFontDefault, SetTextureFilter, DrawTextEx, MeasureTextEx, Fade.
 *
 * Les animations (hélices, vagues, clignotements, déplacements fluides) ne dépendent que de
 * l'horloge (GetTime) : elles ne changent rien à la simulation.
 */

#include <stdio.h>
#include <math.h>
#include "raylib.h"
#include "affichage_raylib.h"
#include "polices.h"

/* ---------- Couleurs ---------- */

static const Color C_HERBE        = {148, 200, 98, 255};
static const Color C_HERBE_CLAIRE = {153, 204, 103, 255};
static const Color C_TOUFFE       = {112, 168, 74, 255};
static const Color C_FLEUR        = {250, 250, 236, 255};
static const Color C_FLEUR2       = {255, 214, 90, 255};
static const Color C_SOL_FORET    = {74, 134, 66, 255};
static const Color C_ARBRE_SOMBRE = {30, 88, 46, 255};
static const Color C_ARBRE        = {50, 122, 58, 255};
static const Color C_ARBRE_CLAIR  = {96, 166, 84, 255};
static const Color C_SOL_FALAISE  = {150, 140, 128, 255};
static const Color C_ROCHE_CLAIRE = {190, 180, 168, 255};
static const Color C_ROCHE_SOMBRE = {110, 100, 92, 255};
static const Color C_NEIGE        = {238, 236, 230, 255};
static const Color C_EAU          = {64, 146, 214, 255};
static const Color C_EAU_SOMBRE   = {60, 140, 209, 255};
static const Color C_ECUME        = {178, 220, 252, 255};
static const Color C_STATION      = {255, 204, 51, 255};
static const Color C_SOCLE        = {44, 56, 66, 255};
static const Color C_MUR          = {242, 218, 176, 255};
static const Color C_TOIT         = {196, 82, 60, 255};
static const Color C_BOIS         = {122, 76, 46, 255};
static const Color C_VITRE        = {176, 224, 248, 255};
static const Color C_DRONE        = {45, 104, 232, 255};
static const Color C_ROBOT        = {245, 140, 35, 255};
static const Color C_GILET        = {255, 122, 42, 255};
static const Color C_PEAU         = {240, 196, 140, 255};
static const Color C_PANTALON     = {52, 64, 96, 255};
static const Color C_METAL_FONCE  = {44, 50, 62, 255};
static const Color C_EN_PANNE     = {150, 150, 156, 255};

static const Color C_FOND_ECRAN   = {24, 58, 40, 255};    /* autour de la fenêtre virtuelle (= bandeau) */
static const Color C_VERT_FONCE   = {24, 58, 40, 255};
static const Color C_VERT_MOYEN   = {44, 92, 62, 255};
static const Color C_PANNEAU      = {234, 240, 230, 255};
static const Color C_CARTE        = {255, 255, 255, 255};
static const Color C_TEXTE        = {30, 40, 34, 255};
static const Color C_TEXTE_DOUX   = {108, 120, 112, 255};
static const Color C_TEXTE_CLAIR  = {196, 222, 202, 255};
static const Color C_BAT_OK       = {52, 178, 100, 255};
static const Color C_BAT_MOYEN    = {245, 165, 40, 255};
static const Color C_BAT_FAIBLE   = {229, 72, 77, 255};

/* Plastique, verre, métal */
static const Color C_TYPE[NB_TYPES_DECHETS] = {{255, 192, 0, 255}, {32, 180, 160, 255}, {160, 100, 210, 255}};
static const char *LETTRE_CENTRE[NB_TYPES_DECHETS] = {"P", "V", "M"};
static const char *NOM_TYPE[NB_TYPES_DECHETS] = {"Plastique", "Verre", "Métal"};

/* ---------- Mise à l'échelle de la fenêtre ---------- */

static Camera2D camera = {{0.0f, 0.0f}, {0.0f, 0.0f}, 0.0f, 1.0f};

/* La largeur virtuelle est fixe. Si l'écran est plus haut que la fenêtre virtuelle, on garde toute
 * la largeur et c'est le bandeau du haut qui grandit pour combler : plus de bordure.
 * (Au-delà de BANDEAU_MAX, sur un écran très haut, il reste de petites bandes en haut et en bas.) */
#define BANDEAU_MAX 130
static float bandeau = HAUT_BANDEAU;                /* hauteur réelle du bandeau */
static float hauteur_virtuelle = HAUTEUR_FENETRE;   /* bandeau + carte */

void commencer_dessin(void)
{
    float sw = (float) GetScreenWidth(), sh = (float) GetScreenHeight();
    float zx = sw / LARGEUR_FENETRE, zy = sh / HAUTEUR_FENETRE;

    if (zx <= 0.0f || zy <= 0.0f) {
        zx = zy = 1.0f;
    }
    camera.offset.x = camera.offset.y = 0.0f;
    if (zx <= zy) {             /* écran plus "haut" que la fenêtre virtuelle : toute la largeur */
        camera.zoom = zx;
        bandeau = sh / zx - HAUTEUR_GRILLE;
        if (bandeau > BANDEAU_MAX) {
            bandeau = BANDEAU_MAX;
        }
        hauteur_virtuelle = bandeau + HAUTEUR_GRILLE;
        camera.offset.y = (sh - hauteur_virtuelle * zx) / 2.0f;
    } else {                    /* écran plus large : toute la hauteur, petites bandes sur les côtés */
        camera.zoom = zy;
        bandeau = HAUT_BANDEAU;
        hauteur_virtuelle = HAUTEUR_FENETRE;
        camera.offset.x = (sw - LARGEUR_FENETRE * zy) / 2.0f;
    }

    BeginDrawing();
    ClearBackground(C_FOND_ECRAN);   /* bandes autour, si l'écran n'a pas les mêmes proportions */
    BeginMode2D(camera);
}

void finir_dessin(void)
{
    EndMode2D();
    EndDrawing();
}

void position_souris(int *x, int *y)
{
    Vector2 p = GetScreenToWorld2D(GetMousePosition(), camera);
    *x = (int) floorf(p.x);
    *y = (int) floorf(p.y);
}

/* ---------- Police ---------- */

/* La police est préparée à plusieurs tailles : on prend celle qui évite d'agrandir les lettres
 * (sinon elles deviennent floues). Les tailles sont des hauteurs de ligne, en pixels. */
#define NB_TAILLES 10
static const int TAILLES[NB_TAILLES] = {16, 20, 24, 28, 34, 42, 56, 80, 120, 170};
static Font polices[2][NB_TAILLES];   /* [0] moyenne, [1] grasse */
static int polices_chargees = 0;

void charger_ressources(void)
{
    int codes[191], n = 0, c, g, i;

    for (c = 32; c < 127; c++) codes[n++] = c;     /* ASCII */
    for (c = 160; c < 256; c++) codes[n++] = c;    /* lettres accentuées (é, è, à, ç...) */

    for (g = 0; g < 2; g++) {
        for (i = 0; i < NB_TAILLES; i++) {
            Font f = (g == 0)
                ? LoadFontFromMemory(".ttf", POLICE_MOYENNE, (int) sizeof(POLICE_MOYENNE), TAILLES[i], codes, n)
                : LoadFontFromMemory(".ttf", POLICE_GRASSE, (int) sizeof(POLICE_GRASSE), TAILLES[i], codes, n);
            if (f.texture.id == 0) {
                f = GetFontDefault();   /* au cas où : la police de base de raylib */
            } else {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
            }
            polices[g][i] = f;
        }
    }
    polices_chargees = 1;
}

void liberer_ressources(void)
{
    int g, i;

    if (!polices_chargees) {
        return;
    }
    for (g = 0; g < 2; g++) {
        for (i = 0; i < NB_TAILLES; i++) {
            if (polices[g][i].texture.id != GetFontDefault().texture.id) {
                UnloadFont(polices[g][i]);
            }
        }
    }
    polices_chargees = 0;
}

static Font police(int gras, float taille)
{
    float besoin = taille * camera.zoom;
    int i;

    if (!polices_chargees) {
        return GetFontDefault();
    }
    for (i = 0; i < NB_TAILLES - 1 && TAILLES[i] < besoin; i++) {
    }
    return polices[gras ? 1 : 0][i];
}

static float largeur_texte(const char *s, float taille, int gras)
{
    return MeasureTextEx(police(gras, taille), s, taille, 0.0f).x;
}

/* Texte dont le milieu vertical est en "cy" : aligné à gauche (x), centré (x), ou à droite (x) */
static void texte_g(const char *s, float x, float cy, float taille, int gras, Color c)
{
    DrawTextEx(police(gras, taille), s, (Vector2) {x, cy - taille * 0.5f}, taille, 0.0f, c);
}

static void texte_c(const char *s, float x, float cy, float taille, int gras, Color c)
{
    texte_g(s, x - largeur_texte(s, taille, gras) / 2.0f, cy, taille, gras, c);
}

static void texte_d(const char *s, float x, float cy, float taille, int gras, Color c)
{
    texte_g(s, x - largeur_texte(s, taille, gras), cy, taille, gras, c);
}

/* ---------- Petits outils de dessin ---------- */

static float temps(void) { return (float) GetTime(); }

/* Rectangle aux coins arrondis, rayon en pixels */
static void rect_arrondi(float x, float y, float w, float h, float rayon, Color c)
{
    float plus_petit = (w < h) ? w : h;
    float r = (plus_petit > 0.0f) ? 2.0f * rayon / plus_petit : 0.0f;

    DrawRectangleRounded((Rectangle) {x, y, w, h}, r > 1.0f ? 1.0f : r, 8, c);
}

/* Triangle : raylib veut les sommets dans le sens inverse des aiguilles d'une montre,
 * on remet l'ordre si besoin. */
static void triangle(Vector2 a, Vector2 b, Vector2 c, Color couleur)
{
    float sens = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);

    if (sens > 0.0f) {
        DrawTriangle(a, c, b, couleur);
    } else {
        DrawTriangle(a, b, c, couleur);
    }
}

static void ligne(float x1, float y1, float x2, float y2, float epaisseur, Color c)
{
    DrawLineEx((Vector2) {x1, y1}, (Vector2) {x2, y2}, epaisseur, c);
}

static void ombre(float cx, float cy, float rx, float ry)
{
    DrawEllipse((int) cx, (int) cy, rx, ry, Fade(BLACK, 0.18f));
}

/* Nombre pseudo-aléatoire fixe pour une case : varie le décor sans qu'il bouge d'une image à l'autre */
static unsigned int hasard_case(int lig, int col, unsigned int sel)
{
    unsigned int h = (unsigned int) lig * 73856093u ^ (unsigned int) col * 19349663u ^ sel * 83492791u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return h;
}

/* ---------- Coordonnées ---------- */

static float ecran_x(int col) { return (float) (col * TAILLE_CASE); }
static float ecran_y(int lig) { return bandeau + (float) (lig * TAILLE_CASE); }

static Vector2 centre_case(t_position p)
{
    return (Vector2) {ecran_x(p.col) + TAILLE_CASE / 2.0f, ecran_y(p.lig) + TAILLE_CASE / 2.0f};
}

int souris_vers_case(int x, int y, t_position *p)
{
    int lig, col;

    if (p == NULL || x < 0 || y < bandeau || x >= LARGEUR_GRILLE) {
        return 0;
    }
    lig = (int) ((y - bandeau) / TAILLE_CASE);
    col = x / TAILLE_CASE;
    if (!est_dans_grille(lig, col)) {
        return 0;
    }
    p->lig = lig;
    p->col = col;
    return 1;
}

/* Déplacements fluides : la simulation fait sauter les engins de case en case,
 * l'affichage les fait glisser doucement vers leur nouvelle case. */
enum { SUIVI_DRONE, SUIVI_ROBOT, SUIVI_TECH, NB_SUIVIS };
static Vector2 pos_affichee[NB_SUIVIS];
static int pos_connue[NB_SUIVIS] = {0, 0, 0};

static Vector2 position_fluide(int qui, t_position case_reelle)
{
    Vector2 cible = centre_case(case_reelle);
    Vector2 *p = &pos_affichee[qui];
    float dx = cible.x - p->x, dy = cible.y - p->y;
    float k = GetFrameTime() * 16.0f;

    /* première fois, ou saut trop grand (nouvelle partie) : on y va directement */
    if (!pos_connue[qui] || dx * dx + dy * dy > (3.0f * TAILLE_CASE) * (3.0f * TAILLE_CASE)) {
        *p = cible;
        pos_connue[qui] = 1;
        return *p;
    }
    if (k > 1.0f) {
        k = 1.0f;
    }
    p->x += dx * k;
    p->y += dy * k;
    return *p;
}

/* ---------- Terrain ---------- */

/* 1re couche : le sol de chaque case */
static void dessiner_sol(t_case terrain, int lig, int col)
{
    float x = ecran_x(col), y = ecran_y(lig);
    unsigned int h = hasard_case(lig, col, 1);

    switch (terrain) {
        case FORET:   DrawRectangleRec((Rectangle) {x, y, TAILLE_CASE, TAILLE_CASE}, C_SOL_FORET); break;
        case FALAISE: DrawRectangleRec((Rectangle) {x, y, TAILLE_CASE, TAILLE_CASE}, C_SOL_FALAISE); break;
        case EAU:
            DrawRectangleRec((Rectangle) {x, y, TAILLE_CASE, TAILLE_CASE}, (h % 3 == 0) ? C_EAU_SOMBRE : C_EAU);
            break;
        default:
            DrawRectangleRec((Rectangle) {x, y, TAILLE_CASE, TAILLE_CASE}, (h % 4 == 0) ? C_HERBE_CLAIRE : C_HERBE);
            break;
    }
}

static void dessiner_herbe(float x, float y, unsigned int h)
{
    float tx = x + 6 + (float) (h % 18), ty = y + 10 + (float) ((h >> 5) % 16);

    /* petite touffe */
    ligne(tx, ty, tx - 2, ty - 5, 1.5f, C_TOUFFE);
    ligne(tx + 2, ty, tx + 2, ty - 6, 1.5f, C_TOUFFE);
    ligne(tx + 4, ty, tx + 6, ty - 4, 1.5f, C_TOUFFE);
    /* une fleur de temps en temps */
    if ((h >> 9) % 7 == 0) {
        float fx = x + 4 + (float) ((h >> 12) % 24), fy = y + 4 + (float) ((h >> 17) % 24);
        DrawCircleV((Vector2) {fx, fy}, 2.2f, ((h >> 20) % 2) ? C_FLEUR : C_FLEUR2);
    }
}

static void dessiner_arbre(float cx, float cy, float r)
{
    ombre(cx + 2, cy + r * 0.8f, r * 1.05f, r * 0.45f);
    DrawCircleV((Vector2) {cx, cy}, r, C_ARBRE_SOMBRE);
    DrawCircleV((Vector2) {cx - r * 0.15f, cy - r * 0.15f}, r * 0.78f, C_ARBRE);
    DrawCircleV((Vector2) {cx - r * 0.38f, cy - r * 0.4f}, r * 0.32f, C_ARBRE_CLAIR);
}

static void dessiner_montagne(float x, float y, unsigned int h)
{
    float j = (float) (h % 7) - 3.0f;
    Vector2 sommet = {x + 16 + j, y + 3};
    Vector2 gauche = {x + 1, y + 29}, milieu = {x + 18 + j * 0.5f, y + 29}, droite = {x + 31, y + 29};

    triangle(sommet, gauche, milieu, C_ROCHE_CLAIRE);
    triangle(sommet, milieu, droite, C_ROCHE_SOMBRE);
    /* neige au sommet */
    triangle(sommet, (Vector2) {sommet.x - 5, sommet.y + 8}, (Vector2) {sommet.x + 4.5f, sommet.y + 8}, C_NEIGE);
    if ((h >> 4) % 3 == 0) {
        DrawCircleV((Vector2) {x + 26, y + 25}, 3.0f, C_ROCHE_SOMBRE);
    }
}

static void dessiner_vagues(float x, float y, int lig, int col, unsigned int h)
{
    float t = temps();
    float o = 3.0f * sinf(t * 1.4f + col * 0.9f + lig * 0.6f);
    float vx = x + 4 + (float) (h % 12), vy = y + 8 + (float) ((h >> 6) % 16);

    if (h % 3 == 0) {
        return;   /* pas de vague partout : l'eau a l'air plus naturelle */
    }
    /* petite vague en "v" aplati qui va et vient */
    ligne(vx + o, vy, vx + 5 + o, vy - 2, 2.0f, Fade(C_ECUME, 0.7f));
    ligne(vx + 5 + o, vy - 2, vx + 10 + o, vy, 2.0f, Fade(C_ECUME, 0.7f));
}

static void dessiner_station(float x, float y)
{
    float cx = x + 16, cy = y + 16;
    float lueur = 0.18f + 0.12f * sinf(temps() * 3.0f);

    DrawCircleV((Vector2) {cx, cy}, 18.0f, Fade(C_STATION, lueur));
    rect_arrondi(x + 3, y + 3, 26, 26, 7, C_STATION);
    rect_arrondi(x + 5.5f, y + 5.5f, 21, 21, 5, C_SOCLE);
    /* éclair */
    triangle((Vector2) {cx + 3, y + 7}, (Vector2) {cx - 6, cy + 2}, (Vector2) {cx + 1, cy + 2}, C_STATION);
    triangle((Vector2) {cx - 1, cy - 2}, (Vector2) {cx - 3, y + 25}, (Vector2) {cx + 6, cy - 2}, C_STATION);
}

static void dessiner_maison(float x, float y)
{
    ombre(x + 17, y + 28, 14, 3.5f);
    DrawRectangleRec((Rectangle) {x + 22, y + 5, 4, 8}, C_BOIS);                  /* cheminée */
    DrawRectangleRec((Rectangle) {x + 6, y + 14, 20, 14}, C_MUR);                 /* murs */
    triangle((Vector2) {x + 2, y + 15}, (Vector2) {x + 16, y + 3}, (Vector2) {x + 30, y + 15}, C_TOIT);
    DrawRectangleRec((Rectangle) {x + 14, y + 19, 5, 9}, C_BOIS);                 /* porte */
    DrawRectangleRec((Rectangle) {x + 8, y + 18, 4, 4}, C_VITRE);                 /* fenêtres */
    DrawRectangleRec((Rectangle) {x + 21, y + 18, 4, 4}, C_VITRE);
}

static Color plus_sombre(Color c, float k)
{
    return (Color) {(unsigned char) (c.r * k), (unsigned char) (c.g * k), (unsigned char) (c.b * k), c.a};
}

static void dessiner_centre(float x, float y, t_type_dechet type)
{
    Color c = C_TYPE[type];

    ombre(x + 17, y + 29, 14, 3.5f);
    rect_arrondi(x + 2, y + 6, 28, 23, 5, c);
    rect_arrondi(x + 1, y + 3, 30, 8, 3, plus_sombre(c, 0.72f));   /* toit */
    texte_c(LETTRE_CENTRE[type], x + 16, y + 19, 22, 1, WHITE);
}

/* 2e couche : le décor, qui peut déborder un peu sur les cases voisines */
static void dessiner_decor(t_case terrain, int lig, int col)
{
    float x = ecran_x(col), y = ecran_y(lig);
    unsigned int h = hasard_case(lig, col, 2);

    switch (terrain) {
        case LIBRE:
            if (h % 3 == 0) {
                dessiner_herbe(x, y, h);
            }
            break;
        case FORET:
            dessiner_arbre(x + 10 + (float) (h % 5), y + 11 + (float) ((h >> 4) % 4), 8.5f);
            dessiner_arbre(x + 21 - (float) ((h >> 8) % 4), y + 21 + (float) ((h >> 12) % 4), 7.5f);
            break;
        case FALAISE: dessiner_montagne(x, y, h); break;
        case EAU:     dessiner_vagues(x, y, lig, col, h); break;
        case STATION: dessiner_station(x, y); break;
        case MAISON:  dessiner_maison(x, y); break;
        case CENTRE_PLASTIQUE:
        case CENTRE_VERRE:
        case CENTRE_METAL:
            dessiner_centre(x, y, type_du_centre(terrain));
            break;
        default:
            break;
    }
}

/* ---------- Déchets ---------- */

/* Petite icône de déchet centrée en c ; k = échelle (1 = taille normale) */
static void icone_dechet(Vector2 c, t_type_dechet type, float k)
{
    Color col = C_TYPE[type], contour = Fade(C_METAL_FONCE, 0.55f);

    switch (type) {
        case PLASTIQUE:   /* bouteille */
            rect_arrondi(c.x - 5 * k, c.y - 6 * k, 10 * k, 13 * k, 3 * k, contour);
            rect_arrondi(c.x - 4 * k, c.y - 5 * k, 8 * k, 11 * k, 2.5f * k, col);
            DrawRectangleRec((Rectangle) {c.x - 2 * k, c.y - 8 * k, 4 * k, 3 * k}, col);
            DrawRectangleRec((Rectangle) {c.x - 2.5f * k, c.y - 10 * k, 5 * k, 2.5f * k}, plus_sombre(col, 0.7f));
            ligne(c.x - 1.5f * k, c.y - 3 * k, c.x - 1.5f * k, c.y + 3 * k, 1.2f * k, Fade(WHITE, 0.6f));
            break;
        case VERRE:       /* bocal */
            rect_arrondi(c.x - 6 * k, c.y - 5 * k, 12 * k, 12 * k, 3.5f * k, contour);
            rect_arrondi(c.x - 5 * k, c.y - 4 * k, 10 * k, 10 * k, 3 * k, col);
            rect_arrondi(c.x - 5.5f * k, c.y - 7.5f * k, 11 * k, 3.5f * k, 1 * k, (Color) {150, 160, 170, 255});
            ligne(c.x - 2.5f * k, c.y - 2 * k, c.x - 2.5f * k, c.y + 3 * k, 1.5f * k, Fade(WHITE, 0.65f));
            break;
        default:          /* canette */
            rect_arrondi(c.x - 5.5f * k, c.y - 7 * k, 11 * k, 14 * k, 2 * k, contour);
            DrawRectangleRec((Rectangle) {c.x - 4.5f * k, c.y - 6 * k, 9 * k, 12 * k}, col);
            DrawEllipse((int) c.x, (int) (c.y - 6 * k), 4.5f * k, 1.6f * k, (Color) {220, 220, 228, 255});
            ligne(c.x - 4.5f * k, c.y + 2 * k, c.x + 4.5f * k, c.y + 2 * k, 1.2f * k, plus_sombre(col, 0.7f));
            break;
    }
}

static void dessiner_dechet(const t_dechet *d)
{
    Vector2 c = centre_case(d->pos);
    float t = temps() + (float) (d->pos.lig * 3 + d->pos.col);

    DrawCircleV(c, 11.0f + 1.5f * sinf(t * 2.5f), Fade(C_TYPE[d->type], 0.25f));
    c.y += 1.0f * sinf(t * 2.0f);
    icone_dechet(c, d->type, 1.0f);
}

/* ---------- Engins et technicien ---------- */

/* Drone centré en c, k = échelle. Les hélices tournent s'il vole. */
static void icone_drone(Vector2 c, Color couleur, float k, int helices_tournent)
{
    float angle = helices_tournent ? temps() * 22.0f : 0.6f;
    int i;

    ligne(c.x - 9 * k, c.y - 9 * k, c.x + 9 * k, c.y + 9 * k, 3 * k, C_METAL_FONCE);
    ligne(c.x - 9 * k, c.y + 9 * k, c.x + 9 * k, c.y - 9 * k, 3 * k, C_METAL_FONCE);
    for (i = 0; i < 4; i++) {
        float rx = c.x + ((i % 2) ? 9.0f : -9.0f) * k, ry = c.y + ((i / 2) ? 9.0f : -9.0f) * k;
        float a = angle + i * 0.8f, dx = cosf(a) * 6.0f * k, dy = sinf(a) * 6.0f * k;
        DrawCircleV((Vector2) {rx, ry}, 6.0f * k, Fade(WHITE, 0.45f));
        ligne(rx - dx, ry - dy, rx + dx, ry + dy, 2.0f * k, C_METAL_FONCE);
        DrawCircleV((Vector2) {rx, ry}, 1.6f * k, C_METAL_FONCE);
    }
    rect_arrondi(c.x - 6.5f * k, c.y - 6.5f * k, 13 * k, 13 * k, 4 * k, couleur);
    DrawCircleV(c, 2.2f * k, WHITE);
}

/* Robot centré en c ; charge = déchets transportés par type (ou NULL) */
static void icone_robot(Vector2 c, Color couleur, float k, const int *charge)
{
    int t, n, slot = 0;

    for (n = -1; n <= 1; n++) {   /* roues */
        DrawCircleV((Vector2) {c.x + n * 8.0f * k, c.y + 7 * k}, 3.8f * k, C_METAL_FONCE);
        DrawCircleV((Vector2) {c.x + n * 8.0f * k, c.y + 7 * k}, 1.5f * k, (Color) {150, 156, 166, 255});
    }
    rect_arrondi(c.x - 12 * k, c.y - 5 * k, 24 * k, 12 * k, 3.5f * k, couleur);
    rect_arrondi(c.x - 11 * k, c.y - 12 * k, 9 * k, 8 * k, 2 * k, plus_sombre(couleur, 0.78f));  /* cabine */
    DrawRectangleRec((Rectangle) {c.x - 9.5f * k, c.y - 10.5f * k, 6 * k, 4 * k}, C_VITRE);
    rect_arrondi(c.x - 0.5f * k, c.y - 10 * k, 12 * k, 6 * k, 1.5f * k, C_METAL_FONCE);           /* benne */
    if (charge != NULL) {
        for (t = 0; t < NB_TYPES_DECHETS; t++) {
            for (n = 0; n < charge[t] && slot < CAPACITE_ROBOT; n++, slot++) {
                DrawCircleV((Vector2) {c.x + (2.5f + slot * 3.5f) * k, c.y - 9 * k}, 2.0f * k, C_TYPE[t]);
            }
        }
    }
}

/* Technicien centré en c ; marche = jambes animées */
static void icone_technicien(Vector2 c, float k, int marche)
{
    float pas = marche ? 2.5f * sinf(temps() * 12.0f) : 0.0f;

    ligne(c.x - 2 * k, c.y + 4 * k, c.x - 3 * k + pas * k, c.y + 12 * k, 2.6f * k, C_PANTALON);
    ligne(c.x + 2 * k, c.y + 4 * k, c.x + 3 * k - pas * k, c.y + 12 * k, 2.6f * k, C_PANTALON);
    ligne(c.x - 5 * k, c.y - 2 * k, c.x - 7 * k, c.y + 5 * k, 2.4f * k, C_GILET);
    ligne(c.x + 5 * k, c.y - 2 * k, c.x + 7 * k, c.y + 5 * k, 2.4f * k, C_GILET);
    rect_arrondi(c.x - 5 * k, c.y - 4 * k, 10 * k, 10 * k, 3 * k, C_GILET);
    ligne(c.x - 5 * k, c.y + 1 * k, c.x + 5 * k, c.y + 1 * k, 1.5f * k, (Color) {255, 236, 120, 255});
    DrawCircleV((Vector2) {c.x, c.y - 8 * k}, 4.4f * k, C_PEAU);
    rect_arrondi(c.x - 4.6f * k, c.y - 13.5f * k, 9.2f * k, 4.5f * k, 2 * k, C_DRONE);           /* casquette */
    DrawRectangleRec((Rectangle) {c.x - 1 * k, c.y - 10.5f * k, 6.5f * k, 1.6f * k}, C_DRONE);
}

/* Anneau qui montre l'état : pulsation blanche = piloté, rouge = panne, arc vert = recharge */
static void dessiner_etat(const t_engin *engin, Vector2 c, int pilote)
{
    float t = temps();

    if (engin->etat == EN_PANNE) {
        float a = 0.5f + 0.5f * sinf(t * 8.0f);
        DrawRing(c, 15.0f, 18.0f, 0.0f, 360.0f, 40, Fade(C_BAT_FAIBLE, 0.4f + 0.6f * a));
        DrawCircleV((Vector2) {c.x + 13, c.y - 13}, 7.0f, C_BAT_FAIBLE);
        texte_c("!", c.x + 13, c.y - 13, 16, 1, WHITE);
    } else if (engin->etat == EN_RECHARGE) {
        float part = (float) (engin->duree_recharge - engin->temps_recharge) / (float) engin->duree_recharge;
        DrawRing(c, 15.0f, 18.0f, 0.0f, 360.0f, 40, Fade(BLACK, 0.25f));
        DrawRing(c, 15.0f, 18.0f, -90.0f, -90.0f + 360.0f * part, 40, C_BAT_OK);
    } else if (pilote) {
        DrawRing(c, 16.0f, 18.0f, 0.0f, 360.0f, 40, Fade(WHITE, 0.55f + 0.4f * fabsf(sinf(t * 3.0f))));
    }
}

static void dessiner_drone(const t_engin *drone, int pilote)
{
    Vector2 c = position_fluide(SUIVI_DRONE, drone->pos);
    int vole = (drone->etat == OPERATIONNEL);
    Vector2 corps = c;

    if (drone->etat == TRANSPORTE) {
        return;   /* dessiné dans les bras du technicien */
    }
    if (vole) {
        corps.y -= 3.0f + 1.5f * sinf(temps() * 4.0f);   /* il flotte au-dessus du sol */
    }
    ombre(c.x + 3, c.y + 11, 10, 3.5f);
    dessiner_etat(drone, c, pilote);
    icone_drone(corps, vole || drone->etat == EN_RECHARGE ? C_DRONE : C_EN_PANNE, 1.0f, vole);
}

static void dessiner_robot(const t_engin *robot, int pilote)
{
    Vector2 c = position_fluide(SUIVI_ROBOT, robot->pos);

    if (robot->etat == TRANSPORTE) {
        return;
    }
    ombre(c.x, c.y + 11, 13, 3.5f);
    dessiner_etat(robot, c, pilote);
    icone_robot(c, robot->etat == EN_PANNE ? C_EN_PANNE : C_ROBOT, 1.0f, robot->charge);
}

static void dessiner_technicien(const t_simulation *sim)
{
    const t_technicien *tech = &sim->technicien;
    Vector2 c;

    if (tech->etat == A_LA_MAISON) {
        pos_connue[SUIVI_TECH] = 0;   /* il est dans sa maison */
        return;
    }
    c = position_fluide(SUIVI_TECH, tech->pos);
    ombre(c.x, c.y + 12, 8, 3);
    if (tech->etat == RAMENE) {   /* il porte l'engin en panne au-dessus de sa tête */
        Vector2 e = {c.x, c.y - 16};
        if (tech->cible == DRONE) {
            icone_drone(e, C_EN_PANNE, 0.75f, 0);
        } else {
            icone_robot(e, C_EN_PANNE, 0.75f, sim->robot.charge);
        }
    }
    icone_technicien(c, 1.0f, 1);
}

/* Trajet prévu de l'engin piloté : pointillés jusqu'à la destination */
static void dessiner_trajet(const t_simulation *sim, const t_engin *engin, Color couleur)
{
    t_position p = engin->pos, suivant;
    Vector2 c;
    float t = temps();
    int pas;

    if (!engin->a_destination) {
        return;
    }
    for (pas = 0; pas < NB_LIGNES * NB_COLONNES; pas++) {
        suivant = prochain_pas(sim, p, engin->destination, 0);
        if (suivant.lig == p.lig && suivant.col == p.col) {
            break;
        }
        p = suivant;
        DrawCircleV(centre_case(p), 3.0f, Fade(WHITE, 0.85f));
        DrawCircleV(centre_case(p), 2.0f, couleur);
    }
    c = centre_case(engin->destination);
    DrawRing(c, 9.0f + 2.0f * sinf(t * 4.0f), 11.5f + 2.0f * sinf(t * 4.0f), 0.0f, 360.0f, 32, couleur);
    ligne(c.x - 4, c.y - 4, c.x + 4, c.y + 4, 2.5f, couleur);
    ligne(c.x - 4, c.y + 4, c.x + 4, c.y - 4, 2.5f, couleur);
}

/* ---------- Bandeau, message et panneau ---------- */

static void logo(Vector2 c, float r)
{
    int i;

    DrawCircleV(c, r, (Color) {76, 170, 96, 255});
    for (i = 0; i < 3; i++) {   /* trois flèches qui tournent : le recyclage */
        float a = temps() * 30.0f + i * 120.0f;
        float rad = (a + 95.0f) * DEG2RAD;
        DrawRing(c, r * 0.42f, r * 0.62f, a, a + 85.0f, 12, WHITE);
        triangle((Vector2) {c.x + cosf(rad) * r * 0.30f, c.y + sinf(rad) * r * 0.30f},
                 (Vector2) {c.x + cosf(rad) * r * 0.74f, c.y + sinf(rad) * r * 0.74f},
                 (Vector2) {c.x + cosf(rad + 0.45f) * r * 0.52f, c.y + sinf(rad + 0.45f) * r * 0.52f}, WHITE);
    }
}

static void pastille(float x_droite, float cy, const char *s, float taille, Color fond, Color encre, float *x_gauche)
{
    float w = largeur_texte(s, taille, 1) + 28;

    rect_arrondi(x_droite - w, cy - 17, w, 34, 17, fond);
    texte_c(s, x_droite - w / 2, cy, taille, 1, encre);
    if (x_gauche != NULL) {
        *x_gauche = x_droite - w;
    }
}

static void dessiner_bandeau(const t_simulation *sim)
{
    char texte[48];
    int secondes = sim->stats.nb_ticks / TICKS_PAR_SECONDE;
    float x, cy = bandeau / 2.0f, k = bandeau / HAUT_BANDEAU;

    if (k > 1.4f) {
        k = 1.4f;   /* le titre grandit un peu avec le bandeau */
    }
    DrawRectangleRec((Rectangle) {0, 0, LARGEUR_FENETRE, bandeau}, C_VERT_FONCE);
    logo((Vector2) {18 + 16 * k, cy}, 18 * k);
    texte_g("EcoBots", 26 + 36 * k, cy, 36 * k, 1, WHITE);
    texte_g("Protection d'une réserve naturelle", 32 + 36 * k + largeur_texte("EcoBots", 36 * k, 1), cy + 2,
            22 * k, 0, C_TEXTE_CLAIR);

    snprintf(texte, sizeof(texte), "%02d:%02d", secondes / 60, secondes % 60);
    pastille(LARGEUR_FENETRE - 18, cy, texte, 26, C_VERT_MOYEN, WHITE, &x);
    snprintf(texte, sizeof(texte), "Pilote : %s", sim->engin_actif == DRONE ? "drone" : "robot");
    pastille(x - 10, cy, texte, 22, sim->engin_actif == DRONE ? C_DRONE : C_ROBOT, WHITE, NULL);
}

static void carte(float x, float y, float w, float h)
{
    rect_arrondi(x, y + 2, w, h, 12, Fade(BLACK, 0.06f));
    rect_arrondi(x, y, w, h, 12, C_CARTE);
}

static Color couleur_batterie(int batterie)
{
    if (batterie <= SEUIL_BATTERIE_FAIBLE) return C_BAT_FAIBLE;
    if (batterie <= 50) return C_BAT_MOYEN;
    return C_BAT_OK;
}

/* Une ligne "engin" du panneau (56 px de haut) : icône, nom, état, jauge de batterie */
static void ligne_engin(float x, float y, float w, const t_engin *engin, int pilote, int est_drone)
{
    char texte[48];
    Color accent = est_drone ? C_DRONE : C_ROBOT;
    float bx = x + 54, bw = w - 54 - 72;
    int b = engin->batterie, hors_service = (engin->etat == EN_PANNE || engin->etat == TRANSPORTE);

    if (pilote) {
        rect_arrondi(x + 6, y, w - 12, 56, 10, Fade(accent, 0.10f));
        rect_arrondi(x + 6, y + 9, 4, 38, 2, accent);
    }
    if (est_drone) {
        icone_drone((Vector2) {x + 31, y + 28}, hors_service ? C_EN_PANNE : C_DRONE, 0.85f, engin->etat == OPERATIONNEL);
    } else {
        icone_robot((Vector2) {x + 31, y + 30}, hors_service ? C_EN_PANNE : C_ROBOT, 0.9f, engin->charge);
    }
    texte_g(est_drone ? "Drone" : "Robot", bx, y + 16, 24, 1, C_TEXTE);

    /* état, à droite du nom */
    switch (engin->etat) {
        case EN_RECHARGE:
            snprintf(texte, sizeof(texte), "Recharge · %d,%d s", engin->temps_recharge / TICKS_PAR_SECONDE,
                     engin->temps_recharge % TICKS_PAR_SECONDE);
            texte_g(texte, bx + 80, y + 17, 19, 1, C_BAT_OK);
            break;
        case EN_PANNE:   texte_g("En panne", bx + 80, y + 17, 19, 1, C_BAT_FAIBLE); break;
        case TRANSPORTE: texte_g("Ramené", bx + 80, y + 17, 19, 1, C_BAT_FAIBLE); break;
        default:
            if (pilote) {
                texte_g("piloté", bx + 80, y + 17, 19, 1, accent);
            }
            break;
    }

    /* jauge */
    rect_arrondi(bx, y + 34, bw, 11, 5.5f, (Color) {226, 232, 224, 255});
    if (b > 0) {
        float plein = bw * b / BATTERIE_MAX;
        rect_arrondi(bx, y + 34, plein < 11 ? 11 : plein, 11, 5.5f, couleur_batterie(b));
    }
    snprintf(texte, sizeof(texte), "%d %%", b);
    texte_d(texte, x + w - 14, y + 39, 23, 1, b <= SEUIL_BATTERIE_FAIBLE ? C_BAT_FAIBLE : C_TEXTE);
}

/* Touche de clavier dessinée, suivie de sa description */
static void touche(float x, float cy, const char *s, float x_texte, const char *description)
{
    float w = largeur_texte(s, 17, 1) + 14;

    rect_arrondi(x, cy - 11, w, 24, 6, (Color) {200, 208, 198, 255});
    rect_arrondi(x, cy - 12, w, 22, 6, (Color) {244, 246, 242, 255});
    texte_c(s, x + w / 2, cy - 1, 17, 1, C_TEXTE);
    texte_g(description, x_texte, cy, 18, 0, C_TEXTE_DOUX);
}

/* Écrit un texte sur 2 lignes au plus, coupé entre les mots pour tenir dans "largeur" */
static void texte_sur_deux_lignes(const char *s, float x, float cy1, float ecart, float largeur, float taille,
                                  Color c)
{
    char ligne1[TAILLE_MESSAGE], essai[TAILLE_MESSAGE];
    int i, coupe = -1;

    for (i = 0; s[i] != '\0' && i < TAILLE_MESSAGE - 1; i++) {
        if (s[i] == ' ') {
            /* le texte jusqu'à cet espace tient-il sur la ligne ? */
            snprintf(essai, sizeof(essai), "%.*s", i, s);
            if (largeur_texte(essai, taille, 0) > largeur) {
                break;
            }
            coupe = i;
        }
    }
    if (largeur_texte(s, taille, 0) <= largeur || coupe < 0) {
        texte_g(s, x, cy1 + ecart / 2, taille, 0, c);   /* une seule ligne, centrée verticalement */
        return;
    }
    snprintf(ligne1, sizeof(ligne1), "%.*s", coupe, s);
    texte_g(ligne1, x, cy1, taille, 0, c);
    texte_g(s + coupe + 1, x, cy1 + ecart, taille, 0, c);
}

static void dessiner_panneau(const t_simulation *sim)
{
    const t_technicien *tech = &sim->technicien;
    const char *cible = (tech->cible == DRONE) ? "drone" : "robot";
    float x0 = LARGEUR_GRILLE, x = x0 + 12, w = LARGEUR_PANNEAU - 24, y = bandeau + 10, h;
    /* Si le panneau est plus haut que nécessaire, on espace un peu les cartes (et le message prend le reste) */
    float ecart = 10 + (HAUTEUR_GRILLE - (184 + 62 + 146 + 114 + 80) - 60) / 6.0f;
    float colonnes[3];
    char texte[96];
    Color point;
    int t, k, slot;

    if (ecart < 10) ecart = 10;
    if (ecart > 24) ecart = 24;
    DrawRectangleRec((Rectangle) {x0, bandeau, LARGEUR_PANNEAU, HAUTEUR_GRILLE}, C_PANNEAU);

    /* --- Engins --- */
    carte(x, y, w, 184);
    texte_g("Engins", x + 14, y + 20, 26, 1, C_TEXTE);
    ligne_engin(x, y + 36, w, &sim->drone, sim->engin_actif == DRONE, 1);
    ligne_engin(x, y + 96, w, &sim->robot, sim->engin_actif == ROBOT, 0);
    /* benne du robot */
    texte_g("Benne", x + 54, y + 168, 19, 0, C_TEXTE_DOUX);
    for (k = 0; k < CAPACITE_ROBOT; k++) {
        rect_arrondi(x + 112 + k * 30, y + 155, 26, 26, 6, (Color) {236, 240, 234, 255});
    }
    slot = 0;
    for (t = 0; t < NB_TYPES_DECHETS; t++) {
        for (k = 0; k < sim->robot.charge[t] && slot < CAPACITE_ROBOT; k++, slot++) {
            icone_dechet((Vector2) {x + 125 + slot * 30, y + 169}, (t_type_dechet) t, 0.8f);
        }
    }
    snprintf(texte, sizeof(texte), "%d / %d", charge_totale(&sim->robot), CAPACITE_ROBOT);
    texte_d(texte, x + w - 14, y + 168, 22, 1, charge_totale(&sim->robot) == CAPACITE_ROBOT ? C_BAT_MOYEN : C_TEXTE);
    y += 184 + ecart;

    /* --- Technicien --- */
    carte(x, y, w, 62);
    icone_technicien((Vector2) {x + 29, y + 33}, 1.1f, tech->etat != A_LA_MAISON);
    texte_g("Technicien", x + 54, y + 20, 23, 1, C_TEXTE);
    switch (tech->etat) {
        case A_LA_MAISON: snprintf(texte, sizeof(texte), "À la maison, prêt à intervenir"); point = C_BAT_OK; break;
        case VA_CHERCHER: snprintf(texte, sizeof(texte), "Va chercher le %s", cible); point = C_BAT_MOYEN; break;
        case RAMENE:      snprintf(texte, sizeof(texte), "Porte le %s à la station", cible); point = C_BAT_MOYEN; break;
        default:          snprintf(texte, sizeof(texte), "Rentre chez lui"); point = C_BAT_OK; break;
    }
    DrawCircleV((Vector2) {x + 60, y + 44}, 4.5f, point);
    texte_g(texte, x + 71, y + 44, 19, 0, C_TEXTE_DOUX);
    y += 62 + ecart;

    /* --- Déchets --- */
    carte(x, y, w, 146);
    texte_g("Déchets", x + 14, y + 20, 26, 1, C_TEXTE);
    colonnes[0] = x + 178;
    colonnes[1] = x + 240;
    colonnes[2] = x + 300;
    texte_c("Détectés", colonnes[0], y + 42, 16, 0, C_TEXTE_DOUX);
    texte_c("Triés", colonnes[1], y + 42, 16, 0, C_TEXTE_DOUX);
    texte_c("Au sol", colonnes[2], y + 42, 16, 0, C_TEXTE_DOUX);
    for (t = 0; t < NB_TYPES_DECHETS; t++) {
        float ly = y + 64 + t * 22;
        icone_dechet((Vector2) {x + 24, ly}, (t_type_dechet) t, 0.8f);
        texte_g(NOM_TYPE[t], x + 40, ly, 21, 0, C_TEXTE);
        snprintf(texte, sizeof(texte), "%d", sim->stats.nb_detectes[t]);
        texte_c(texte, colonnes[0], ly, 21, 1, C_TEXTE);
        snprintf(texte, sizeof(texte), "%d", sim->stats.nb_collectes[t]);
        texte_c(texte, colonnes[1], ly, 21, 1, C_BAT_OK);
        snprintf(texte, sizeof(texte), "%d", nb_dechets_en_attente_type(sim, (t_type_dechet) t));
        texte_c(texte, colonnes[2], ly, 21, 1, C_TEXTE);
    }
    snprintf(texte, sizeof(texte), "Pannes : %d     Recharges : %d", sim->stats.nb_pannes, sim->stats.nb_recharges);
    texte_g(texte, x + 14, y + 131, 18, 0, C_TEXTE_DOUX);
    y += 146 + ecart;

    /* --- Commandes --- */
    carte(x, y, w, 114);
    texte_g("Commandes", x + 14, y + 20, 26, 1, C_TEXTE);
    touche(x + 14, y + 48, "Clic", x + 80, "y aller");
    touche(x + 14, y + 74, "ZQSD", x + 80, "une case");
    touche(x + 14, y + 100, "F11", x + 80, "plein écran");
    touche(x + 178, y + 48, "Tab", x + 246, "autre engin");
    touche(x + 178, y + 74, "Échap", x + 246, "terminer");
    y += 114 + ecart;

    /* --- Message du moteur, sous les commandes --- */
    h = hauteur_virtuelle - 10 - y;
    carte(x, y, w, h);
    if (h > 110) {   /* assez de place : un titre, puis le message juste dessous */
        texte_g("Message", x + 14, y + 20, 26, 1, C_TEXTE);
        h = 74;
        y += 32;
    }
    DrawCircleV((Vector2) {x + 26, y + h / 2}, 11, C_VERT_MOYEN);
    texte_c("i", x + 26, y + h / 2, 18, 1, WHITE);
    texte_sur_deux_lignes(sim->message, x + 46, y + h / 2 - 12, 24, w - 58, 21, C_TEXTE);
}

/* ---------- Écrans ---------- */

void dessiner_simulation(const t_simulation *sim, int souris_x, int souris_y)
{
    const t_engin *pilote = (sim->engin_actif == DRONE) ? &sim->drone : &sim->robot;
    t_position survol;
    int lig, col, i;

    /* carte : le sol, puis le décor */
    for (lig = 0; lig < NB_LIGNES; lig++) {
        for (col = 0; col < NB_COLONNES; col++) {
            dessiner_sol(sim->grille[lig][col], lig, col);
        }
    }
    for (lig = 0; lig < NB_LIGNES; lig++) {
        for (col = 0; col < NB_COLONNES; col++) {
            dessiner_decor(sim->grille[lig][col], lig, col);
        }
    }
    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif && sim->dechets[i].detecte) {
            dessiner_dechet(&sim->dechets[i]);
        }
    }

    /* case survolée : cadre blanc, ou rouge si l'engin ne peut pas y aller */
    if (souris_vers_case(souris_x, souris_y, &survol)) {
        int ok = case_franchissable(sim, survol.lig, survol.col);
        DrawRectangleLinesEx((Rectangle) {ecran_x(survol.col) + 1, ecran_y(survol.lig) + 1,
                                          TAILLE_CASE - 2, TAILLE_CASE - 2}, 2.5f,
                             ok ? Fade(WHITE, 0.9f) : C_BAT_FAIBLE);
    }

    dessiner_trajet(sim, pilote, sim->engin_actif == DRONE ? C_DRONE : C_ROBOT);
    dessiner_robot(&sim->robot, sim->engin_actif == ROBOT);
    dessiner_technicien(sim);
    dessiner_drone(&sim->drone, sim->engin_actif == DRONE);   /* en dernier : il vole */

    dessiner_bandeau(sim);
    dessiner_panneau(sim);
}

/* Les écrans d'accueil et de bilan sont prévus pour 704 px de haut : on les centre verticalement */
#define HAUTEUR_ACCUEIL 704
static void centrer_accueil(void)
{
    EndMode2D();
    camera.offset.y += (hauteur_virtuelle - HAUTEUR_ACCUEIL) / 2.0f * camera.zoom;
    BeginMode2D(camera);
}

/* Fond des écrans d'accueil et de bilan : vert sombre avec quelques cercles qui dérivent */
static void fond_ecran(void)
{
    float t = temps();
    int i;

    DrawRectangleRec((Rectangle) {0, 0, LARGEUR_FENETRE, hauteur_virtuelle}, C_VERT_FONCE);
    for (i = 0; i < 9; i++) {
        float cx = (float) ((i * 397) % LARGEUR_FENETRE) + 30.0f * sinf(t * 0.3f + i);
        float cy = (float) ((i * 241) % (int) hauteur_virtuelle) + 20.0f * cosf(t * 0.25f + i * 2);
        DrawCircleV((Vector2) {cx, cy}, 60.0f + (float) (i % 4) * 45.0f, Fade(WHITE, 0.035f));
    }
}

static void bouton(float cx, float cy, const char *s)
{
    float w = largeur_texte(s, 34, 1) + 70, p = 1.0f + 0.03f * sinf(temps() * 3.0f);

    rect_arrondi(cx - w * p / 2, cy - 30 * p + 4, w * p, 60 * p, 30 * p, plus_sombre(C_STATION, 0.75f));
    rect_arrondi(cx - w * p / 2, cy - 30 * p, w * p, 60 * p, 30 * p, C_STATION);
    texte_c(s, cx, cy, 34, 1, C_VERT_FONCE);
}

void dessiner_menu(void)
{
    float cx = LARGEUR_FENETRE / 2.0f, y = 296, w = 1040, x = cx - w / 2;
    int i;
    static const char *titres[3] = {"Le drone", "Le robot", "Le technicien"};
    static const char *lignes[3][2] = {
        {"survole la réserve et repère", "les déchets cachés."},
        {"ramasse les déchets (3 au plus)", "et les trie : P, V et M."},
        {"vient chercher à pied un engin", "en panne de batterie."}
    };

    fond_ecran();
    centrer_accueil();
    logo((Vector2) {cx - largeur_texte("EcoBots", 130, 1) / 2 - 62, 140}, 46);
    texte_c("EcoBots", cx + 34, 140, 130, 1, WHITE);
    texte_c("Protection d'une réserve naturelle", cx, 226, 34, 0, C_TEXTE_CLAIR);

    carte(x, y, w, 230);
    for (i = 0; i < 3; i++) {
        float colx = x + w / 6 + i * w / 3;
        Vector2 ic = {colx, y + 62};
        DrawCircleV(ic, 40, (Color) {236, 242, 232, 255});
        if (i == 0) icone_drone(ic, C_DRONE, 2.0f, 1);
        else if (i == 1) icone_robot(ic, C_ROBOT, 1.9f, (int[NB_TYPES_DECHETS]) {1, 1, 1});
        else icone_technicien((Vector2) {ic.x, ic.y + 4}, 2.1f, 0);
        texte_c(titres[i], colx, y + 132, 30, 1, C_TEXTE);
        texte_c(lignes[i][0], colx, y + 168, 21, 0, C_TEXTE_DOUX);
        texte_c(lignes[i][1], colx, y + 194, 21, 0, C_TEXTE_DOUX);
    }
    texte_c("Sur une station de recharge, un engin repart à 100 % : 5 secondes s'il est vide, moins sinon.",
            cx, y + 262, 22, 0, C_TEXTE_CLAIR);

    bouton(cx, 618, "Commencer");
    texte_c("Entrée ou clic pour jouer   ·   F11 : plein écran ou fenêtre   ·   Échap pour quitter",
            cx, 674, 20, 0, C_TEXTE_CLAIR);
}

static void tuile(float x, float y, float w, const char *valeur, const char *legende, Color couleur)
{
    rect_arrondi(x, y, w, 110, 14, (Color) {240, 245, 237, 255});
    texte_c(valeur, x + w / 2, y + 46, 56, 1, couleur);
    texte_c(legende, x + w / 2, y + 88, 20, 0, C_TEXTE_DOUX);
}

void dessiner_bilan(const t_simulation *sim)
{
    char texte[96];
    float cx = LARGEUR_FENETRE / 2.0f, w = 1000, x = cx - w / 2, y = 140, tw = (w - 48 - 3 * 16) / 4;
    int t, secondes = sim->stats.nb_ticks / TICKS_PAR_SECONDE, tries = 0, detectes = 0;

    for (t = 0; t < NB_TYPES_DECHETS; t++) {
        tries += sim->stats.nb_collectes[t];
        detectes += sim->stats.nb_detectes[t];
    }

    fond_ecran();
    centrer_accueil();
    texte_c("Bilan de la simulation", cx, 76, 64, 1, WHITE);

    carte(x, y, w, 420);
    snprintf(texte, sizeof(texte), "%02d:%02d", secondes / 60, secondes % 60);
    tuile(x + 24, y + 24, tw, texte, "durée", C_TEXTE);
    snprintf(texte, sizeof(texte), "%d", sim->stats.nb_apparus);
    tuile(x + 24 + (tw + 16), y + 24, tw, texte, "déchets apparus", C_TEXTE);
    snprintf(texte, sizeof(texte), "%d", tries);
    tuile(x + 24 + 2 * (tw + 16), y + 24, tw, texte, "déchets triés", C_BAT_OK);
    snprintf(texte, sizeof(texte), "%d", sim->stats.nb_pannes);
    tuile(x + 24 + 3 * (tw + 16), y + 24, tw, texte, "pannes", sim->stats.nb_pannes > 0 ? C_BAT_FAIBLE : C_TEXTE);

    texte_c("Détectés", x + 560, y + 172, 20, 0, C_TEXTE_DOUX);
    texte_c("Triés", x + 700, y + 172, 20, 0, C_TEXTE_DOUX);
    texte_c("Restés au sol", x + 860, y + 172, 20, 0, C_TEXTE_DOUX);
    for (t = 0; t < NB_TYPES_DECHETS; t++) {
        float ly = y + 214 + t * 46;
        rect_arrondi(x + 24, ly - 20, w - 48, 40, 10, (t % 2) ? C_CARTE : (Color) {246, 249, 244, 255});
        icone_dechet((Vector2) {x + 64, ly}, (t_type_dechet) t, 1.2f);
        texte_g(NOM_TYPE[t], x + 92, ly, 26, 1, C_TEXTE);
        snprintf(texte, sizeof(texte), "%d", sim->stats.nb_detectes[t]);
        texte_c(texte, x + 560, ly, 26, 1, C_TEXTE);
        snprintf(texte, sizeof(texte), "%d", sim->stats.nb_collectes[t]);
        texte_c(texte, x + 700, ly, 26, 1, C_BAT_OK);
        snprintf(texte, sizeof(texte), "%d", nb_dechets_en_attente_type(sim, (t_type_dechet) t));
        texte_c(texte, x + 860, ly, 26, 1, C_TEXTE);
    }
    snprintf(texte, sizeof(texte), "Recharges : %d     Déchets encore dans le robot : %d     Détectés : %d",
             sim->stats.nb_recharges, charge_totale(&sim->robot), detectes);
    texte_c(texte, cx, y + 384, 21, 0, C_TEXTE_DOUX);

    bouton(cx, 614, "Rejouer");
    texte_c("Entrée pour rejouer   ·   Échap pour quitter", cx, 670, 20, 0, C_TEXTE_CLAIR);
}
