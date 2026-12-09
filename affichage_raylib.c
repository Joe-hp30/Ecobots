/*
 * affichage_raylib.c — Affichage graphique avec raylib (partie IHM, mode graphique)
 *
 * Ce fichier dessine le bandeau du haut, le panneau d'infos à droite et les écrans d'accueil et
 * de bilan. La réserve elle-même est dessinée par vue_monde.c (vue « Factorio », par défaut)
 * ou vue_classique.c (touche V) ; les outils communs sont dans raylib_outils.c.
 *
 * Les animations (hélices, vagues, clignotements, déplacements fluides) ne dépendent que de
 * l'horloge (GetTime) : elles ne changent rien à la simulation.
 */

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "raylib_outils.h"
#include "son.h"

void charger_ressources(void)
{
    charger_polices();
}

void liberer_ressources(void)
{
    liberer_monde();
    liberer_polices();
}

int souris_vers_case(int x, int y, t_position *p)
{
    if (p == NULL) {
        return 0;
    }
    if (vue_classique_active()) {
        return souris_vers_case_classique(x, y, p);
    }
    return souris_vers_case_monde(x, y, p);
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

/* Écrit un texte sur une seule ligne : s'il est trop long pour "largeur", on le coupe et on finit par "..." */
static void texte_une_ligne(const char *s, float x, float cy, float largeur, float taille, Color c)
{
    char coupe[TAILLE_MESSAGE + 4];
    int n;

    if (largeur_texte(s, taille, 0) <= largeur) {
        texte_g(s, x, cy, taille, 0, c);
        return;
    }
    for (n = (int) strlen(s); n > 0; n--) {
        snprintf(coupe, sizeof(coupe), "%.*s...", n, s);
        if (largeur_texte(coupe, taille, 0) <= largeur) {
            break;
        }
    }
    texte_g(coupe, x, cy, taille, 0, c);
}

#define HAUTEUR_MESSAGE 28   /* la ligne de message, en bas du panneau */

static void dessiner_panneau(const t_simulation *sim)
{
    const t_technicien *tech = &sim->technicien;
    const char *cible = texte_si(tech->cible == DRONE, "drone", "robot");
    float x0 = LARGEUR_GRILLE, x = x0 + 12, w = LARGEUR_PANNEAU - 24, y = bandeau + 10, h;
    /* Si le panneau est plus haut que nécessaire, on espace un peu les cartes (et le message prend le reste) */
    float ecart = (HAUTEUR_GRILLE - 20 - (184 + 62 + 146 + 76 + 152 + HAUTEUR_MESSAGE)) / 5.0f;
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

    /* --- Pollution : la part définitive (déchets oubliés) est en rouge foncé, au début de la jauge --- */
    {
        int p = pollution_pourcent(sim), pd = pollution_definitive_pourcent(sim), n = nb_dechets_qui_polluent(sim);
        float jauge = w - 28;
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
        if (pd > 0) {
            snprintf(texte, sizeof(texte), "dont %d %% définitifs", pd);
            texte_d(texte, x + w - 70, y + 22, 16, 1, C_POLLUTION_DEFINITIVE);
        }
        rect_arrondi(x + 14, y + 38, jauge, 11, 5.5f, rgb(226, 232, 224));
        if (p > 0) {
            float plein = jauge * p / 100.0f;
            if (plein < 11) {
                plein = 11;
            }
            rect_arrondi(x + 14, y + 38, plein, 11, 5.5f, cp);
        }
        if (pd > 0) {
            float plein = jauge * pd / 100.0f;
            if (plein < 11) {
                plein = 11;
            }
            rect_arrondi(x + 14, y + 38, plein, 11, 5.5f, C_POLLUTION_DEFINITIVE);
        }
        if (n == 0) {
            snprintf(texte, sizeof(texte), "%s", texte_si(p == 0, "Réserve propre",
                     texte_si(p <= pd, "Dégâts définitifs : la nature ne s'en remettra pas", "La nature se remet peu à peu")));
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

    /* --- Message du moteur, sous les commandes : une petite ligne --- */
    if (sim->message[0] != '\0') {
        h = HAUTEUR_MESSAGE;
        rect_arrondi(x, y, w, h, h / 2, C_VERT_MOYEN);
        DrawCircleV(point(x + 15, y + h / 2), 7, C_TEXTE_CLAIR);
        texte_c("i", x + 15, y + h / 2, 13, 1, C_VERT_MOYEN);
        texte_une_ligne(sim->message, x + 28, y + h / 2, w - 38, 15, WHITE);
    }
}

/* ---------- Écrans ---------- */

void dessiner_simulation(const t_simulation *sim, int souris_x, int souris_y)
{
    souris_x_panneau = souris_x;   /* pour éclairer le bouton survolé */
    souris_y_panneau = souris_y;

    if (vue_classique_active()) {
        dessiner_vue_classique(sim, souris_x, souris_y);   /* ancienne vue (touche V) */
    } else {
        dessiner_vue_monde(sim, souris_x, souris_y);       /* vue « Factorio » (par défaut) */
    }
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
    texte_c("Entrée ou clic : nouvelle réserve tirée au hasard   ·   F : réserve fixe   ·   Échap : quitter",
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
    texte_c(texte, cx, y + 370, 21, 0, C_TEXTE_DOUX);
    if (sim->stats.nb_pollutions_definitives > 0) {
        snprintf(texte, sizeof(texte), "%d déchet%s oublié%s plus de 2 minutes : %d %% de pollution définitive",
                 sim->stats.nb_pollutions_definitives, texte_si(sim->stats.nb_pollutions_definitives > 1, "s", ""),
                 texte_si(sim->stats.nb_pollutions_definitives > 1, "s", ""), pollution_definitive_pourcent(sim));
        texte_c(texte, cx, y + 398, 21, 1, C_POLLUTION_DEFINITIVE);
    } else {
        texte_c("Aucun déchet oublié : la réserve n'a subi aucun dégât définitif", cx, y + 398, 21, 1, C_BAT_OK);
    }

    bouton(cx, 614, "Rejouer");
    texte_c("Entrée : retour à l'accueil   ·   Échap : quitter", cx, 670, 20, 0, C_TEXTE_CLAIR);
}
