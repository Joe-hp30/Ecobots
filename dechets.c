/*
 * dechets.c — Déchets et pollution (partie du moteur EcoBots)
 *
 * Apparition des déchets, détection par le drone, ramassage et tri par le robot,
 * puis pollution de la réserve quand des déchets restent trop longtemps au sol.
 * Comme tout le moteur : aucun affichage, aucune saisie.
 */

#include <stdio.h>
#include <stdlib.h>
#include "simulation.h"

static const char *NOM_TYPE[NB_TYPES_DECHETS] = {"plastique", "verre", "metal"};

const char *nom_type_dechet(t_type_dechet type)
{
    if (type < 0 || type >= NB_TYPES_DECHETS) {
        return "?";
    }
    return NOM_TYPE[type];
}

/* ---------- Où sont les déchets ? ---------- */

/* Indice du déchet actif situé en (lig, col), ou -1 s'il n'y en a pas */
int indice_dechet_en(const t_simulation *sim, int lig, int col)
{
    int i;

    if (sim == NULL) {
        return -1;
    }
    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif
            && sim->dechets[i].pos.lig == lig
            && sim->dechets[i].pos.col == col) {
            return i;
        }
    }
    return -1;
}

/* 1 s'il y a en (lig, col) un déchet actif ET détecté (donc visible à l'écran) */
int dechet_visible_en(const t_simulation *sim, int lig, int col)
{
    int i = indice_dechet_en(sim, lig, col);
    return i != -1 && sim->dechets[i].detecte;
}

/* Nombre de déchets encore au sol (détectés ou non) */
int nb_dechets_au_sol(const t_simulation *sim)
{
    int i, n = 0;

    if (sim == NULL) {
        return 0;
    }
    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif) {
            n++;
        }
    }
    return n;
}

/* Déchets détectés mais pas encore ramassés, d'un type donné */
int nb_dechets_en_attente_type(const t_simulation *sim, t_type_dechet type)
{
    int i, n = 0;

    if (sim == NULL) {
        return 0;
    }
    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif && sim->dechets[i].detecte && sim->dechets[i].type == type) {
            n++;
        }
    }
    return n;
}

/* ---------- Drone : détection ---------- */

/* Scanne la case d'un drone (celui du joueur ou celui de renfort) et ses 8 voisines.
 * Renvoie le nombre de NOUVEAUX déchets détectés. */
int detecter_dechets_engin(t_simulation *sim, const t_engin *drone)
{
    int dl, dc, i;
    int nouveaux = 0;

    if (sim == NULL || drone == NULL) {
        return 0;
    }

    for (dl = -1; dl <= 1; dl++) {
        for (dc = -1; dc <= 1; dc++) {
            int lig = drone->pos.lig + dl;
            int col = drone->pos.col + dc;

            if (!est_dans_grille(lig, col)) {
                continue;   /* le drone longe un bord : cette voisine n'existe pas */
            }
            sim->dernier_passage[lig][col] = sim->stats.nb_ticks + 1;   /* case scannée (pour le mode auto) */
            i = indice_dechet_en(sim, lig, col);
            if (i != -1 && !sim->dechets[i].detecte) {
                sim->dechets[i].detecte = 1;
                sim->stats.nb_detectes[sim->dechets[i].type]++;
                nouveaux++;
            }
        }
    }

    if (nouveaux > 0) {
        char texte[TAILLE_MESSAGE];
        snprintf(texte, sizeof(texte), "%d dechet(s) detecte(s) autour de (%d, %d) !",
                 nouveaux, drone->pos.lig, drone->pos.col);
        ecrire_message(sim, texte);
        signaler(sim, EVT_DETECTION);
    }
    return nouveaux;
}

int detecter_dechets(t_simulation *sim)
{
    if (sim == NULL) {
        return 0;
    }
    return detecter_dechets_engin(sim, &sim->drone);
}

/* ---------- Robot : ramassage et tri ---------- */

