/*
 * son.c — Effets sonores de la version graphique (raylib)
 *
 * Chaque son est une courte suite de notes calculée au lancement (onde sinusoïdale avec une pointe
 * d'onde carrée, attaque rapide et fin qui s'éteint en douceur), puis chargée avec LoadSoundFromWave.
 * Aucun fichier audio n'est nécessaire.
 *
 * Quand jouer quel son ? Le moteur note ce qui vient de se passer (sim->evenements, voir
 * simulation.h) ; à chaque image, jouer_sons() joue les deux plus importants, puis les efface. En plus, des oiseaux chantent de temps en temps... tant que la réserve
 * n'est pas trop polluée.
 *
 * Fonctions raylib utilisées : InitAudioDevice, IsAudioDeviceReady, CloseAudioDevice,
 * LoadSoundFromWave, UnloadWave, UnloadSound, PlaySound, SetSoundVolume, SetSoundPitch, GetFrameTime.
 */

#include <stdlib.h>
#include <math.h>
#include "raylib.h"
#include "son.h"

#define FREQ_ECHANTILLONS 44100
#define VOLUME            0.35f
#define VOLUME_OISEAUX    0.12f   /* l'ambiance reste discrète */
#define MAX_SONS_PAR_IMAGE   2    /* au plus 2 sons en même temps, pour ne pas faire de cacophonie */

/* Une note : fréquence de départ et d'arrivée (glissando), durée en secondes, part d'onde carrée */
typedef struct {
    float f_debut, f_fin, duree, carre;
} t_note;

/* Les sons : d'abord un par événement du moteur (même numéro que EVT_...), puis ceux joués autrement */
#define S_DEBUT    NB_EVENEMENTS
#define S_FIN      (NB_EVENEMENTS + 1)
#define S_OISEAU   (NB_EVENEMENTS + 2)
#define S_OISEAU2  (NB_EVENEMENTS + 3)
#define NB_SONS    (NB_EVENEMENTS + 4)

static Sound sons[NB_SONS];
static int sons_charges = 0;
static int actif = 1;
static float attente_oiseau = 3.0f;   /* secondes avant le prochain chant d'oiseau */

/* Fabrique un son à partir d'une suite de notes (une fréquence à 0 fait un silence) */
static Sound fabriquer(const t_note *notes, int nb, float volume)
{
    Wave w;
    Sound son;
    int i, k, total = 0, pos = 0;
    short *ech;

    for (i = 0; i < nb; i++) {
        total += (int) (notes[i].duree * FREQ_ECHANTILLONS);
    }
    ech = (short *) calloc((size_t) total, sizeof(short));   /* tableau des échantillons du son */
    for (i = 0; i < nb; i++) {
        int n = (int) (notes[i].duree * FREQ_ECHANTILLONS);
        float phase = 0.0f;
        for (k = 0; k < n; k++) {
            float t = (float) k / n;                                     /* avancée dans la note : de 0 à 1 */
            float f = notes[i].f_debut + (notes[i].f_fin - notes[i].f_debut) * t;   /* la note peut glisser */
            float enveloppe = 1.0f - t;                                  /* le son s'éteint peu à peu */
            float onde, carre = -1.0f;
            if (k < 200) {
                enveloppe = enveloppe * k / 200.0f;                      /* début en douceur (pas de "clic") */
            }
            phase += 2.0f * 3.14159265f * f / FREQ_ECHANTILLONS;
            /* surtout une sinusoïde (son doux), avec un peu d'onde carrée (son de jeu vidéo) */
            if (sinf(phase) > 0) {
                carre = 1.0f;
            }
            onde = sinf(phase) * (1.0f - notes[i].carre) + carre * notes[i].carre * 0.5f;
            if (notes[i].f_debut <= 0.0f) {
                onde = 0.0f;   /* silence */
            }
            ech[pos] = (short) (onde * enveloppe * 0.8f * 32767.0f);   /* 32767 = valeur maximale d'un short */
            pos++;
        }
    }
    w.frameCount = (unsigned int) total;
    w.sampleRate = FREQ_ECHANTILLONS;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = ech;
    son = LoadSoundFromWave(w);
    UnloadWave(w);   /* libère "ech" */
    SetSoundVolume(son, volume);
    return son;
}

#define NB_NOTES(t) ((int) (sizeof(t) / sizeof((t)[0])))   /* nombre de notes d'un tableau */

