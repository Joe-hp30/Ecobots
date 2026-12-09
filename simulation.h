/*
 * simulation.h — Moteur de la simulation EcoBots
 *
 * Le moteur contient TOUTES les données et TOUTES les règles de la simulation.
 * Il ne fait AUCUN affichage (pas de printf) et AUCUNE saisie clavier (pas de getch) :
 * on peut changer l'IHM (console, raylib...) sans le modifier.
 *
 * Il est réparti en quatre fichiers qui partagent cet en-tête :
 *   simulation.c   cœur : initialisation, cases, plus courts chemins, engins, batteries,
 *                  commandes, technicien, avancer_temps()
 *   dechets.c      déchets (apparition, détection, ramassage, tri) et pollution
 *   pilote_auto.c  mode automatique (le drone et le robot se pilotent seuls)
 *   carte.c        réserve fixe, réserve aléatoire (extension E1) et vérification des proportions
 *
 * La simulation avance en temps réel par petits pas appelés "ticks" :
 * le programme principal appelle avancer_temps() TICKS_PAR_SECONDE fois par seconde.
 */

#ifndef SIMULATION_H
#define SIMULATION_H

/* ---------- Constantes : réserve et temps ---------- */

#define NB_LIGNES            26   /* hauteur de la grille */
#define NB_COLONNES          40   /* largeur de la grille */
#define TAILLE_MESSAGE      100   /* taille du message affiché par l'IHM */

#define TICKS_PAR_SECONDE    10   /* un tick = 0,1 seconde */
#define TICKS_PAR_CASE_ENGIN  2   /* en trajet automatique, un engin avance de 5 cases par seconde */
#define TICKS_PAR_CASE_PIETON 3   /* le technicien marche un peu moins vite */

/* ---------- Constantes : déchets ---------- */

#define MAX_DECHETS          80   /* taille du tableau des déchets */
#define MAX_ESSAIS_CASE     100   /* essais max pour trouver une case libre au hasard */
#define NB_DECHETS_DEPART     4   /* déchets déjà présents (cachés) au début de la partie */
#define MAX_DECHETS_AU_SOL   10   /* au-delà : plus aucun déchet n'apparaît */
#define DELAI_APPARITION    (10 * TICKS_PAR_SECONDE)  /* délai moyen entre deux déchets, réserve propre... */
#define DELAI_PAR_DECHET    (1 * TICKS_PAR_SECONDE)   /* ...plus 1 s par déchet déjà au sol */
#define ECART_ENTRE_DECHETS   2   /* un nouveau déchet apparaît à au moins 3 cases des autres (si possible) */

/* ---------- Constantes : pollution (comptée en pour mille : 1000 = 100 %) ---------- */

#define POLLUTION_MAX              1000
#define DELAI_POLLUTION            (30 * TICKS_PAR_SECONDE)   /* au sol depuis 30 s : le déchet pollue */
#define POLLUTION_PAR_DECHET        100   /* chaque déchet qui pollue "vaut" 10 % */
#define DELAI_POLLUTION_DEFINITIVE (120 * TICKS_PAR_SECONDE)  /* au sol depuis 2 min : dégât définitif */
#define POLLUTION_DEFINITIVE_PAR_DECHET 50   /* +5 % qui ne redescendront jamais */
#define TICKS_MONTEE                  3   /* la pollution monte de 0,1 % tous les 3 ticks... */
#define TICKS_DESCENTE                2   /* ...et redescend de 0,1 % tous les 2 ticks quand on ramasse */

/* ---------- Constantes : engins et batteries (en %) ---------- */

#define CAPACITE_ROBOT          3   /* déchets transportés par le robot à la fois, tous types confondus */
#define BATTERIE_MAX          100   /* batterie pleine */
#define CONSO_DRONE             2   /* le drone vole : 2 % par case */
#define CONSO_ROBOT_VIDE        1   /* le robot roule à vide : 1 % par case */
#define CONSO_ROBOT_PAR_DECHET  1   /* + 1 % par case pour chaque déchet transporté */
#define DUREE_RECHARGE         (5 * TICKS_PAR_SECONDE)   /* recharge complète (0 -> 100 %) : 5 secondes ;
                                                            plus courte si la batterie n'est pas vide */
#define SEUIL_BATTERIE_FAIBLE  20   /* en dessous : alerte "batterie faible" */
#define SEUIL_RENFORTS         50   /* mode auto : au-dessus de 50 % de pollution, un 2e drone et un
                                       2e robot viennent aider ; en dessous, ils rentrent au garage */
#define DUREE_REPRISE_EN_MAIN  (5 * TICKS_PAR_SECONDE)   /* mode auto : après une flèche ou un clic,
                                                            le pilote laisse l'engin au joueur 5 s */