/* Un robot ramasse le déchet détecté sur sa case, s'il lui reste de la place. Renvoie 1 si ramassage. */
int ramasser_dechet_engin(t_simulation *sim, t_engin *robot)
{
    char texte[TAILLE_MESSAGE];
    int i;

    if (sim == NULL || robot == NULL) {
        return 0;
    }

    i = indice_dechet_en(sim, robot->pos.lig, robot->pos.col);
    if (i == -1 || !sim->dechets[i].detecte) {
        return 0;   /* pas de déchet, ou déchet pas encore repéré par un drone */
    }
    if (charge_totale(robot) >= CAPACITE_ROBOT) {
        ecrire_message(sim, "Robot plein : videz-le dans les centres de tri.");
        signaler(sim, EVT_ROBOT_PLEIN);
        return 0;
    }

    sim->dechets[i].actif = 0;
    robot->charge[sim->dechets[i].type]++;
    snprintf(texte, sizeof(texte), "Dechet (%s) ramasse : %d/%d dans le %s.",
             NOM_TYPE[sim->dechets[i].type], charge_totale(robot), CAPACITE_ROBOT, nom_engin(sim, robot));
    ecrire_message(sim, texte);
    signaler(sim, EVT_RAMASSAGE);
    return 1;
}

int ramasser_dechet(t_simulation *sim)
{
    if (sim == NULL) {
        return 0;
    }
    return ramasser_dechet_engin(sim, &sim->robot);
}

/* Sur un centre de tri, un robot dépose les déchets du type accepté par ce centre.
 * Renvoie le nombre de déchets déposés. */
int deposer_dechets_engin(t_simulation *sim, t_engin *robot)
{
    char texte[TAILLE_MESSAGE];
    t_case terrain;
    t_type_dechet type;
    int nb;

    if (sim == NULL || robot == NULL || charge_totale(robot) == 0) {
        return 0;
    }
    terrain = sim->grille[robot->pos.lig][robot->pos.col];
    if (!est_centre(terrain)) {
        return 0;
    }

    type = type_du_centre(terrain);
    nb = robot->charge[type];
    if (nb == 0) {
        snprintf(texte, sizeof(texte), "Ce centre ne trie que le %s : rien a deposer ici.", NOM_TYPE[type]);
        ecrire_message(sim, texte);
        signaler(sim, EVT_MAUVAIS_CENTRE);
        return 0;
    }

    robot->charge[type] = 0;
    sim->stats.nb_collectes[type] += nb;
    snprintf(texte, sizeof(texte), "%d dechet(s) de %s depose(s) au centre de tri.", nb, NOM_TYPE[type]);
    ecrire_message(sim, texte);
    signaler(sim, EVT_TRI);
    return nb;
}

int deposer_dechets(t_simulation *sim)
{
    if (sim == NULL) {
        return 0;
    }
    return deposer_dechets_engin(sim, &sim->robot);
}

/* ---------- Apparition des déchets ---------- */

/* Ajoute un déchet non détecté en (lig, col) si la case le permet. Renvoie 1 si ajouté.
 * Utilisée par l'apparition aléatoire et par les tests. */
int ajouter_dechet(t_simulation *sim, int lig, int col, t_type_dechet type)
{
    int i, place = -1;
    t_position p;

    if (sim == NULL || !est_dans_grille(lig, col) || type < 0 || type >= NB_TYPES_DECHETS) {
        return 0;
    }
    if (sim->grille[lig][col] != LIBRE || indice_dechet_en(sim, lig, col) != -1) {
        return 0;   /* seulement sur une case libre, sans autre déchet */
    }
    p.lig = lig;
    p.col = col;
    for (i = 0; i < NB_ENGINS; i++) {
        const t_engin *e = engin_de_type(sim, (t_type_engin) i);
        if (e->en_service && meme_position(e->pos, p)) {
            return 0;   /* pas sous un engin */
        }
    }

    /* On réutilise d'abord la place d'un déchet déjà ramassé... */
    for (i = 0; i < sim->nb_dechets && place == -1; i++) {
        if (!sim->dechets[i].actif) {
            place = i;
        }
    }
    /* ...sinon on prend une nouvelle case du tableau, s'il en reste */
    if (place == -1) {
        if (sim->nb_dechets >= MAX_DECHETS) {
            return 0;   /* tableau plein : on n'écrit jamais au-delà */
        }
        place = sim->nb_dechets;
        sim->nb_dechets++;
    }

    sim->dechets[place].pos = p;
    sim->dechets[place].type = type;
    sim->dechets[place].detecte = 0;
    sim->dechets[place].actif = 1;
    sim->dechets[place].age = 0;
    sim->dechets[place].definitif = 0;
    sim->stats.nb_apparus++;
    return 1;
}