void charger_sons(void)
{
    static const t_note detection[] = {{880, 880, 0.07f, 0.1f}, {1320, 1320, 0.16f, 0.1f}};
    static const t_note ramassage[] = {{520, 900, 0.09f, 0.2f}};
    static const t_note tri[] = {{523, 523, 0.07f, 0.15f}, {659, 659, 0.07f, 0.15f}, {784, 784, 0.07f, 0.15f},
                                 {1047, 1047, 0.18f, 0.15f}};
    static const t_note recharge[] = {{300, 900, 0.30f, 0.3f}};
    static const t_note recharge_finie[] = {{784, 784, 0.08f, 0.1f}, {1047, 1047, 0.16f, 0.1f}};
    static const t_note panne[] = {{440, 300, 0.20f, 0.6f}, {330, 200, 0.30f, 0.6f}};
    static const t_note refus[] = {{180, 170, 0.09f, 0.7f}, {180, 160, 0.12f, 0.7f}};
    static const t_note en_route[] = {{1000, 1100, 0.035f, 0.0f}};
    static const t_note alerte[] = {{988, 988, 0.12f, 0.5f}, {740, 740, 0.12f, 0.5f}, {988, 988, 0.12f, 0.5f},
                                    {740, 740, 0.18f, 0.5f}};
    static const t_note auto_oui[] = {{587, 587, 0.07f, 0.1f}, {880, 880, 0.14f, 0.1f}};
    static const t_note auto_non[] = {{880, 880, 0.07f, 0.1f}, {587, 587, 0.14f, 0.1f}};
    static const t_note pollution_definitive[] = {{330, 311, 0.30f, 0.35f}, {262, 247, 0.30f, 0.35f},
                                                  {196, 150, 0.60f, 0.45f}};          /* trois notes qui tombent */
    static const t_note batterie_faible[] = {{1200, 1200, 0.06f, 0.3f}, {0, 0, 0.06f, 0.0f},
                                             {1200, 1200, 0.06f, 0.3f}};              /* bip-bip */
    static const t_note robot_plein[] = {{260, 220, 0.12f, 0.5f}};                     /* "bonk" */
    static const t_note mauvais_centre[] = {{392, 392, 0.10f, 0.3f}, {311, 311, 0.16f, 0.3f}};
    static const t_note technicien_part[] = {{900, 1500, 0.12f, 0.0f}, {1100, 1700, 0.14f, 0.0f}};   /* sifflet */
    static const t_note technicien_depose[] = {{140, 90, 0.08f, 0.6f}, {660, 660, 0.08f, 0.1f},
                                               {990, 990, 0.14f, 0.1f}};
    static const t_note changer_engin[] = {{700, 760, 0.04f, 0.1f}};
    static const t_note debut[] = {{392, 392, 0.10f, 0.15f}, {523, 523, 0.10f, 0.15f}, {659, 659, 0.10f, 0.15f},
                                   {784, 784, 0.25f, 0.15f}};
    static const t_note fin[] = {{784, 784, 0.14f, 0.15f}, {659, 659, 0.14f, 0.15f}, {698, 698, 0.14f, 0.15f},
                                 {523, 523, 0.40f, 0.15f}};
    static const t_note renforts_arrivent[] = {{392, 392, 0.09f, 0.4f}, {392, 392, 0.09f, 0.4f},
                                               {523, 523, 0.09f, 0.4f}, {659, 659, 0.09f, 0.4f},
                                               {784, 784, 0.30f, 0.4f}};             /* petite fanfare */
    static const t_note renforts_rentrent[] = {{659, 659, 0.10f, 0.2f}, {523, 523, 0.10f, 0.2f},
                                               {392, 392, 0.22f, 0.2f}};
    static const t_note oiseau[] = {{2600, 3400, 0.07f, 0.0f}, {0, 0, 0.05f, 0.0f}, {2700, 3600, 0.07f, 0.0f},
                                    {0, 0, 0.05f, 0.0f}, {3000, 2400, 0.10f, 0.0f}};
    static const t_note oiseau2[] = {{3200, 3200, 0.05f, 0.0f}, {2400, 2400, 0.05f, 0.0f}, {0, 0, 0.12f, 0.0f},
                                     {3300, 3300, 0.05f, 0.0f}, {2500, 2500, 0.08f, 0.0f}};

    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        return;   /* pas de carte son : le jeu marche sans */
    }
    sons[EVT_DETECTION] = fabriquer(detection, NB_NOTES(detection), VOLUME);
    sons[EVT_RAMASSAGE] = fabriquer(ramassage, NB_NOTES(ramassage), VOLUME);
    sons[EVT_TRI] = fabriquer(tri, NB_NOTES(tri), VOLUME);
    sons[EVT_RECHARGE] = fabriquer(recharge, NB_NOTES(recharge), VOLUME);
    sons[EVT_RECHARGE_FINIE] = fabriquer(recharge_finie, NB_NOTES(recharge_finie), VOLUME);
    sons[EVT_PANNE] = fabriquer(panne, NB_NOTES(panne), VOLUME);
    sons[EVT_REFUS] = fabriquer(refus, NB_NOTES(refus), VOLUME);
    sons[EVT_EN_ROUTE] = fabriquer(en_route, NB_NOTES(en_route), VOLUME);
    sons[EVT_ALERTE_POLLUTION] = fabriquer(alerte, NB_NOTES(alerte), VOLUME);
    sons[EVT_AUTO_OUI] = fabriquer(auto_oui, NB_NOTES(auto_oui), VOLUME);
    sons[EVT_AUTO_NON] = fabriquer(auto_non, NB_NOTES(auto_non), VOLUME);
    sons[EVT_POLLUTION_DEFINITIVE] = fabriquer(pollution_definitive, NB_NOTES(pollution_definitive), VOLUME);
    sons[EVT_BATTERIE_FAIBLE] = fabriquer(batterie_faible, NB_NOTES(batterie_faible), VOLUME * 0.8f);
    sons[EVT_ROBOT_PLEIN] = fabriquer(robot_plein, NB_NOTES(robot_plein), VOLUME);
    sons[EVT_MAUVAIS_CENTRE] = fabriquer(mauvais_centre, NB_NOTES(mauvais_centre), VOLUME);
    sons[EVT_TECHNICIEN_PART] = fabriquer(technicien_part, NB_NOTES(technicien_part), VOLUME * 0.8f);
    sons[EVT_TECHNICIEN_DEPOSE] = fabriquer(technicien_depose, NB_NOTES(technicien_depose), VOLUME);
    sons[EVT_CHANGER_ENGIN] = fabriquer(changer_engin, NB_NOTES(changer_engin), VOLUME * 0.7f);
    sons[EVT_RENFORTS_ARRIVENT] = fabriquer(renforts_arrivent, NB_NOTES(renforts_arrivent), VOLUME);
    sons[EVT_RENFORTS_RENTRENT] = fabriquer(renforts_rentrent, NB_NOTES(renforts_rentrent), VOLUME);
    sons[S_DEBUT] = fabriquer(debut, NB_NOTES(debut), VOLUME);
    sons[S_FIN] = fabriquer(fin, NB_NOTES(fin), VOLUME);
    sons[S_OISEAU] = fabriquer(oiseau, NB_NOTES(oiseau), VOLUME_OISEAUX);
    sons[S_OISEAU2] = fabriquer(oiseau2, NB_NOTES(oiseau2), VOLUME_OISEAUX);
    sons_charges = 1;
}