/* ---------- Constantes : réserve aléatoire (extension E1, voir carte.c) ---------- */

#define NB_STATIONS              7   /* stations de recharge */
#define NB_CENTRES_PAR_TYPE      2   /* centres de tri de chaque type */

/* ---------- Types ---------- */

/* Les types de déchets, triés dans des centres différents */
typedef enum {
    PLASTIQUE,
    VERRE,
    METAL,
    NB_TYPES_DECHETS
} t_type_dechet;

/* Nature du terrain d'une case.
 * FORET, FALAISE et EAU sont des obstacles naturels infranchissables.
 * La MAISON du technicien est accessible à pied, mais pas aux engins. */
typedef enum {
    LIBRE,
    FORET,
    FALAISE,
    EAU,
    CENTRE_PLASTIQUE,
    CENTRE_VERRE,
    CENTRE_METAL,
    STATION,
    MAISON
} t_case;

/* Commandes possibles, indépendantes des touches du clavier et de la souris */
typedef enum {
    AUCUNE,
    HAUT,
    BAS,
    GAUCHE,
    DROITE,
    CLIC,            /* clic sur une case : l'IHM fournit la case à part */
    CHANGER_ENGIN,
    MODE_AUTO,       /* active / coupe le pilote automatique des deux engins */
    QUITTER
} t_commande;

/* Les engins : le drone et le robot du joueur, et les renforts appelés en mode auto */
typedef enum {
    DRONE,
    ROBOT,
    DRONE_RENFORT,
    ROBOT_RENFORT,
    NB_ENGINS
} t_type_engin;

/* État d'un engin */
typedef enum {
    OPERATIONNEL,    /* pilotable */
    EN_RECHARGE,     /* immobilisé sur une station le temps de remonter à 100 % */
    EN_PANNE,        /* batterie vide : attend le technicien */
    TRANSPORTE       /* porté par le technicien jusqu'à une station */
} t_etat_engin;

/* État du technicien */
typedef enum {
    A_LA_MAISON,
    VA_CHERCHER,     /* marche vers l'engin en panne */
    RAMENE,          /* porte l'engin jusqu'à la station la plus proche */
    RENTRE           /* rentre chez lui */
} t_etat_technicien;

/* Ce qui vient de se passer, pour que l'IHM puisse jouer un son ou faire un effet.
 * Chaque événement est un bit : le moteur les accumule dans sim->evenements,
 * l'IHM les récupère (et les efface) avec lire_evenements(). */
typedef enum {
    EVT_DETECTION          = 1 << 0,    /* le drone a repéré un déchet */
    EVT_RAMASSAGE          = 1 << 1,    /* le robot a ramassé un déchet */
    EVT_TRI                = 1 << 2,    /* déchets déposés dans le bon centre */
    EVT_MAUVAIS_CENTRE     = 1 << 3,    /* le robot est sur un centre qui n'accepte rien de sa benne */
    EVT_ROBOT_PLEIN        = 1 << 4,    /* il passe sur un déchet mais n'a plus de place */
    EVT_RECHARGE           = 1 << 5,    /* un engin commence à se recharger */
    EVT_RECHARGE_FINIE     = 1 << 6,
    EVT_BATTERIE_FAIBLE    = 1 << 7,
    EVT_PANNE              = 1 << 8,
    EVT_TECHNICIEN_PART    = 1 << 9,    /* le technicien quitte sa maison */
    EVT_TECHNICIEN_DEPOSE  = 1 << 10,   /* il a déposé l'engin sur une station */
    EVT_EN_ROUTE           = 1 << 11,   /* trajet au clic accepté */
    EVT_REFUS              = 1 << 12,   /* trajet ou déplacement refusé */
    EVT_CHANGER_ENGIN      = 1 << 13,
    EVT_AUTO_OUI           = 1 << 14,
    EVT_AUTO_NON           = 1 << 15,
    EVT_ALERTE_POLLUTION   = 1 << 16,   /* la pollution passe 50 % ou 80 % */
    EVT_POLLUTION_DEFINITIVE = 1 << 17, /* un déchet oublié a abîmé la réserve pour de bon */
    EVT_RENFORTS_ARRIVENT  = 1 << 18,   /* mode auto, pollution > 50 % : un 2e drone et un 2e robot sortent */
    EVT_RENFORTS_RENTRENT  = 1 << 19    /* pollution < 50 % : ils rentrent au garage */
} t_evenement;

/* Coordonnées d'une case dans la grille */
typedef struct {
    int lig;
    int col;
} t_position;