/* Délai moyen (en ticks) avant le prochain déchet, selon le nombre de déchets déjà au sol :
 * 10 s quand la réserve est propre, puis 1 s de plus par déchet au sol (15 s avec 5 déchets).
 * Les déchets arrivent donc à un rythme régulier, du début à la fin de la partie, sans
 * s'accumuler sans fin quand personne ne ramasse. */
int delai_apparition(int au_sol)
{
    return DELAI_APPARITION + au_sol * DELAI_PAR_DECHET;
}

/* 1 si un déchet est déjà au sol à moins de ECART_ENTRE_DECHETS cases (8 directions) */
static int dechet_proche(const t_simulation *sim, int lig, int col)
{
    int i, dl, dc;

    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif) {
            dl = abs(sim->dechets[i].pos.lig - lig);
            dc = abs(sim->dechets[i].pos.col - col);
            if (dl <= ECART_ENTRE_DECHETS && dc <= ECART_ENTRE_DECHETS) {
                return 1;
            }
        }
    }
    return 0;
}

/* Pose un déchet de type aléatoire sur une case libre, plutôt loin des autres déchets pour qu'ils
 * soient bien répartis dans la réserve. Au plus MAX_ESSAIS_CASE tirages ; si on ne trouve pas
 * de case isolée, la moitié des essais acceptent n'importe quelle case libre. */
static int poser_dechet_au_hasard(t_simulation *sim)
{
    int essai, lig, col;

    for (essai = 0; essai < MAX_ESSAIS_CASE; essai++) {
        lig = rand() % NB_LIGNES;
        col = rand() % NB_COLONNES;
        if (essai < MAX_ESSAIS_CASE / 2 && dechet_proche(sim, lig, col)) {
            continue;
        }
        if (ajouter_dechet(sim, lig, col, (t_type_dechet) (rand() % NB_TYPES_DECHETS))) {
            return 1;
        }
    }
    return 0;
}

/* Début de partie : quelques déchets sont déjà là (cachés), pour que le drone ait tout de suite
 * quelque chose à trouver. */
void placer_dechets_depart(t_simulation *sim)
{
    int i;

    for (i = 0; i < NB_DECHETS_DEPART; i++) {
        poser_dechet_au_hasard(sim);
    }
}

/* À chaque tick : le compte à rebours avance ; à zéro, un déchet apparaît (s'il n'y en a pas déjà
 * MAX_DECHETS_AU_SOL) et un nouveau délai est tiré, entre 75 % et 125 % du délai moyen.
 * Renvoie 1 si un déchet est apparu. */
int faire_apparaitre_dechet(t_simulation *sim)
{
    int au_sol, moyen, apparu = 0;

    if (sim == NULL) {
        return 0;
    }
    if (sim->prochaine_apparition > 0) {
        sim->prochaine_apparition--;
        return 0;
    }
    au_sol = nb_dechets_au_sol(sim);
    if (au_sol >= MAX_DECHETS_AU_SOL) {
        return 0;   /* réserve pleine : on attendra qu'un déchet soit ramassé */
    }
    apparu = poser_dechet_au_hasard(sim);
    moyen = delai_apparition(au_sol + apparu);
    sim->prochaine_apparition = moyen * 3 / 4 + rand() % (moyen / 2 + 1);
    return apparu;
}

/* ---------- Pollution ---------- */