void liberer_sons(void)
{
    int i;

    if (sons_charges) {
        for (i = 0; i < NB_SONS; i++) {
            UnloadSound(sons[i]);
        }
        sons_charges = 0;
    }
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
}

void basculer_son(void)
{
    actif = !actif;
}

int son_actif(void)
{
    return actif;
}

static void jouer(int s)
{
    if (sons_charges && actif) {
        PlaySound(sons[s]);
    }
}

void son_debut_partie(void)
{
    attente_oiseau = 3.0f;
    jouer(S_DEBUT);
}

void son_fin_partie(void)
{
    jouer(S_FIN);
}

/* Ambiance : un oiseau chante toutes les 4 à 10 secondes environ. Plus la réserve est polluée,
 * plus les oiseaux se font rares (et plus graves) ; au-delà de 60 %, ils se taisent. */
static void chanter_oiseaux(const t_simulation *sim)
{
    int p = pollution_pourcent(sim);

    attente_oiseau -= GetFrameTime();
    if (attente_oiseau > 0.0f) {
        return;
    }
    attente_oiseau = 4.0f + (float) (rand() % 600) / 100.0f + p / 10.0f;
    if (p >= 60 || !sons_charges) {
        return;
    }
    if (rand() % 2 == 0) {
        SetSoundPitch(sons[S_OISEAU], 0.9f + (rand() % 30) / 100.0f - p / 200.0f);
        jouer(S_OISEAU);
    } else {
        SetSoundPitch(sons[S_OISEAU2], 0.9f + (rand() % 30) / 100.0f - p / 200.0f);
        jouer(S_OISEAU2);
    }
}

/* À chaque image : joue les sons des événements notés par le moteur (au plus MAX_SONS_PAR_IMAGE,
 * les plus importants d'abord : ce sont les premiers de la liste), puis les efface. */
void jouer_sons(t_simulation *sim)
{
    int e, joues = 0;

    for (e = 0; e < NB_EVENEMENTS && joues < MAX_SONS_PAR_IMAGE; e++) {
        if (sim->evenements[e]) {
            jouer(e);
            joues++;
        }
    }
    effacer_evenements(sim);
    chanter_oiseaux(sim);
}