/* Un déchet de la réserve */
typedef struct {
    t_position pos;
    t_type_dechet type;
    int detecte;      /* 1 si le drone l'a repéré, 0 sinon */
    int actif;        /* 1 s'il est encore au sol, 0 s'il a été ramassé */
    int age;          /* ticks passés au sol : au-delà de DELAI_POLLUTION, il pollue */
    int definitif;    /* 1 s'il a déjà causé sa pollution définitive (une seule fois par déchet) */
} t_dechet;

/* Le drone ou le robot */
typedef struct {
    t_position pos;
    int charge[NB_TYPES_DECHETS];  /* robot seulement : déchets transportés, par type */
    int batterie;                  /* en %, de 0 à BATTERIE_MAX */
    t_etat_engin etat;
    int a_destination;             /* 1 si un trajet automatique est en cours (clic ou mode auto) */
    t_position destination;
    int attente_pas;               /* ticks avant le prochain pas automatique */
    int temps_recharge;            /* ticks de recharge restants */
    int duree_recharge;            /* durée totale de la recharge en cours, en ticks */
    int batterie_debut_recharge;   /* niveau au début de la recharge */
    int reprise_en_main;           /* ticks pendant lesquels le pilote automatique laisse l'engin au joueur */
    int en_service;                /* 1 s'il est sur la carte (toujours pour le drone et le robot du joueur) */
    int rentre;                    /* renfort : il rentre au garage pour être rangé */
} t_engin;

/* Le technicien : un seul pour toute la réserve */
typedef struct {
    t_position pos;
    t_position maison;
    t_etat_technicien etat;
    t_type_engin cible;            /* engin qu'il va chercher ou qu'il ramène */
    t_position station;            /* station où il dépose l'engin */
    int attente_pas;
} t_technicien;

/* Compteurs pour le panneau d'infos et le bilan */
typedef struct {
    int nb_apparus;
    int nb_detectes[NB_TYPES_DECHETS];
    int nb_collectes[NB_TYPES_DECHETS];
    int nb_ticks;
    int nb_pannes;
    int nb_recharges;
    int nb_pollutions_definitives;  /* déchets restés trop longtemps au sol */
    int nb_appels_renforts;         /* fois où les renforts sont sortis */
} t_stats;

/* Tout l'état de la simulation */
typedef struct {
    t_case grille[NB_LIGNES][NB_COLONNES];
    int reserve_aleatoire;        /* 1 si la réserve a été générée au hasard */
    t_dechet dechets[MAX_DECHETS];
    int nb_dechets;               /* cases utilisées dans le tableau dechets */
    int prochaine_apparition;     /* ticks avant l'apparition du prochain déchet */
    t_engin drone;                /* piloté par le joueur (ou par le mode auto) */
    t_engin robot;
    t_engin drone_renfort;        /* renforts : seulement en mode auto, quand la réserve est polluée */
    t_engin robot_renfort;
    int renforts_appeles;         /* 1 : les renforts doivent être sur la carte */
    t_position garage;            /* station d'où partent et où rentrent les renforts */
    t_technicien technicien;
    t_type_engin engin_actif;
    t_stats stats;
    int en_cours;                 /* passe à 0 quand on quitte */
    int pollution;                /* pollution de la réserve, de 0 à POLLUTION_MAX (pour mille) */
    int pollution_definitive;     /* part qui ne redescendra jamais (pour mille) */
    int pollution_max;            /* la plus haute atteinte pendant la partie */
    int mode_auto;                /* 1 : le drone et le robot se pilotent tout seuls */
    int dernier_passage[NB_LIGNES][NB_COLONNES];   /* tick où le drone a scanné la case (mode auto) */
    int evenements;               /* événements (t_evenement) pas encore lus par l'IHM */
    char message[TAILLE_MESSAGE]; /* dernier message, rempli par le moteur */
} t_simulation;

/* ---------- Initialisation (simulation.c) ---------- */

void init_simulation(t_simulation *sim);             /* réserve fixe (toujours la même) */
void init_simulation_aleatoire(t_simulation *sim);   /* réserve générée au hasard (extension E1) */

/* ---------- Réserve (carte.c) ---------- */

void charger_reserve_fixe(t_simulation *sim);
int generer_reserve_aleatoire(t_simulation *sim);    /* 1 si réussi, 0 si on a dû garder la réserve fixe */
/* Vérifie qu'une réserve est jouable et bien proportionnée. Renvoie 1 si oui ;
 * sinon 0, et "raison" (si non NULL) explique ce qui ne va pas. */
int reserve_bien_proportionnee(const t_simulation *sim, char *raison, int taille_raison);

/* ---------- Tests sur les cases (simulation.c) ---------- */

int est_dans_grille(int lig, int col);
int est_obstacle(t_case terrain);
int est_centre(t_case terrain);
t_type_dechet type_du_centre(t_case terrain);
t_case centre_du_type(t_type_dechet type);
int case_franchissable(const t_simulation *sim, int lig, int col);   /* pour les engins */
int case_praticable_a_pied(const t_simulation *sim, int lig, int col); /* pour le technicien */

