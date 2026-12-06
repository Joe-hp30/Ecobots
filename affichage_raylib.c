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
#include <stdlib.h>
#include <math.h>
#include "raylib.h"
#include "affichage_raylib.h"
#include "polices.h"
#include "son.h"

/* ---------- Petites fonctions pour fabriquer les types de raylib ---------- */

/* Un point (x, y) */
static Vector2 point(float x, float y)
{
    Vector2 p;
    p.x = x;
    p.y = y;
    return p;
}

/* Un rectangle : coin en haut à gauche (x, y), largeur w, hauteur h */
static Rectangle rect(float x, float y, float w, float h)
{
    Rectangle r;
    r.x = x;
    r.y = y;
    r.width = w;
    r.height = h;
    return r;
}

/* Une couleur opaque (rouge, vert, bleu de 0 à 255) */
static Color rgb(int r, int g, int b)
{
    Color c;
    c.r = (unsigned char) r;
    c.g = (unsigned char) g;
    c.b = (unsigned char) b;
    c.a = 255;
    return c;
}

/* Une couleur avec transparence a (0 = invisible, 255 = opaque) */
static Color rgba(int r, int g, int b, int a)
{
    Color c = rgb(r, g, b);
    c.a = (unsigned char) a;
    return c;
}

/* "Si condition, alors si_oui, sinon si_non" : pour choisir une couleur, un texte ou un nombre */
static Color couleur_si(int condition, Color si_oui, Color si_non)
{
    if (condition) {
        return si_oui;
    }
    return si_non;
}

static const char *texte_si(int condition, const char *si_oui, const char *si_non)
{
    if (condition) {
        return si_oui;
    }
    return si_non;
}

static float nombre_si(int condition, float si_oui, float si_non)
{
    if (condition) {
        return si_oui;
    }
    return si_non;
}

