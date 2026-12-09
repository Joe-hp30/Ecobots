/*
 * raylib_outils.c — Outils communs de la version graphique (raylib)
 *
 * Petites fonctions pour fabriquer les types de raylib, mise à l'échelle de la fenêtre, police,
 * petits outils de dessin et icônes (déchets, drone, robot, technicien), utilisés par les deux
 * vues de la réserve, le panneau et les écrans d'accueil et de bilan.
 *
 * Tout est dessiné avec des formes simples de raylib (rectangles, cercles, anneaux, triangles,
 * lignes) : aucune image externe. Le texte utilise la police Poppins, intégrée au programme
 * (polices.h), pour être net et lisible à toutes les tailles.
 *
 * Fonctions raylib utilisées ici :
 *   BeginDrawing, EndDrawing, BeginMode2D, EndMode2D, ClearBackground, GetScreenWidth,
 *   GetScreenHeight, GetMousePosition, GetScreenToWorld2D, GetTime, DrawRectangleRec,
 *   DrawRectangleRounded, DrawCircleV, DrawEllipse, DrawRing, DrawTriangle, DrawLineEx,
 *   LoadFontFromMemory, UnloadFont, GetFontDefault, SetTextureFilter, DrawTextEx, MeasureTextEx, Fade.
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "raylib_outils.h"
#include "polices.h"

/* ---------- Petites fonctions pour fabriquer les types de raylib ---------- */

/* Un point (x, y) */
Vector2 point(float x, float y)
{
    Vector2 p;
    p.x = x;
    p.y = y;
    return p;
}

/* Un rectangle : coin en haut à gauche (x, y), largeur w, hauteur h */
Rectangle rect(float x, float y, float w, float h)
{
    Rectangle r;
    r.x = x;
    r.y = y;
    r.width = w;
    r.height = h;
    return r;
}

/* Une couleur opaque (rouge, vert, bleu de 0 à 255) */
Color rgb(int r, int g, int b)
{
    Color c;
    c.r = (unsigned char) r;
    c.g = (unsigned char) g;
    c.b = (unsigned char) b;
    c.a = 255;
    return c;
}

/* Une couleur avec transparence a (0 = invisible, 255 = opaque) */
Color rgba(int r, int g, int b, int a)
{
    Color c = rgb(r, g, b);
    c.a = (unsigned char) a;
    return c;
}

/* "Si condition, alors si_oui, sinon si_non" : pour choisir une couleur, un texte ou un nombre */
Color couleur_si(int condition, Color si_oui, Color si_non)
{
    if (condition) {
        return si_oui;
    }
    return si_non;
}

const char *texte_si(int condition, const char *si_oui, const char *si_non)
{
    if (condition) {
        return si_oui;
    }
    return si_non;
}

float nombre_si(int condition, float si_oui, float si_non)
{
    if (condition) {
        return si_oui;
    }
    return si_non;
}

/* Mélange deux couleurs : k = 0 donne a, k = 1 donne b */
Color melanger_couleurs(Color a, Color b, float k)
{
    return rgb((int) (a.r + (b.r - a.r) * k), (int) (a.g + (b.g - a.g) * k), (int) (a.b + (b.b - a.b) * k));
}

Color plus_sombre(Color c, float k)
{
    return rgba((unsigned char) (c.r * k), (unsigned char) (c.g * k), (unsigned char) (c.b * k), c.a);
}

/* ---------- Mise à l'échelle de la fenêtre ---------- */

Camera2D camera = {{0.0f, 0.0f}, {0.0f, 0.0f}, 0.0f, 1.0f};

/* La fenêtre virtuelle (bandeau + carte + panneau) est agrandie le plus possible sans être déformée.
 * Si l'écran est plus haut qu'elle, on garde toute la largeur : le bandeau grandit un peu (jusqu'à
 * BANDEAU_MAX) et ce qui reste fait une bande en bas de l'écran, pas en haut.
 * Si l'écran est plus large, on garde toute la hauteur et il reste de petites bandes sur les côtés. */
#define BANDEAU_MAX 60
float bandeau = HAUT_BANDEAU;                /* hauteur réelle du bandeau */
float hauteur_virtuelle = HAUTEUR_FENETRE;   /* bandeau + carte */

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
        hauteur_virtuelle = sh / zx;   /* tout l'écran : la bande du bas fait partie de la fenêtre */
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

void charger_polices(void)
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

void liberer_polices(void)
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

float echelle_texte = 1.0f;   /* > 1 quand on écrit dans la vue du monde (zoomée) */

Font police(int gras, float taille)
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

float largeur_texte(const char *s, float taille, int gras)
{
    return MeasureTextEx(police(gras, taille), s, taille, 0.0f).x;
}

/* Texte dont le milieu vertical est en "cy" : aligné à gauche (x), centré (x), ou à droite (x) */
void texte_g(const char *s, float x, float cy, float taille, int gras, Color c)
{
    DrawTextEx(police(gras, taille), s, point(x, cy - taille * 0.5f), taille, 0.0f, c);
}

void texte_c(const char *s, float x, float cy, float taille, int gras, Color c)
{
    texte_g(s, x - largeur_texte(s, taille, gras) / 2.0f, cy, taille, gras, c);
}

void texte_d(const char *s, float x, float cy, float taille, int gras, Color c)
{
    texte_g(s, x - largeur_texte(s, taille, gras), cy, taille, gras, c);
}

/* ---------- Petits outils de dessin ---------- */

float temps(void)
{
    return (float) GetTime();
}

/* Rectangle aux coins arrondis, rayon en pixels */
void rect_arrondi(float x, float y, float w, float h, float rayon, Color c)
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
void triangle(Vector2 a, Vector2 b, Vector2 c, Color couleur)
{
    float sens = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);

    if (sens > 0.0f) {
        DrawTriangle(a, c, b, couleur);
    } else {
        DrawTriangle(a, b, c, couleur);
    }
}

void ligne(float x1, float y1, float x2, float y2, float epaisseur, Color c)
{
    DrawLineEx(point(x1, y1), point(x2, y2), epaisseur, c);
}

void ombre(float cx, float cy, float rx, float ry)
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

unsigned int hasard_case(int lig, int col, int sel)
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
const t_engin *engin_suivi(const t_simulation *sim)
{
    if (sim->engin_actif == DRONE) {
        return &sim->drone;
    }
    return &sim->robot;
}

/* ---------- Déchets ---------- */

/* Petite icône de déchet centrée en c ; k = échelle (1 = taille normale) */
void icone_dechet(Vector2 c, t_type_dechet type, float k)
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

/* ---------- Engins et technicien ---------- */

/* Drone centré en c, k = échelle. Les hélices tournent s'il vole. */
void icone_drone(Vector2 c, Color couleur, float k, int helices_tournent)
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
void icone_robot_sens(Vector2 c, Color couleur, float k, const int *charge, float sens)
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

void icone_robot(Vector2 c, Color couleur, float k, const int *charge)
{
    icone_robot_sens(c, couleur, k, charge, 1.0f);
}

/* Technicien centré en c ; marche = jambes animées */
void icone_technicien(Vector2 c, float k, int marche)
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
void dessiner_etat(const t_engin *engin, Vector2 c, int pilote)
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