/* ---------- Plus courts chemins (simulation.c) ---------- */

/* Parcours en largeur : -1 si la case est inaccessible. a_pied = 1 pour le technicien, 0 pour un engin. */
int distance_trajet(const t_simulation *sim, t_position depart, t_position arrivee, int a_pied);
t_position prochain_pas(const t_simulation *sim, t_position depart, t_position arrivee, int a_pied);
/* dist[l][c] = nombre de pas entre (l, c) et "cible" (-1 si impossible) */
void calculer_distances(const t_simulation *sim, t_position cible, int a_pied, int dist[NB_LIGNES][NB_COLONNES]);
/* dist[l][c] = nombre de pas entre (l, c) et la station la plus proche, pour un engin */
void distances_aux_stations(const t_simulation *sim, int dist[NB_LIGNES][NB_COLONNES]);

/* ---------- Engins (simulation.c) ---------- */

t_engin *engin_pilote(t_simulation *sim);
t_engin *engin_de_type(t_simulation *sim, t_type_engin type);
int est_un_drone(const t_simulation *sim, const t_engin *engin);   /* drone du joueur ou de renfort */
const char *nom_engin(const t_simulation *sim, const t_engin *engin);
int charge_totale(const t_engin *engin);
int deplacer_engin(t_simulation *sim, t_engin *engin, t_commande direction);
int definir_destination(t_simulation *sim, int lig, int col);

/* ---------- Batteries, recharges et pannes (simulation.c) ---------- */

int consommation_deplacement(const t_simulation *sim, const t_engin *engin);
int duree_recharge(int batterie);   /* ticks pour remonter à 100 % : 5 s si vide, moins sinon */
void demarrer_recharge(t_simulation *sim, t_engin *engin);
void declencher_panne(t_simulation *sim, t_engin *engin);

/* ---------- Commandes et temps (simulation.c) ---------- */

/* Une commande de l'utilisateur (déplacement d'une case, changement d'engin, mode auto, quitter) */
void appliquer_commande(t_simulation *sim, t_commande cmd);
/* Fait avancer la simulation d'un tick : pilote auto, trajets, recharges, technicien, déchets, pollution */
void avancer_temps(t_simulation *sim);

/* ---------- Déchets (dechets.c) ---------- */

int indice_dechet_en(const t_simulation *sim, int lig, int col);
int dechet_visible_en(const t_simulation *sim, int lig, int col);
int detecter_dechets(t_simulation *sim);       /* autour du drone du joueur */
int ramasser_dechet(t_simulation *sim);        /* par le robot du joueur */
int deposer_dechets(t_simulation *sim);
int detecter_dechets_engin(t_simulation *sim, const t_engin *drone);   /* autour de n'importe quel drone */
int ramasser_dechet_engin(t_simulation *sim, t_engin *robot);
int deposer_dechets_engin(t_simulation *sim, t_engin *robot);
int ajouter_dechet(t_simulation *sim, int lig, int col, t_type_dechet type);
int faire_apparaitre_dechet(t_simulation *sim);       /* appelé à chaque tick */
void placer_dechets_depart(t_simulation *sim);
int delai_apparition(int au_sol);                     /* ticks avant le prochain déchet (valeur moyenne) */
int nb_dechets_au_sol(const t_simulation *sim);       /* détectés ou non */
int nb_dechets_en_attente_type(const t_simulation *sim, t_type_dechet type);   /* détectés, pas ramassés */
const char *nom_type_dechet(t_type_dechet type);

/* ---------- Pollution (dechets.c) ---------- */

void mettre_a_jour_pollution(t_simulation *sim);      /* appelé à chaque tick */
int nb_dechets_qui_polluent(const t_simulation *sim);
int pollution_visee(const t_simulation *sim);         /* vers où la pollution se dirige (pour mille) */
int pollution_pourcent(const t_simulation *sim);      /* de 0 à 100 */
int pollution_definitive_pourcent(const t_simulation *sim);

/* ---------- Mode automatique (pilote_auto.c) ---------- */

void basculer_mode_auto(t_simulation *sim);
void piloter_automatiquement(t_simulation *sim);      /* appelé à chaque tick (renforts compris) */
int nb_renforts_en_service(const t_simulation *sim);

/* ---------- Messages et événements (simulation.c) ---------- */

void ecrire_message(t_simulation *sim, const char *texte);
void signaler(t_simulation *sim, t_evenement evt);    /* note un événement pour l'IHM */
int lire_evenements(t_simulation *sim);               /* renvoie les événements et les efface */
int meme_position(t_position a, t_position b);

#endif