/* Mélange deux couleurs : k = 0 donne a, k = 1 donne b */
static Color melanger_couleurs(Color a, Color b, float k)
{
    return rgb((int) (a.r + (b.r - a.r) * k), (int) (a.g + (b.g - a.g) * k), (int) (a.b + (b.b - a.b) * k));
}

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

    for (c = 32; c < 127; c++) {    /* lettres, chiffres et ponctuation (ASCII) */
        codes[n] = c;
        n++;
    }
    for (c = 160; c < 256; c++) {   /* lettres accentuées (é, è, à, ç...) */
        codes[n] = c;
        n++;
    }

    for (g = 0; g < 2; g++) {
        for (i = 0; i < NB_TAILLES; i++) {
            Font f;
            if (g == 0) {
                f = LoadFontFromMemory(".ttf", POLICE_MOYENNE, (int) sizeof(POLICE_MOYENNE), TAILLES[i], codes, n);
            } else {
                f = LoadFontFromMemory(".ttf", POLICE_GRASSE, (int) sizeof(POLICE_GRASSE), TAILLES[i], codes, n);
            }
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

static void liberer_monde(void);

void liberer_ressources(void)
{
    int g, i;

    liberer_monde();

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

static float echelle_texte = 1.0f;   /* > 1 quand on écrit dans la vue du monde (zoomée) */

static Font police(int gras, float taille)
{
    float besoin = taille * camera.zoom * echelle_texte;
    int i;

    if (!polices_chargees) {
        return GetFontDefault();
    }
    for (i = 0; i < NB_TAILLES - 1 && TAILLES[i] < besoin; i++) {
    }
    if (gras) {
        return polices[1][i];
    }
    return polices[0][i];
}

static float largeur_texte(const char *s, float taille, int gras)
{
    return MeasureTextEx(police(gras, taille), s, taille, 0.0f).x;
}

/* Texte dont le milieu vertical est en "cy" : aligné à gauche (x), centré (x), ou à droite (x) */
static void texte_g(const char *s, float x, float cy, float taille, int gras, Color c)
{
    DrawTextEx(police(gras, taille), s, point(x, cy - taille * 0.5f), taille, 0.0f, c);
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
    /* raylib attend un arrondi entre 0 et 1 (1 = demi-cercle sur le plus petit côté) */
    float plus_petit = w;
    float arrondi = 0.0f;

    if (h < w) {
        plus_petit = h;
    }
    if (plus_petit > 0.0f) {
        arrondi = 2.0f * rayon / plus_petit;
    }
    if (arrondi > 1.0f) {
        arrondi = 1.0f;
    }
    DrawRectangleRounded(rect(x, y, w, h), arrondi, 8, c);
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
    DrawLineEx(point(x1, y1), point(x2, y2), epaisseur, c);
}

static void ombre(float cx, float cy, float rx, float ry)
{
    DrawEllipse((int) cx, (int) cy, rx, ry, Fade(BLACK, 0.18f));
}

/* Nombres "au hasard" pour varier le décor (touffes d'herbe, arbres, montagnes...).
 * Le décor ne doit pas bouger d'une image à l'autre : on tire une seule fois au lancement un grand
 * tableau de nombres au hasard, puis chaque case lit toujours la même place dans ce tableau.
 * "sel" permet d'avoir plusieurs nombres différents pour la même case. */
#define TAILLE_HASARD 4096
static int table_hasard[TAILLE_HASARD];
static int table_hasard_prete = 0;

static unsigned int hasard_case(int lig, int col, int sel)
{
    int i;

    if (!table_hasard_prete) {
        for (i = 0; i < TAILLE_HASARD; i++) {
            table_hasard[i] = rand();
        }
        table_hasard_prete = 1;
    }
    i = (lig * 131 + col * 37 + sel * 7919) % TAILLE_HASARD;
    if (i < 0) {
        i = -i;
    }
    return (unsigned int) table_hasard[i];
}

/* L'engin que le joueur pilote en ce moment */
static const t_engin *engin_suivi(const t_simulation *sim)
{
    if (sim->engin_actif == DRONE) {
        return &sim->drone;
    }
    return &sim->robot;
}

/* ---------- Coordonnées ---------- */

static float ecran_x(int col) { return (float) (col * TAILLE_CASE); }
static float ecran_y(int lig) { return bandeau + (float) (lig * TAILLE_CASE); }

static Vector2 centre_case(t_position p)
{
    return point(ecran_x(p.col) + TAILLE_CASE / 2.0f, ecran_y(p.lig) + TAILLE_CASE / 2.0f);
}

static int vue_classique;   /* défini plus bas, avec la vue « Factorio » */
static int souris_vers_case_monde(int x, int y, t_position *p);

int souris_vers_case(int x, int y, t_position *p)
{
    int lig, col;

    if (p != NULL && !vue_classique) {
        return souris_vers_case_monde(x, y, p);
    }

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
    float distance = sqrtf(dx * dx + dy * dy);
    float pas = 5.2f * TAILLE_CASE * GetFrameTime();   /* vitesse constante : environ 5 cases par seconde */

    if (qui == SUIVI_TECH) {
        pas = 3.5f * TAILLE_CASE * GetFrameTime();      /* le technicien marche moins vite */
    }

    /* première fois, ou saut trop grand (nouvelle partie) : on y va directement */
    if (!pos_connue[qui] || distance > 3.0f * TAILLE_CASE) {
        *p = cible;
        pos_connue[qui] = 1;
        return *p;
    }
    if (distance > 1.2f * TAILLE_CASE) {
        pas = pas * 2.0f;   /* en retard : il rattrape */
    }
    if (distance <= pas) {
        *p = cible;
    } else {
        p->x = p->x + dx / distance * pas;
        p->y = p->y + dy / distance * pas;
    }
    return *p;
}

/* ---------- Terrain ---------- */

/* 1re couche : le sol de chaque case */
static void dessiner_sol(t_case terrain, int lig, int col)
{
    float x = ecran_x(col), y = ecran_y(lig);
    unsigned int h = hasard_case(lig, col, 1);

    switch (terrain) {
        case FORET:   DrawRectangleRec(rect(x, y, TAILLE_CASE, TAILLE_CASE), C_SOL_FORET); break;
        case FALAISE: DrawRectangleRec(rect(x, y, TAILLE_CASE, TAILLE_CASE), C_SOL_FALAISE); break;
        case EAU:
            DrawRectangleRec(rect(x, y, TAILLE_CASE, TAILLE_CASE), couleur_si(h % 3 == 0, C_EAU_SOMBRE, C_EAU));
            break;
        default:
            DrawRectangleRec(rect(x, y, TAILLE_CASE, TAILLE_CASE), couleur_si(h % 4 == 0, C_HERBE_CLAIRE, C_HERBE));
            break;
    }
}

static void dessiner_herbe(float x, float y, int lig, int col)
{
    float tx = x + 6 + hasard_case(lig, col, 3) % 18;   /* position de la touffe dans la case */
    float ty = y + 10 + hasard_case(lig, col, 4) % 16;

    /* petite touffe */
    ligne(tx, ty, tx - 2, ty - 5, 1.5f, C_TOUFFE);
    ligne(tx + 2, ty, tx + 2, ty - 6, 1.5f, C_TOUFFE);
    ligne(tx + 4, ty, tx + 6, ty - 4, 1.5f, C_TOUFFE);
    /* une fleur de temps en temps */
    if (hasard_case(lig, col, 5) % 7 == 0) {
        float fx = x + 4 + hasard_case(lig, col, 6) % 24;
        float fy = y + 4 + hasard_case(lig, col, 7) % 24;
        DrawCircleV(point(fx, fy), 2.2f, couleur_si(hasard_case(lig, col, 8) % 2 == 1, C_FLEUR, C_FLEUR2));
    }
}

static void dessiner_arbre(float cx, float cy, float r)
{
    ombre(cx + 2, cy + r * 0.8f, r * 1.05f, r * 0.45f);
    DrawCircleV(point(cx, cy), r, C_ARBRE_SOMBRE);
    DrawCircleV(point(cx - r * 0.15f, cy - r * 0.15f), r * 0.78f, C_ARBRE);
    DrawCircleV(point(cx - r * 0.38f, cy - r * 0.4f), r * 0.32f, C_ARBRE_CLAIR);
}

static void dessiner_montagne(float x, float y, unsigned int h)
{
    float j = (float) (h % 7) - 3.0f;   /* le sommet est un peu décalé, différemment pour chaque case */
    Vector2 sommet = point(x + 16 + j, y + 3);
    Vector2 gauche = point(x + 1, y + 29);
    Vector2 milieu = point(x + 18 + j * 0.5f, y + 29);
    Vector2 droite = point(x + 31, y + 29);

    triangle(sommet, gauche, milieu, C_ROCHE_CLAIRE);
    triangle(sommet, milieu, droite, C_ROCHE_SOMBRE);
    /* neige au sommet */
    triangle(sommet, point(sommet.x - 5, sommet.y + 8), point(sommet.x + 4.5f, sommet.y + 8), C_NEIGE);
    if ((h / 16) % 3 == 0) {
        DrawCircleV(point(x + 26, y + 25), 3.0f, C_ROCHE_SOMBRE);
    }
}

static void dessiner_vagues(float x, float y, int lig, int col, unsigned int h)
{
    float t = temps();
    float o = 3.0f * sinf(t * 1.4f + col * 0.9f + lig * 0.6f);
    float vx = x + 4 + (float) (h % 12);
    float vy = y + 8 + (float) ((h / 64) % 16);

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

    DrawCircleV(point(cx, cy), 18.0f, Fade(C_STATION, lueur));
    rect_arrondi(x + 3, y + 3, 26, 26, 7, C_STATION);
    rect_arrondi(x + 5.5f, y + 5.5f, 21, 21, 5, C_SOCLE);
    /* éclair */
    triangle(point(cx + 3, y + 7), point(cx - 6, cy + 2), point(cx + 1, cy + 2), C_STATION);
    triangle(point(cx - 1, cy - 2), point(cx - 3, y + 25), point(cx + 6, cy - 2), C_STATION);
}

static void dessiner_maison(float x, float y)
{
    ombre(x + 17, y + 28, 14, 3.5f);
    DrawRectangleRec(rect(x + 22, y + 5, 4, 8), C_BOIS);                  /* cheminée */
    DrawRectangleRec(rect(x + 6, y + 14, 20, 14), C_MUR);                 /* murs */
    triangle(point(x + 2, y + 15), point(x + 16, y + 3), point(x + 30, y + 15), C_TOIT);
    DrawRectangleRec(rect(x + 14, y + 19, 5, 9), C_BOIS);                 /* porte */
    DrawRectangleRec(rect(x + 8, y + 18, 4, 4), C_VITRE);                 /* fenêtres */
    DrawRectangleRec(rect(x + 21, y + 18, 4, 4), C_VITRE);
}

static Color plus_sombre(Color c, float k)
{
    return rgba((unsigned char) (c.r * k), (unsigned char) (c.g * k), (unsigned char) (c.b * k), c.a);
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
                dessiner_herbe(x, y, lig, col);
            }
            break;
        case FORET:
            dessiner_arbre(x + 10 + hasard_case(lig, col, 10) % 5, y + 11 + hasard_case(lig, col, 11) % 4, 8.5f);
            dessiner_arbre(x + 21 - hasard_case(lig, col, 12) % 4, y + 21 + hasard_case(lig, col, 13) % 4, 7.5f);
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
            DrawRectangleRec(rect(c.x - 2 * k, c.y - 8 * k, 4 * k, 3 * k), col);
            DrawRectangleRec(rect(c.x - 2.5f * k, c.y - 10 * k, 5 * k, 2.5f * k), plus_sombre(col, 0.7f));
            ligne(c.x - 1.5f * k, c.y - 3 * k, c.x - 1.5f * k, c.y + 3 * k, 1.2f * k, Fade(WHITE, 0.6f));
            break;
        case VERRE:       /* bocal */
            rect_arrondi(c.x - 6 * k, c.y - 5 * k, 12 * k, 12 * k, 3.5f * k, contour);
            rect_arrondi(c.x - 5 * k, c.y - 4 * k, 10 * k, 10 * k, 3 * k, col);
            rect_arrondi(c.x - 5.5f * k, c.y - 7.5f * k, 11 * k, 3.5f * k, 1 * k, rgb(150, 160, 170));
            ligne(c.x - 2.5f * k, c.y - 2 * k, c.x - 2.5f * k, c.y + 3 * k, 1.5f * k, Fade(WHITE, 0.65f));
            break;
        default:          /* canette */
            rect_arrondi(c.x - 5.5f * k, c.y - 7 * k, 11 * k, 14 * k, 2 * k, contour);
            DrawRectangleRec(rect(c.x - 4.5f * k, c.y - 6 * k, 9 * k, 12 * k), col);
            DrawEllipse((int) c.x, (int) (c.y - 6 * k), 4.5f * k, 1.6f * k, rgb(220, 220, 228));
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
    float angle = nombre_si(helices_tournent, temps() * 22.0f, 0.6f);   /* les hélices tournent avec le temps */
    int i;

    ligne(c.x - 9 * k, c.y - 9 * k, c.x + 9 * k, c.y + 9 * k, 3 * k, C_METAL_FONCE);
    ligne(c.x - 9 * k, c.y + 9 * k, c.x + 9 * k, c.y - 9 * k, 3 * k, C_METAL_FONCE);
    for (i = 0; i < 4; i++) {
        float rx = c.x + nombre_si(i % 2 == 1, 9.0f, -9.0f) * k;   /* les 4 coins : gauche/droite... */
        float ry = c.y + nombre_si(i / 2 == 1, 9.0f, -9.0f) * k;   /* ...et haut/bas */
        float a = angle + i * 0.8f, dx = cosf(a) * 6.0f * k, dy = sinf(a) * 6.0f * k;
        DrawCircleV(point(rx, ry), 6.0f * k, Fade(WHITE, 0.45f));
        ligne(rx - dx, ry - dy, rx + dx, ry + dy, 2.0f * k, C_METAL_FONCE);
        DrawCircleV(point(rx, ry), 1.6f * k, C_METAL_FONCE);
    }
    rect_arrondi(c.x - 6.5f * k, c.y - 6.5f * k, 13 * k, 13 * k, 4 * k, couleur);
    DrawCircleV(c, 2.2f * k, WHITE);
}

/* Robot centré en c ; charge = déchets transportés par type (ou NULL) */
/* Bord gauche d'un morceau du robot qui commence à "a" et fait "w" de large (en unités du dessin).
 * Si le robot est retourné (sens = -1), le morceau passe de l'autre côté, comme dans un miroir. */
static float x_robot(float cx, float a, float w, float k, float sens)
{
    if (sens > 0) {
        return cx + a * k;
    }
    return cx - (a + w) * k;
}

/* Robot centré en c ; charge = déchets transportés par type (ou NULL) ;
 * sens = 1 : cabine à gauche (il roule vers la gauche), -1 : retourné (il roule vers la droite) */
static void icone_robot_sens(Vector2 c, Color couleur, float k, const int *charge, float sens)
{
    int t, n, slot = 0;

    for (n = -1; n <= 1; n++) {   /* roues */
        DrawCircleV(point(c.x + n * 8.0f * k, c.y + 7 * k), 3.8f * k, C_METAL_FONCE);
        DrawCircleV(point(c.x + n * 8.0f * k, c.y + 7 * k), 1.5f * k, rgb(150, 156, 166));
    }
    rect_arrondi(c.x - 12 * k, c.y - 5 * k, 24 * k, 12 * k, 3.5f * k, couleur);
    rect_arrondi(x_robot(c.x, -11, 9, k, sens), c.y - 12 * k, 9 * k, 8 * k, 2 * k, plus_sombre(couleur, 0.78f));      /* cabine */
    DrawRectangleRec(rect(x_robot(c.x, -9.5f, 6, k, sens), c.y - 10.5f * k, 6 * k, 4 * k), C_VITRE);
    rect_arrondi(x_robot(c.x, -0.5f, 12, k, sens), c.y - 10 * k, 12 * k, 6 * k, 1.5f * k, C_METAL_FONCE);               /* benne */
    if (charge != NULL) {
        for (t = 0; t < NB_TYPES_DECHETS; t++) {
            for (n = 0; n < charge[t] && slot < CAPACITE_ROBOT; n++, slot++) {
                DrawCircleV(point(c.x + sens * (2.5f + slot * 3.5f) * k, c.y - 9 * k), 2.0f * k, C_TYPE[t]);
            }
        }
    }
}

static void icone_robot(Vector2 c, Color couleur, float k, const int *charge)
{
    icone_robot_sens(c, couleur, k, charge, 1.0f);
}

/* Technicien centré en c ; marche = jambes animées */
static void icone_technicien(Vector2 c, float k, int marche)
{
    float pas = nombre_si(marche, 2.5f * sinf(temps() * 12.0f), 0.0f);   /* les jambes se balancent */

    ligne(c.x - 2 * k, c.y + 4 * k, c.x - 3 * k + pas * k, c.y + 12 * k, 2.6f * k, C_PANTALON);
    ligne(c.x + 2 * k, c.y + 4 * k, c.x + 3 * k - pas * k, c.y + 12 * k, 2.6f * k, C_PANTALON);
    ligne(c.x - 5 * k, c.y - 2 * k, c.x - 7 * k, c.y + 5 * k, 2.4f * k, C_GILET);
    ligne(c.x + 5 * k, c.y - 2 * k, c.x + 7 * k, c.y + 5 * k, 2.4f * k, C_GILET);
    rect_arrondi(c.x - 5 * k, c.y - 4 * k, 10 * k, 10 * k, 3 * k, C_GILET);
    ligne(c.x - 5 * k, c.y + 1 * k, c.x + 5 * k, c.y + 1 * k, 1.5f * k, rgb(255, 236, 120));
    DrawCircleV(point(c.x, c.y - 8 * k), 4.4f * k, C_PEAU);
    rect_arrondi(c.x - 4.6f * k, c.y - 13.5f * k, 9.2f * k, 4.5f * k, 2 * k, C_DRONE);           /* casquette */
    DrawRectangleRec(rect(c.x - 1 * k, c.y - 10.5f * k, 6.5f * k, 1.6f * k), C_DRONE);
}

/* Anneau qui montre l'état : pulsation blanche = piloté, rouge = panne, arc vert = recharge */
static void dessiner_etat(const t_engin *engin, Vector2 c, int pilote)
{
    float t = temps();

    if (engin->etat == EN_PANNE) {
        float a = 0.5f + 0.5f * sinf(t * 8.0f);
        DrawRing(c, 15.0f, 18.0f, 0.0f, 360.0f, 40, Fade(C_BAT_FAIBLE, 0.4f + 0.6f * a));
        DrawCircleV(point(c.x + 13, c.y - 13), 7.0f, C_BAT_FAIBLE);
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
    icone_drone(corps, couleur_si(vole || drone->etat == EN_RECHARGE, C_DRONE, C_EN_PANNE), 1.0f, vole);
}

static void dessiner_robot(const t_engin *robot, int pilote)
{
    Vector2 c = position_fluide(SUIVI_ROBOT, robot->pos);

    if (robot->etat == TRANSPORTE) {
        return;
    }
    ombre(c.x, c.y + 11, 13, 3.5f);
    dessiner_etat(robot, c, pilote);
    icone_robot(c, couleur_si(robot->etat == EN_PANNE, C_EN_PANNE, C_ROBOT), 1.0f, robot->charge);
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

    DrawCircleV(c, r, rgb(76, 170, 96));
    for (i = 0; i < 3; i++) {   /* trois flèches qui tournent : le recyclage */
        float a = temps() * 30.0f + i * 120.0f;
        float rad = (a + 95.0f) * DEG2RAD;
        DrawRing(c, r * 0.42f, r * 0.62f, a, a + 85.0f, 12, WHITE);
        triangle(point(c.x + cosf(rad) * r * 0.30f, c.y + sinf(rad) * r * 0.30f),
                 point(c.x + cosf(rad) * r * 0.74f, c.y + sinf(rad) * r * 0.74f),
                 point(c.x + cosf(rad + 0.45f) * r * 0.52f, c.y + sinf(rad + 0.45f) * r * 0.52f), WHITE);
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
    DrawRectangleRec(rect(0, 0, LARGEUR_FENETRE, bandeau), C_VERT_FONCE);
    logo(point(18 + 16 * k, cy), 18 * k);
    texte_g("EcoBots", 26 + 36 * k, cy, 36 * k, 1, WHITE);
    texte_g("Protection d'une réserve naturelle", 32 + 36 * k + largeur_texte("EcoBots", 36 * k, 1), cy + 2,
            22 * k, 0, C_TEXTE_CLAIR);

    snprintf(texte, sizeof(texte), "%02d:%02d", secondes / 60, secondes % 60);
    pastille(LARGEUR_FENETRE - 18, cy, texte, 26, C_VERT_MOYEN, WHITE, &x);
    snprintf(texte, sizeof(texte), "Pilote : %s", texte_si(sim->engin_actif == DRONE, "drone", "robot"));
    pastille(x - 10, cy, texte, 22, couleur_si(sim->engin_actif == DRONE, C_DRONE, C_ROBOT), WHITE, &x);
    if (sim->mode_auto) {
        pastille(x - 10, cy, "Mode auto", 22, C_BAT_OK, WHITE, &x);
    }
    if (pollution_pourcent(sim) >= 50) {
        snprintf(texte, sizeof(texte), "Pollution %d %%", pollution_pourcent(sim));
        pastille(x - 10, cy, texte, 22, C_BAT_FAIBLE, WHITE, &x);
    }
    if (!son_actif()) {
        pastille(x - 10, cy, "Son coupé", 22, C_VERT_MOYEN, C_TEXTE_CLAIR, &x);
    }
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
    Color accent = couleur_si(est_drone, C_DRONE, C_ROBOT);
    float bx = x + 54, bw = w - 54 - 72;
    int b = engin->batterie, hors_service = (engin->etat == EN_PANNE || engin->etat == TRANSPORTE);

    if (pilote) {
        rect_arrondi(x + 6, y, w - 12, 56, 10, Fade(accent, 0.10f));
        rect_arrondi(x + 6, y + 9, 4, 38, 2, accent);
    }
    if (est_drone) {
        icone_drone(point(x + 31, y + 28), couleur_si(hors_service, C_EN_PANNE, C_DRONE), 0.85f, engin->etat == OPERATIONNEL);
    } else {
        icone_robot(point(x + 31, y + 30), couleur_si(hors_service, C_EN_PANNE, C_ROBOT), 0.9f, engin->charge);
    }
    texte_g(texte_si(est_drone, "Drone", "Robot"), bx, y + 16, 24, 1, C_TEXTE);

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
    rect_arrondi(bx, y + 34, bw, 11, 5.5f, rgb(226, 232, 224));
    if (b > 0) {
        float plein = bw * b / BATTERIE_MAX;
        if (plein < 11) {
            plein = 11;   /* même presque vide, la jauge reste un petit rond visible */
        }
        rect_arrondi(bx, y + 34, plein, 11, 5.5f, couleur_batterie(b));
    }
    snprintf(texte, sizeof(texte), "%d %%", b);
    texte_d(texte, x + w - 14, y + 39, 23, 1, couleur_si(b <= SEUIL_BATTERIE_FAIBLE, C_BAT_FAIBLE, C_TEXTE));
}

/* Touche de clavier dessinée, suivie de sa description */
static void touche(float x, float cy, const char *s, float x_texte, const char *description)
{
    float w = largeur_texte(s, 17, 1) + 14;

    rect_arrondi(x, cy - 11, w, 24, 6, rgb(200, 208, 198));
    rect_arrondi(x, cy - 12, w, 22, 6, rgb(244, 246, 242));
    texte_c(s, x + w / 2, cy - 1, 17, 1, C_TEXTE);
    texte_g(description, x_texte, cy, 18, 0, C_TEXTE_DOUX);
}

/* Boutons cliquables du panneau (mode auto, son) : leur place est retenue au moment du dessin */
static Rectangle zone_bouton_auto, zone_bouton_son;
static int souris_x_panneau = -1, souris_y_panneau = -1;

static int souris_dans(Rectangle r, int x, int y)
{
    return x >= r.x && y >= r.y && x < r.x + r.width && y < r.y + r.height;
}

/* Un bouton arrondi : coloré quand il est "allumé", plus clair quand la souris passe dessus */
static void bouton_panneau(Rectangle r, const char *texte, int allume, Color couleur)
{
    Color fond = rgb(236, 240, 234), encre = C_TEXTE;

    if (allume) {
        fond = couleur;
        encre = WHITE;
    }
    if (souris_dans(r, souris_x_panneau, souris_y_panneau)) {
        fond = plus_sombre(fond, 0.9f);
    }
    rect_arrondi(r.x, r.y + 2, r.width, r.height, r.height / 2, plus_sombre(fond, 0.8f));
    rect_arrondi(r.x, r.y, r.width, r.height, r.height / 2, fond);
    texte_c(texte, r.x + r.width / 2, r.y + r.height / 2, 17, 1, encre);
}

int bouton_sous_souris(int x, int y)
{
    if (souris_dans(zone_bouton_auto, x, y)) {
        return BOUTON_AUTO;
    }
    if (souris_dans(zone_bouton_son, x, y)) {
        return BOUTON_SON;
    }
    return AUCUN_BOUTON;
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
    const char *cible = texte_si(tech->cible == DRONE, "drone", "robot");
    float x0 = LARGEUR_GRILLE, x = x0 + 12, w = LARGEUR_PANNEAU - 24, y = bandeau + 10, h;
    /* Si le panneau est plus haut que nécessaire, on espace un peu les cartes (et le message prend le reste) */
    float ecart = (HAUTEUR_GRILLE - 20 - (184 + 62 + 146 + 76 + 152 + 54)) / 5.0f;
    float colonnes[3];
    char texte[96];
    Color couleur_point;
    int t, k, slot;

    if (ecart < 10) ecart = 10;
    if (ecart > 30) ecart = 30;
    DrawRectangleRec(rect(x0, bandeau, LARGEUR_PANNEAU, HAUTEUR_GRILLE), C_PANNEAU);

    /* --- Engins --- */
    carte(x, y, w, 184);
    texte_g("Engins", x + 14, y + 20, 26, 1, C_TEXTE);
    ligne_engin(x, y + 36, w, &sim->drone, sim->engin_actif == DRONE, 1);
    ligne_engin(x, y + 96, w, &sim->robot, sim->engin_actif == ROBOT, 0);
    /* benne du robot */
    texte_g("Benne", x + 54, y + 168, 19, 0, C_TEXTE_DOUX);
    for (k = 0; k < CAPACITE_ROBOT; k++) {
        rect_arrondi(x + 112 + k * 30, y + 155, 26, 26, 6, rgb(236, 240, 234));
    }
    slot = 0;
    for (t = 0; t < NB_TYPES_DECHETS; t++) {
        for (k = 0; k < sim->robot.charge[t] && slot < CAPACITE_ROBOT; k++, slot++) {
            icone_dechet(point(x + 125 + slot * 30, y + 169), (t_type_dechet) t, 0.8f);
        }
    }
    snprintf(texte, sizeof(texte), "%d / %d", charge_totale(&sim->robot), CAPACITE_ROBOT);
    texte_d(texte, x + w - 14, y + 168, 22, 1, couleur_si(charge_totale(&sim->robot) == CAPACITE_ROBOT, C_BAT_MOYEN, C_TEXTE));
    y += 184 + ecart;

    /* --- Technicien --- */
    carte(x, y, w, 62);
    icone_technicien(point(x + 29, y + 33), 1.1f, tech->etat != A_LA_MAISON);
    texte_g("Technicien", x + 54, y + 20, 23, 1, C_TEXTE);
    switch (tech->etat) {
        case A_LA_MAISON: snprintf(texte, sizeof(texte), "À la maison, prêt à intervenir"); couleur_point = C_BAT_OK; break;
        case VA_CHERCHER: snprintf(texte, sizeof(texte), "Va chercher le %s", cible); couleur_point = C_BAT_MOYEN; break;
        case RAMENE:      snprintf(texte, sizeof(texte), "Porte le %s à la station", cible); couleur_point = C_BAT_MOYEN; break;
        default:          snprintf(texte, sizeof(texte), "Rentre chez lui"); couleur_point = C_BAT_OK; break;
    }
    DrawCircleV(point(x + 60, y + 44), 4.5f, couleur_point);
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
        icone_dechet(point(x + 24, ly), (t_type_dechet) t, 0.8f);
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

    /* --- Pollution --- */
    {
        int p = pollution_pourcent(sim), n = nb_dechets_qui_polluent(sim);
        Color cp = C_BAT_FAIBLE;   /* rouge si 60 % ou plus */
        if (p < 30) {
            cp = C_BAT_OK;          /* vert */
        } else if (p < 60) {
            cp = C_BAT_MOYEN;       /* orange */
        }
        carte(x, y, w, 76);
        texte_g("Pollution", x + 14, y + 20, 26, 1, C_TEXTE);
        snprintf(texte, sizeof(texte), "%d %%", p);
        texte_d(texte, x + w - 14, y + 21, 24, 1, cp);
        rect_arrondi(x + 14, y + 38, w - 28, 11, 5.5f, rgb(226, 232, 224));
        if (p > 0) {
            float plein = (w - 28) * p / 100.0f;
            if (plein < 11) {
                plein = 11;
            }
            rect_arrondi(x + 14, y + 38, plein, 11, 5.5f, cp);
        }
        if (n == 0) {
            snprintf(texte, sizeof(texte), "%s", texte_si(p == 0, "Réserve propre", "La nature se remet peu à peu"));
        } else {
            snprintf(texte, sizeof(texte), "%d déchet%s au sol depuis trop longtemps", n, texte_si(n > 1, "s", ""));
        }
        texte_g(texte, x + 14, y + 62, 17, 0, couleur_si(n > 0, cp, C_TEXTE_DOUX));
    }
    y += 76 + ecart;

    /* --- Commandes --- */
    carte(x, y, w, 152);
    texte_g("Commandes", x + 14, y + 20, 26, 1, C_TEXTE);
    touche(x + 14, y + 48, "Clic", x + 80, "y aller");
    touche(x + 14, y + 74, "ZQSD", x + 80, "une case");
    touche(x + 14, y + 100, "F11", x + 80, "plein écran");
    touche(x + 178, y + 48, "Tab", x + 246, "autre engin");
    touche(x + 178, y + 74, "Échap", x + 246, "terminer");
    touche(x + 178, y + 100, "V", x + 246, "autre vue");
    /* deux boutons qu'on peut cliquer (ou touches A et M) */
    zone_bouton_auto = rect(x + 14, y + 116, 186, 30);
    zone_bouton_son = rect(x + 208, y + 116, w - 222, 30);
    bouton_panneau(zone_bouton_auto, texte_si(sim->mode_auto, "Mode auto : OUI  (A)", "Mode auto : NON  (A)"),
           sim->mode_auto, C_BAT_OK);
    bouton_panneau(zone_bouton_son, texte_si(son_actif(), "Son : OUI  (M)", "Son : NON  (M)"), son_actif(), C_VERT_MOYEN);
    y += 152 + ecart;

    /* --- Message du moteur, sous les commandes (petite case) --- */
    h = 54;
    carte(x, y, w, h);
    DrawCircleV(point(x + 22, y + h / 2), 9, C_VERT_MOYEN);
    texte_c("i", x + 22, y + h / 2, 15, 1, WHITE);
    texte_sur_deux_lignes(sim->message, x + 38, y + h / 2 - 10, 20, w - 48, 17, C_TEXTE);
}

/* ======================================================================================
 * VUE « FACTORIO » : la réserve vue de dessus, légèrement penchée (vue de 3/4).
 *
 * - Le sol est une seule image, calculée au premier affichage : herbe nuancée, lacs, forêts et
 *   zones rocheuses aux bords arrondis (pas de cases visibles).
 * - Arbres, montagnes, bâtiments et engins ont du relief : ils sont triés de haut en bas pour que
 *   ce qui est plus bas sur l'écran passe devant.
 * - La caméra suit l'engin piloté ; molette = zoom, clic droit maintenu = déplacer la vue,
 *   Espace = revenir sur l'engin, clic sur la mini-carte = aller à cet endroit.
 * Les cases du moteur ne changent pas : seul le dessin est arrondi. Le cadre de survol montre
 * la vraie case visée.
 * Monde : 1 case = TAILLE_CASE unités ; la caméra l'agrandit (zoom_monde).
 * ====================================================================================== */

#define TC              ((float) TAILLE_CASE)
#define ECH_TERRAIN     2                      /* pixels de l'image du sol par unité du monde */
#define ZOOM_MIN        1.0f                   /* toute la carte visible */
#define ZOOM_MAX        3.5f
#define ZOOM_DEFAUT     2.0f                   /* environ 20 colonnes visibles */
#define MINI_CASE       5                      /* taille d'une case sur la mini-carte */
#define MAX_DECOR       (NB_LIGNES * NB_COLONNES * 4)
#define MAX_DESSINS     (MAX_DECOR + MAX_DECHETS + 16)

static int vue_classique = 0;                 /* 1 = ancienne vue (touche V) */
static float pollution_vue = 0.0f;            /* pollution de 0 à 1, pour teinter le dessin */
static float zoom_monde = ZOOM_DEFAUT;
static Vector2 centre_vue = {NB_COLONNES * TAILLE_CASE / 2.0f, NB_LIGNES * TAILLE_CASE / 2.0f};
static int camera_libre = 0;                  /* 1 = l'utilisateur a déplacé la vue */
static int monde_pret = 0;
static Texture2D tex_sol, tex_mini;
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

void basculer_vue(void)
{
    vue_classique = !vue_classique;
}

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

/* Mini-carte : une petite image, un carré par case */
static void preparer_minicarte(const t_simulation *sim)
{
    int w = NB_COLONNES * MINI_CASE, h = NB_LIGNES * MINI_CASE, x, y;
    Color *pixels = (Color *) malloc(sizeof(Color) * w * h);
    Image img;

    if (pixels == NULL) {
        return;
    }
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            t_case t = sim->grille[y / MINI_CASE][x / MINI_CASE];
            Color c = C_HERBE;
            switch (t) {
                case FORET:   c = rgb(47, 106, 54); break;
                case FALAISE: c = rgb(154, 145, 132); break;
                case EAU:     c = C_EAU; break;
                case STATION: c = C_STATION; break;
                case MAISON:  c = C_TOIT; break;
                case CENTRE_PLASTIQUE: case CENTRE_VERRE: case CENTRE_METAL: c = C_TYPE[type_du_centre(t)]; break;
                default: break;
            }
            pixels[y * w + x] = c;
        }
    }
    img.data = pixels;
    img.width = w;
    img.height = h;
    img.mipmaps = 1;
    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    tex_mini = LoadTextureFromImage(img);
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

static void preparer_monde(const t_simulation *sim)
{
    if (monde_pret) {
        return;
    }
    preparer_sol(sim);
    preparer_minicarte(sim);
    preparer_decor(sim);
    monde_pret = 1;
}

static void liberer_monde(void)
{
    if (monde_pret) {
        UnloadTexture(tex_sol);
        UnloadTexture(tex_eau);
        UnloadTexture(tex_mini);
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
static void herbes_monde(const t_simulation *sim, Rectangle vue)
{
    int n;

    for (n = 0; n < 1600; n++) {
        float x = hasard01(n, 5, 15) * NB_COLONNES * TC, y = hasard01(n, 6, 16) * NB_LIGNES * TC;
        float k = 0.6f + hasard01(n, 7, 17) * 0.7f;
        int l = (int) (y / TC), c = (int) (x / TC);
        if (x < vue.x - 10 || x > vue.x + vue.width + 10 || y < vue.y - 10 || y > vue.y + vue.height + 10
            || sim->grille[l][c] != LIBRE) {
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

static void vagues_monde(const t_simulation *sim, int l0, int l1, int c0, int c1)
{
    float t = temps();
    int l, c;

    for (l = l0; l <= l1; l++) {
        for (c = c0; c <= c1; c++) {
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

/* Pollution : la réserve devient terne et brunâtre (jusqu'à 45 % de voile à 100 % de pollution) */
static void voile_pollution(const t_simulation *sim, Rectangle zone)
{
    float p = (float) sim->pollution / POLLUTION_MAX;

    if (p > 0.0f) {
        DrawRectangleRec(zone, Fade(rgb(104, 86, 46), 0.55f * p));   /* jusqu'à 55 % de voile brun */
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

/* --- Engins : positions fluides et orientation --- */

typedef struct {
    Vector2 p;      /* position affichée (monde) */
    float cap;      /* direction du drone, en radians */
    float sens;     /* robot : 1 = vers la gauche, -1 = vers la droite */
    int connu;
} t_suivi;
static t_suivi suivis[NB_SUIVIS];

static Vector2 centre_monde(t_position p)
{
    return point((p.col + 0.5f) * TC, (p.lig + 0.5f) * TC);
}

/* Fait avancer la position affichée vers la vraie case, à vitesse constante (comme un vrai
 * déplacement), et tourne l'engin dans la direction où il va. */
static t_suivi *suivre(int qui, t_position case_reelle)
{
    t_suivi *s = &suivis[qui];
    Vector2 cible = centre_monde(case_reelle);
    float dt = GetFrameTime();
    float dx = cible.x - s->p.x, dy = cible.y - s->p.y;
    float distance = sqrtf(dx * dx + dy * dy);
    float pas = 5.2f * TC * dt;   /* un peu plus de 5 cases par seconde : la vitesse des engins */
    float k;

    if (qui == SUIVI_TECH) {
        pas = 3.5f * TC * dt;     /* le technicien marche moins vite (une case toutes les 0,3 s) */
    }

    /* première image, ou saut de plus de 3 cases (nouvelle partie, engin porté) : on y va directement */
    if (!s->connu || distance > 3 * TC) {
        s->p = cible;
        s->connu = 1;
        if (s->sens == 0.0f) {
            s->sens = 1.0f;
        }
        return s;
    }
    if (distance > 1.2f * TC) {
        pas = pas * 2.0f;   /* en retard de plus d'une case : il rattrape */
    }
    if (distance <= pas) {
        s->p = cible;       /* arrivé sur sa case */
        return s;
    }
    dx = dx / distance * pas;   /* on avance de "pas" dans la direction de la cible */
    dy = dy / distance * pas;
    s->p.x = s->p.x + dx;
    s->p.y = s->p.y + dy;

    /* on tourne doucement vers la direction du mouvement (angle en radians) */
    {
        float voulu = atan2f(dy, dx), diff = voulu - s->cap;
        while (diff > PI) diff -= 2 * PI;    /* on prend le plus court chemin pour tourner */
        while (diff < -PI) diff += 2 * PI;
        k = dt * 12.0f;
        if (k > 1.0f) {
            k = 1.0f;
        }
        s->cap = s->cap + diff * k;
    }
    if (dx < -0.01f) {
        s->sens = 1.0f;    /* il va vers la gauche */
    } else if (dx > 0.01f) {
        s->sens = -1.0f;   /* il va vers la droite */
    }
    return s;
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

/* Zone de la carte dans la fenêtre virtuelle, et place de la mini-carte */
static Rectangle zone_carte(void)
{
    return rect(0, bandeau, LARGEUR_GRILLE, HAUTEUR_GRILLE);
}

static Rectangle zone_minicarte(void)
{
    Rectangle z = zone_carte();
    float w = NB_COLONNES * MINI_CASE, h = NB_LIGNES * MINI_CASE;
    return rect(z.x + z.width - w - 20, z.y + 12, w + 8, h + 8);
}

static int dans_rect(float x, float y, Rectangle r)
{
    return x >= r.x && y >= r.y && x < r.x + r.width && y < r.y + r.height;
}

/* Taille de la zone visible, en unités du monde */
static Vector2 taille_vue(void)
{
    Rectangle z = zone_carte();
    return point(z.width / zoom_monde, z.height / zoom_monde);
}

static void borner_camera(void)
{
    Vector2 v = taille_vue();
    float lw = NB_COLONNES * TC, lh = NB_LIGNES * TC;

    /* en largeur : la vue ne doit pas dépasser à gauche ni à droite de la carte */
    if (lw <= v.x) {
        centre_vue.x = lw / 2;   /* la carte est plus petite que la vue : on la centre */
    } else if (centre_vue.x < v.x / 2) {
        centre_vue.x = v.x / 2;
    } else if (centre_vue.x > lw - v.x / 2) {
        centre_vue.x = lw - v.x / 2;
    }
    /* même chose en hauteur */
    if (lh <= v.y) {
        centre_vue.y = lh / 2;
    } else if (centre_vue.y < v.y / 2) {
        centre_vue.y = v.y / 2;
    } else if (centre_vue.y > lh - v.y / 2) {
        centre_vue.y = lh - v.y / 2;
    }
}

/* Fenêtre virtuelle -> monde */
static Vector2 vers_monde(float x, float y)
{
    Rectangle z = zone_carte();
    return point(centre_vue.x + (x - (z.x + z.width / 2)) / zoom_monde, centre_vue.y + (y - (z.y + z.height / 2)) / zoom_monde);
}

void mettre_a_jour_camera(const t_simulation *sim)
{
    int x, y;
    float molette = GetMouseWheelMove();
    Rectangle mini = zone_minicarte();

    if (vue_classique) {
        return;
    }
    position_souris(&x, &y);
    if (molette != 0.0f && dans_rect((float) x, (float) y, zone_carte())) {
        /* zoom vers la souris : le point visé reste sous le curseur */
        Vector2 avant = vers_monde((float) x, (float) y), apres;
        if (molette > 0) {
            zoom_monde = zoom_monde * 1.15f;   /* molette vers l'avant : on s'approche */
        } else {
            zoom_monde = zoom_monde / 1.15f;   /* vers l'arrière : on s'éloigne */
        }
        if (zoom_monde < ZOOM_MIN) {
            zoom_monde = ZOOM_MIN;
        }
        if (zoom_monde > ZOOM_MAX) {
            zoom_monde = ZOOM_MAX;
        }
        apres = vers_monde((float) x, (float) y);
        if (camera_libre) {
            centre_vue.x += avant.x - apres.x;
            centre_vue.y += avant.y - apres.y;
        }
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {   /* clic droit maintenu : déplacer la vue */
        Vector2 d = GetMouseDelta();
        if (d.x != 0.0f || d.y != 0.0f) {
            camera_libre = 1;
            centre_vue.x -= d.x / (camera.zoom * zoom_monde);
            centre_vue.y -= d.y / (camera.zoom * zoom_monde);
        }
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && dans_rect((float) x, (float) y, mini)) {
        camera_libre = 1;
        centre_vue.x = (x - mini.x - 4) / MINI_CASE * TC;
        centre_vue.y = (y - mini.y - 4) / MINI_CASE * TC;
    }
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_TAB)) {
        camera_libre = 0;   /* revenir sur l'engin piloté */
    }
    if (!camera_libre && sim != NULL) {
        const t_suivi *s = &suivis[SUIVI_ROBOT];
        if (sim->engin_actif == DRONE) {
            s = &suivis[SUIVI_DRONE];
        }
        if (s->connu) {
            float k = GetFrameTime() * 3.0f;
            if (k > 1.0f) k = 1.0f;
            centre_vue.x += (s->p.x - centre_vue.x) * k;
            centre_vue.y += (s->p.y - centre_vue.y) * k;
        }
    }
    borner_camera();
}

static int souris_vers_case_monde(int x, int y, t_position *p)
{
    Vector2 m;

    if (!dans_rect((float) x, (float) y, zone_carte()) || dans_rect((float) x, (float) y, zone_minicarte())) {
        return 0;
    }
    m = vers_monde((float) x, (float) y);
    if (m.x < 0 || m.y < 0) {
        return 0;
    }
    p->lig = (int) (m.y / TC);
    p->col = (int) (m.x / TC);
    return est_dans_grille(p->lig, p->col);
}

static void dessiner_minicarte(const t_simulation *sim)
{
    Rectangle r = zone_minicarte();
    Vector2 v = taille_vue();
    float k = (float) MINI_CASE / TC;
    int i;

    rect_arrondi(r.x - 4, r.y - 4, r.width + 8, r.height + 8, 10, Fade(WHITE, 0.92f));
    DrawTexturePro(tex_mini, rect(0, 0, (float) tex_mini.width, (float) tex_mini.height),
                   rect(r.x + 4, r.y + 4, r.width - 8, r.height - 8), point(0, 0), 0.0f, WHITE);
    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif && sim->dechets[i].detecte) {
            DrawRectangleRec(rect(r.x + 4 + sim->dechets[i].pos.col * MINI_CASE, r.y + 4 + sim->dechets[i].pos.lig * MINI_CASE, MINI_CASE, MINI_CASE), C_TYPE[sim->dechets[i].type]);
        }
    }
    DrawCircleV(point(r.x + 4 + suivis[SUIVI_ROBOT].p.x * k, r.y + 4 + suivis[SUIVI_ROBOT].p.y * k), 4, C_ROBOT);
    DrawCircleV(point(r.x + 4 + suivis[SUIVI_DRONE].p.x * k, r.y + 4 + suivis[SUIVI_DRONE].p.y * k), 4, C_DRONE);
    DrawRectangleLinesEx(rect(r.x + 4 + (centre_vue.x - v.x / 2) * k, r.y + 4 + (centre_vue.y - v.y / 2) * k, v.x * k, v.y * k), 1.5f, WHITE);
}

static void dessiner_monde(const t_simulation *sim, int souris_x, int souris_y)
{
    const t_engin *pilote = engin_suivi(sim);
    Rectangle z = zone_carte();
    Vector2 v = taille_vue(), coin;
    Rectangle vue;
    Camera2D cm;
    t_suivi *sd, *sr, *st = NULL;
    t_position survol;
    int l0, l1, c0, c1, n = 0, i, l, c;

    preparer_monde(sim);
    sd = suivre(SUIVI_DRONE, sim->drone.pos);
    sr = suivre(SUIVI_ROBOT, sim->robot.pos);
    if (sim->technicien.etat != A_LA_MAISON) {
        st = suivre(SUIVI_TECH, sim->technicien.pos);
    } else {
        suivis[SUIVI_TECH].connu = 0;
    }
    borner_camera();
    coin = point(centre_vue.x - v.x / 2, centre_vue.y - v.y / 2);
    vue = rect(coin.x, coin.y, v.x, v.y);

    /* caméra du monde = caméra de la fenêtre virtuelle + zoom et déplacement de la vue */
    cm.target = centre_vue;
    cm.offset = point(camera.offset.x + (z.x + z.width / 2) * camera.zoom, camera.offset.y + (z.y + z.height / 2) * camera.zoom);
    cm.rotation = 0.0f;
    cm.zoom = camera.zoom * zoom_monde;

    EndMode2D();
    BeginScissorMode((int) (camera.offset.x + z.x * camera.zoom), (int) (camera.offset.y + z.y * camera.zoom),
                     (int) (z.width * camera.zoom + 1), (int) (z.height * camera.zoom + 1));
    ClearBackground(rgb(14, 26, 18));
    BeginMode2D(cm);
    echelle_texte = zoom_monde;

    /* le sol, puis l'eau qui bouge et les petites herbes */
    DrawRectangleRec(rect(0, NB_LIGNES * TC, NB_COLONNES * TC, 6), rgb(28, 54, 36));
    DrawTexturePro(tex_sol, rect(0, 0, (float) tex_sol.width, (float) tex_sol.height),
                   rect(0, 0, NB_COLONNES * TC, NB_LIGNES * TC), point(0, 0), 0.0f, WHITE);
    /* lignes et colonnes visibles à l'écran (avec 2 cases de marge), sans sortir de la grille */
    l0 = (int) (vue.y / TC) - 2;
    l1 = (int) ((vue.y + vue.height) / TC) + 2;
    c0 = (int) (vue.x / TC) - 2;
    c1 = (int) ((vue.x + vue.width) / TC) + 2;
    if (l0 < 0) l0 = 0;
    if (c0 < 0) c0 = 0;
    if (l1 > NB_LIGNES - 1) l1 = NB_LIGNES - 1;
    if (c1 > NB_COLONNES - 1) c1 = NB_COLONNES - 1;
    vagues_monde(sim, l0, l1, c0, c1);
    herbes_monde(sim, vue);
    eau_polluee();
    voile_pollution(sim, rect(0, 0, NB_COLONNES * TC, NB_LIGNES * TC));

    /* case survolée : la vraie case du moteur */
    if (souris_vers_case_monde(souris_x, souris_y, &survol)) {
        int ok = case_franchissable(sim, survol.lig, survol.col);
        DrawRectangleLinesEx(rect(survol.col * TC + 1, survol.lig * TC + 1, TC - 2, TC - 2), 1.5f,
                             couleur_si(ok, Fade(WHITE, 0.85f), C_BAT_FAIBLE));
    }

    /* trajet prévu */
    if (pilote->a_destination) {
        t_position p = pilote->pos, suivant;
        Color couleur = couleur_si(sim->engin_actif == DRONE, C_DRONE, C_ROBOT);
        Vector2 d;
        int pas;
        for (pas = 0; pas < NB_LIGNES * NB_COLONNES; pas++) {
            suivant = prochain_pas(sim, p, pilote->destination, 0);
            if (suivant.lig == p.lig && suivant.col == p.col) break;
            p = suivant;
            DrawCircleV(centre_monde(p), 2.6f, Fade(WHITE, 0.85f));
            DrawCircleV(centre_monde(p), 1.7f, couleur);
        }
        d = centre_monde(pilote->destination);
        DrawRing(d, 7.0f + 1.5f * sinf(temps() * 4), 9.0f + 1.5f * sinf(temps() * 4), 0, 360, 32, couleur);
    }

    /* tout ce qui a du relief, trié de haut en bas */
    for (i = 0; i < nb_decor; i++) {
        if (decor[i].x > vue.x - 2 * TC && decor[i].x < vue.x + vue.width + 2 * TC
            && decor[i].y > vue.y - TC && decor[i].y < vue.y + vue.height + 2 * TC) {
            ajouter_dessin(&n, decor[i].y, O_DECOR, i, 0);
        }
    }
    for (l = l0; l <= l1; l++) {
        for (c = c0; c <= c1; c++) {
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
    if (sim->robot.etat != TRANSPORTE) ajouter_dessin(&n, sr->p.y + 9, O_ROBOT, 0, 0);
    if (st != NULL) ajouter_dessin(&n, st->p.y + 7, O_TECHNICIEN, 0, 0);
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
                Vector2 p = centre_monde(w->pos);
                float t = temps() + (float) (w->pos.lig * 3 + w->pos.col);
                tache_pollution(w, p, 1.0f);
                fumee_pollution(w, p, 1.0f);
                DrawEllipse((int) p.x, (int) (p.y + 5), 10.0f + sinf(t * 2.5f), 6.0f, Fade(C_TYPE[w->type], 0.25f));
                ombre_douce(p.x + 2.5f, p.y + 5, 4, 1.8f);
                p.y += sinf(t * 2.0f);
                icone_dechet(p, w->type, 1.0f);
                break;
            }
            case O_ROBOT: {
                Color coul = couleur_si(sim->robot.etat == EN_PANNE, C_EN_PANNE, C_ROBOT);
                ombre_douce(sr->p.x + 4, sr->p.y + 9, 13, 4.5f);
                dessiner_etat(&sim->robot, sr->p, 0);
                if (sim->engin_actif == ROBOT && sim->robot.etat == OPERATIONNEL) coins_selection(sr->p);
                icone_robot_sens(sr->p, coul, 1.0f, sim->robot.charge, sr->sens);
                break;
            }
            case O_TECHNICIEN:
                ombre_douce(st->p.x + 3, st->p.y + 12, 6, 2.5f);
                if (sim->technicien.etat == RAMENE) {
                    Vector2 e = {st->p.x, st->p.y - 18};
                    if (sim->technicien.cible == DRONE) drone_monde(point(e.x, e.y + 4), C_EN_PANNE, 0, 0);
                    else icone_robot(e, C_EN_PANNE, 0.75f, sim->robot.charge);
                }
                icone_technicien(st->p, 1.0f, 1);
                break;
        }
    }

    /* le drone vole au-dessus de tout */
    if (sim->drone.etat != TRANSPORTE) {
        dessiner_etat(&sim->drone, sd->p, 0);
        if (sim->engin_actif == DRONE && sim->drone.etat == OPERATIONNEL) {
            coins_selection(point(sd->p.x, sd->p.y - 12));   /* autour du drone, qui vole */
        }
        drone_monde(sd->p, couleur_si(sim->drone.etat == EN_PANNE, C_EN_PANNE, C_DRONE), sd->cap, sim->drone.etat == OPERATIONNEL);
    }

    echelle_texte = 1.0f;
    EndMode2D();
    EndScissorMode();
    BeginMode2D(camera);

    dessiner_minicarte(sim);
    /* aide de la caméra, en bas à gauche de la carte */
    rect_arrondi(z.x + 12, z.y + z.height - 40, 470, 28, 14, Fade(C_VERT_FONCE, 0.75f));
    texte_g("Molette : zoom   ·   Clic droit : déplacer   ·   Espace : recentrer", z.x + 26, z.y + z.height - 26,
            17, 0, WHITE);
}

/* ---------- Écrans ---------- */

void dessiner_simulation(const t_simulation *sim, int souris_x, int souris_y)
{
    const t_engin *pilote = engin_suivi(sim);
    t_position survol;
    int lig, col, i;

    souris_x_panneau = souris_x;   /* pour éclairer le bouton survolé */
    souris_y_panneau = souris_y;
    pollution_vue = (float) sim->pollution / POLLUTION_MAX;

    if (!vue_classique) {   /* vue « Factorio » (par défaut) */
        dessiner_monde(sim, souris_x, souris_y);
        dessiner_bandeau(sim);
        dessiner_panneau(sim);
        return;
    }

    /* ancienne vue (touche V) : carte entière, vue de dessus */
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
    voile_pollution(sim, rect(0, bandeau, LARGEUR_GRILLE, HAUTEUR_GRILLE));
    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif && sim->dechets[i].detecte) {
            dessiner_dechet(&sim->dechets[i]);
        }
    }

    /* case survolée : cadre blanc, ou rouge si l'engin ne peut pas y aller */
    if (souris_vers_case(souris_x, souris_y, &survol)) {
        int ok = case_franchissable(sim, survol.lig, survol.col);
        DrawRectangleLinesEx(rect(ecran_x(survol.col) + 1, ecran_y(survol.lig) + 1, TAILLE_CASE - 2, TAILLE_CASE - 2), 2.5f,
                             couleur_si(ok, Fade(WHITE, 0.9f), C_BAT_FAIBLE));
    }

    dessiner_trajet(sim, pilote, couleur_si(sim->engin_actif == DRONE, C_DRONE, C_ROBOT));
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

    DrawRectangleRec(rect(0, 0, LARGEUR_FENETRE, hauteur_virtuelle), C_VERT_FONCE);
    for (i = 0; i < 9; i++) {
        float cx = (float) ((i * 397) % LARGEUR_FENETRE) + 30.0f * sinf(t * 0.3f + i);
        float cy = (float) ((i * 241) % (int) hauteur_virtuelle) + 20.0f * cosf(t * 0.25f + i * 2);
        DrawCircleV(point(cx, cy), 60.0f + (float) (i % 4) * 45.0f, Fade(WHITE, 0.035f));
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

    int benne_pleine[NB_TYPES_DECHETS] = {1, 1, 1};   /* pour dessiner le robot avec un déchet de chaque */

    fond_ecran();
    centrer_accueil();
    logo(point(cx - largeur_texte("EcoBots", 130, 1) / 2 - 62, 140), 46);
    texte_c("EcoBots", cx + 34, 140, 130, 1, WHITE);
    texte_c("Protection d'une réserve naturelle", cx, 226, 34, 0, C_TEXTE_CLAIR);

    carte(x, y, w, 230);
    for (i = 0; i < 3; i++) {
        float colx = x + w / 6 + i * w / 3;
        Vector2 ic = {colx, y + 62};
        DrawCircleV(ic, 40, rgb(236, 242, 232));
        if (i == 0) icone_drone(ic, C_DRONE, 2.0f, 1);
        else if (i == 1) icone_robot(ic, C_ROBOT, 1.9f, benne_pleine);
        else icone_technicien(point(ic.x, ic.y + 4), 2.1f, 0);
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
    rect_arrondi(x, y, w, 110, 14, rgb(240, 245, 237));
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
    tuile(x + 24 + 3 * (tw + 16), y + 24, tw, texte, "pannes", couleur_si(sim->stats.nb_pannes > 0, C_BAT_FAIBLE, C_TEXTE));

    texte_c("Détectés", x + 560, y + 172, 20, 0, C_TEXTE_DOUX);
    texte_c("Triés", x + 700, y + 172, 20, 0, C_TEXTE_DOUX);
    texte_c("Restés au sol", x + 860, y + 172, 20, 0, C_TEXTE_DOUX);
    for (t = 0; t < NB_TYPES_DECHETS; t++) {
        float ly = y + 214 + t * 46;
        rect_arrondi(x + 24, ly - 20, w - 48, 40, 10, couleur_si(t % 2 == 1, C_CARTE, rgb(246, 249, 244)));
        icone_dechet(point(x + 64, ly), (t_type_dechet) t, 1.2f);
        texte_g(NOM_TYPE[t], x + 92, ly, 26, 1, C_TEXTE);
        snprintf(texte, sizeof(texte), "%d", sim->stats.nb_detectes[t]);
        texte_c(texte, x + 560, ly, 26, 1, C_TEXTE);
        snprintf(texte, sizeof(texte), "%d", sim->stats.nb_collectes[t]);
        texte_c(texte, x + 700, ly, 26, 1, C_BAT_OK);
        snprintf(texte, sizeof(texte), "%d", nb_dechets_en_attente_type(sim, (t_type_dechet) t));
        texte_c(texte, x + 860, ly, 26, 1, C_TEXTE);
    }
    snprintf(texte, sizeof(texte), "Recharges : %d     Dans le robot : %d     Détectés : %d     Pollution : %d %% (max %d %%)",
             sim->stats.nb_recharges, charge_totale(&sim->robot), detectes, pollution_pourcent(sim),
             sim->pollution_max * 100 / POLLUTION_MAX);
    texte_c(texte, cx, y + 384, 21, 0, C_TEXTE_DOUX);

    bouton(cx, 614, "Rejouer");
    texte_c("Entrée pour rejouer   ·   Échap pour quitter", cx, 670, 20, 0, C_TEXTE_CLAIR);
}
