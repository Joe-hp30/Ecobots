/*
 * raylib_outils.h — Outils communs à tous les fichiers de la version graphique (raylib)
 *
 * La version graphique est répartie en quatre fichiers :
 *   raylib_outils.c    petits outils de dessin, couleurs, police, mise à l'échelle, icônes
 *   vue_monde.c        vue « Factorio » (par défaut) : terrain en relief, caméra, mini-carte
 *   vue_classique.c    ancienne vue (touche V) : toute la carte, case par case
 *   affichage_raylib.c bandeau, panneau d'infos, écrans d'accueil et de bilan
 * Cet en-tête n'est utilisé QUE par ces fichiers (main_raylib.c n'utilise que affichage_raylib.h).
 */

#ifndef RAYLIB_OUTILS_H
#define RAYLIB_OUTILS_H

#include "raylib.h"
#include "simulation.h"
#include "affichage_raylib.h"

/* ---------- Couleurs (une copie par fichier : ce sont des constantes) ---------- */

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
static const Color C_DRONE_2      = {28, 160, 200, 255};   /* drone 2 et robot 2 : autres couleurs */
static const Color C_ROBOT_2      = {205, 55, 95, 255};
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
static const Color C_POLLUTION_DEFINITIVE = {128, 36, 40, 255};
static const Color C_BAT_FAIBLE   = {229, 72, 77, 255};

/* Plastique, verre, métal */
static const Color C_TYPE[NB_TYPES_DECHETS] = {{255, 192, 0, 255}, {32, 180, 160, 255}, {160, 100, 210, 255}};
static const char *const LETTRE_CENTRE[NB_TYPES_DECHETS] = {"P", "V", "M"};
static const char *const NOM_TYPE[NB_TYPES_DECHETS] = {"Plastique", "Verre", "Métal"};

/* ---------- Petites fonctions pour fabriquer les types de raylib ---------- */

Vector2 point(float x, float y);
Rectangle rect(float x, float y, float w, float h);
Color rgb(int r, int g, int b);
Color rgba(int r, int g, int b, int a);
Color couleur_si(int condition, Color si_oui, Color si_non);   /* "si condition alors si_oui sinon si_non" */
const char *texte_si(int condition, const char *si_oui, const char *si_non);
float nombre_si(int condition, float si_oui, float si_non);
Color melanger_couleurs(Color a, Color b, float k);            /* k = 0 : a, k = 1 : b */
Color plus_sombre(Color c, float k);
Color couleur_engin(t_type_engin type);                         /* bleu, orange, bleu clair ou framboise */
const char *nom_affiche(t_type_engin type);                     /* "Drone 1", "Robot 1"... */

/* ---------- Fenêtre virtuelle ---------- */

extern Camera2D camera;          /* met la fenêtre virtuelle à l'échelle de l'écran */
extern float bandeau;            /* hauteur réelle du bandeau du haut */
extern float hauteur_virtuelle;  /* bandeau + carte */

/* ---------- Police et textes (cy = milieu vertical du texte) ---------- */

void charger_polices(void);
void liberer_polices(void);
extern float echelle_texte;      /* > 1 quand on écrit dans la vue du monde (zoomée) */
float largeur_texte(const char *s, float taille, int gras);
void texte_g(const char *s, float x, float cy, float taille, int gras, Color c);   /* aligné à gauche */
void texte_c(const char *s, float x, float cy, float taille, int gras, Color c);   /* centré */
void texte_d(const char *s, float x, float cy, float taille, int gras, Color c);   /* aligné à droite */

/* ---------- Petits outils de dessin ---------- */

float temps(void);   /* secondes depuis le lancement : pour les animations */
void rect_arrondi(float x, float y, float w, float h, float rayon, Color c);
void triangle(Vector2 a, Vector2 b, Vector2 c, Color couleur);
void ligne(float x1, float y1, float x2, float y2, float epaisseur, Color c);
void ombre(float cx, float cy, float rx, float ry);
unsigned int hasard_case(int lig, int col, int sel);   /* toujours le même nombre pour une case */

/* ---------- Icônes (centrées en c ; k = échelle, 1 = taille normale) ---------- */

void icone_dechet(Vector2 c, t_type_dechet type, float k);
void icone_drone(Vector2 c, Color couleur, float k, int helices_tournent);
void icone_robot(Vector2 c, Color couleur, float k, const int *charge, float sens);   /* sens : 1 ou -1 */
void icone_technicien(Vector2 c, float k, int marche);
void dessiner_etat(const t_engin *engin, Vector2 c, int pilote);   /* anneau : piloté, panne, recharge */

/* ---------- Déplacements fluides ----------
 * Le moteur fait sauter les engins de case en case ; à l'écran, ils glissent doucement.
 * Une position affichée par engin (indices DRONE... ROBOT_2) et une pour le technicien. */

#define SUIVI_TECH NB_ENGINS
typedef struct {
    Vector2 p;      /* position affichée, dans la carte (une case = TAILLE_CASE, sans le bandeau) */
    float cap;      /* direction du drone, en radians */
    float sens;     /* robot : 1 = vers la gauche, -1 = vers la droite */
    int connu;      /* 0 : pas encore affiché (il ira directement sur sa case) */
} t_suivi;
extern t_suivi suivis[NB_ENGINS + 1];
t_suivi *suivre(int qui, t_position case_reelle);
Vector2 centre_case(t_position p);   /* centre d'une case, dans la carte */

/* ---------- Les deux vues de la réserve ---------- */

void dessiner_vue_monde(const t_simulation *sim, t_position *survol);
void liberer_monde(void);
void voile_pollution(const t_simulation *sim, Rectangle zone);
void alerte_rouge(const t_simulation *sim, Rectangle zone);   /* pollution à 100 % */
void dessiner_vue_classique(const t_simulation *sim, t_position *survol);

#endif