/* Déchets restés au sol depuis plus de DELAI_POLLUTION (détectés ou non : ils polluent quand même) */
int nb_dechets_qui_polluent(const t_simulation *sim)
{
    int i, n = 0;

    if (sim == NULL) {
        return 0;
    }
    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif && sim->dechets[i].age >= DELAI_POLLUTION) {
            n++;
        }
    }
    return n;
}

int pollution_pourcent(const t_simulation *sim)
{
    if (sim == NULL) {
        return 0;
    }
    return sim->pollution * 100 / POLLUTION_MAX;
}

int pollution_definitive_pourcent(const t_simulation *sim)
{
    if (sim == NULL) {
        return 0;
    }
    return sim->pollution_definitive * 100 / POLLUTION_MAX;
}

/* Pollution "visée" : la part définitive, plus 10 % par déchet resté au sol plus de 30 s
 * (au plus 100 %). Elle ne descend jamais sous la part définitive. */
int pollution_visee(const t_simulation *sim)
{
    int cible = sim->pollution_definitive + nb_dechets_qui_polluent(sim) * POLLUTION_PAR_DECHET;

    if (cible > POLLUTION_MAX) {
        cible = POLLUTION_MAX;
    }
    return cible;
}

/* Un déchet resté au sol plus de 2 minutes abîme la réserve pour de bon : +5 % de pollution
 * définitive (une seule fois par déchet), qui reste même après son ramassage. */
static void verifier_pollution_definitive(t_simulation *sim)
{
    char texte[TAILLE_MESSAGE];
    int i;

    for (i = 0; i < sim->nb_dechets; i++) {
        t_dechet *d = &sim->dechets[i];
        if (d->actif && !d->definitif && d->age >= DELAI_POLLUTION_DEFINITIVE) {
            d->definitif = 1;
            sim->pollution_definitive += POLLUTION_DEFINITIVE_PAR_DECHET;
            if (sim->pollution_definitive > POLLUTION_MAX) {
                sim->pollution_definitive = POLLUTION_MAX;
            }
            sim->stats.nb_pollutions_definitives++;
            snprintf(texte, sizeof(texte), "Dechet oublie en (%d, %d) : +%d %% de pollution definitive !",
                     d->pos.lig, d->pos.col, POLLUTION_DEFINITIVE_PAR_DECHET * 100 / POLLUTION_MAX);
            ecrire_message(sim, texte);
            signaler(sim, EVT_POLLUTION_DEFINITIVE);
        }
    }
}

/* À chaque tick : les déchets vieillissent ; la pollution monte peu à peu vers la pollution visée
 * (0,1 % tous les 3 ticks, soit 10 % en 30 s) et redescend plus vite quand on ramasse
 * (10 % en 20 s), mais jamais sous la part définitive. Un message prévient à 50 % et à 80 %. */
void mettre_a_jour_pollution(t_simulation *sim)
{
    int i, avant, apres, cible;

    if (sim == NULL) {
        return;
    }
    avant = pollution_pourcent(sim);
    for (i = 0; i < sim->nb_dechets; i++) {
        if (sim->dechets[i].actif) {
            sim->dechets[i].age++;
        }
    }
    verifier_pollution_definitive(sim);

    cible = pollution_visee(sim);
    if (sim->pollution < cible && sim->stats.nb_ticks % TICKS_MONTEE == 0) {
        sim->pollution++;
    }
    if (sim->pollution > cible && sim->stats.nb_ticks % TICKS_DESCENTE == 0) {
        sim->pollution--;
    }
    if (sim->pollution > sim->pollution_max) {
        sim->pollution_max = sim->pollution;
    }
    apres = pollution_pourcent(sim);
    if (avant < 50 && apres >= 50) {
        ecrire_message(sim, "Attention : la pollution de la reserve atteint 50 % !");
        signaler(sim, EVT_ALERTE_POLLUTION);
    } else if (avant < 80 && apres >= 80) {
        ecrire_message(sim, "Alerte : reserve tres polluee (80 %) ! Ramassez vite les dechets.");
        signaler(sim, EVT_ALERTE_POLLUTION);
    }
}
