/*
 * vue_classique.c — Ancienne vue de la réserve (touche V) : toute la carte, case par case, vue de dessus
 *
 * Chaque case est dessinée en deux couches : le sol, puis le décor (herbe, arbres, montagnes,
 * vagues, bâtiments), qui peut déborder un peu sur les cases voisines. Les engins glissent
 * doucement de case en case (position_fluide) pendant que le moteur, lui, les fait sauter.
 */

#include <stdio.h>
#include <math.h>
#include "raylib_outils.h"

/* ---------- Coordonnées ---------- */

static float ecran_x(int col) { return (float) (col * TAILLE_CASE); }
static float ecran_y(int lig) { return bandeau + (float) (lig * TAILLE_CASE); }

static Vector2 centre_case(t_position p)
{
    return point(ecran_x(p.col) + TAILLE_CASE / 2.0f, ecran_y(p.lig) + TAILLE_CASE / 2.0f);
}

int souris_vers_case_classique(int x, int y, t_position *p)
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
static Vector2 pos_affichee[NB_SUIVIS];
static int pos_connue[NB_SUIVIS] = {0};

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

static void dessiner_dechet(const t_dechet *d)
{
    Vector2 c = centre_case(d->pos);
    float t = temps() + (float) (d->pos.lig * 3 + d->pos.col);

    DrawCircleV(c, 11.0f + 1.5f * sinf(t * 2.5f), Fade(C_TYPE[d->type], 0.25f));
    c.y += 1.0f * sinf(t * 2.0f);
    icone_dechet(c, d->type, 1.0f);
}

/* ---------- Engins et technicien ---------- */

/* qui : SUIVI_DRONE (drone du joueur) ou SUIVI_DRONE2 (renfort) ; couleur : couleur du drone */
static void dessiner_drone(const t_engin *drone, int pilote, int qui, Color couleur)
{
    Vector2 c = position_fluide(qui, drone->pos);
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
    icone_drone(corps, couleur_si(vole || drone->etat == EN_RECHARGE, couleur, C_EN_PANNE), 1.0f, vole);
}

static void dessiner_robot(const t_engin *robot, int pilote, int qui, Color couleur)
{
    Vector2 c = position_fluide(qui, robot->pos);

    if (robot->etat == TRANSPORTE) {
        return;
    }
    ombre(c.x, c.y + 11, 13, 3.5f);
    dessiner_etat(robot, c, pilote);
    icone_robot(c, couleur_si(robot->etat == EN_PANNE, C_EN_PANNE, couleur), 1.0f, robot->charge);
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
        const t_engin *porte = engin_de_type((t_simulation *) sim, tech->cible);
        if (est_un_drone(sim, porte)) {
            icone_drone(e, C_EN_PANNE, 0.75f, 0);
        } else {
            icone_robot(e, C_EN_PANNE, 0.75f, porte->charge);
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

/* ---------- La vue entière ---------- */

void dessiner_vue_classique(const t_simulation *sim, int souris_x, int souris_y)
{
    const t_engin *pilote = engin_suivi(sim);
    t_position survol;
    int lig, col, i;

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
    if (souris_vers_case_classique(souris_x, souris_y, &survol)) {
        int ok = case_franchissable(sim, survol.lig, survol.col);
        DrawRectangleLinesEx(rect(ecran_x(survol.col) + 1, ecran_y(survol.lig) + 1, TAILLE_CASE - 2, TAILLE_CASE - 2), 2.5f,
                             couleur_si(ok, Fade(WHITE, 0.9f), C_BAT_FAIBLE));
    }

    dessiner_trajet(sim, pilote, couleur_si(sim->engin_actif == DRONE, C_DRONE, C_ROBOT));
    dessiner_robot(&sim->robot, sim->engin_actif == ROBOT, SUIVI_ROBOT, C_ROBOT);
    if (sim->robot_renfort.en_service) {
        dessiner_robot(&sim->robot_renfort, 0, SUIVI_ROBOT2, C_ROBOT_RENFORT);
    } else {
        pos_connue[SUIVI_ROBOT2] = 0;
    }
    dessiner_technicien(sim);
    if (sim->drone_renfort.en_service) {
        dessiner_drone(&sim->drone_renfort, 0, SUIVI_DRONE2, C_DRONE_RENFORT);
    } else {
        pos_connue[SUIVI_DRONE2] = 0;
    }
    dessiner_drone(&sim->drone, sim->engin_actif == DRONE, SUIVI_DRONE, C_DRONE);   /* en dernier : il vole */
}
