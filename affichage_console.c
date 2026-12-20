/*
 * affichage_console.c — Module d'affichage console fourni en cours, pour Windows et pour macOS / Linux
 *
 * Windows : le code du cours (API de la console Windows et conio.h).
 * macOS / Linux : les mêmes fonctions avec les codes ANSI du Terminal (couleurs, curseur) et
 * termios (lecture du clavier touche par touche, sans attendre Entrée).
 */

#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L   /* pour nanosleep() en C99 */
#endif

#include <stdio.h>
#include "affichage_console.h"

#ifdef _WIN32
/* =============================== Windows =============================== */
#include <windows.h>

static int couleur_fond = BLACK;    /* couleur de fond par défaut */

void clrscr(void)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    DWORD written, cellCount;
    COORD home = {0, 0};

    fflush(stdout);
    if (!GetConsoleScreenBufferInfo(hConsole, &csbi)) return;
    cellCount = csbi.dwSize.X * csbi.dwSize.Y;
    FillConsoleOutputCharacter(hConsole, ' ', cellCount, home, &written);
    FillConsoleOutputAttribute(hConsole, csbi.wAttributes, cellCount, home, &written);
    SetConsoleCursorPosition(hConsole, home);
}

void gotoxy(int x, int y)
{
    COORD c;

    fflush(stdout);   /* le texte déjà écrit doit partir avant de déplacer le curseur */
    c.X = (SHORT) x;
    c.Y = (SHORT) y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

void set_color(int colorT, int colorBg)
{
    fflush(stdout);   /* le texte déjà écrit garde son ancienne couleur */
    couleur_fond = colorBg;
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD) (colorT + colorBg * 16));   /* fond x 16 + texte */
}

void text_color(int color)
{
    set_color(color, couleur_fond);
}

static void curseur_visible(int visible)
{
    CONSOLE_CURSOR_INFO info;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);

    GetConsoleCursorInfo(h, &info);
    info.bVisible = visible;
    SetConsoleCursorInfo(h, &info);
}

void hide_cursor(void) { curseur_visible(FALSE); }
void show_cursor(void) { curseur_visible(TRUE); }

void attendre_ms(int ms)
{
    Sleep((DWORD) ms);
}

#else
/* =========================== macOS / Linux =========================== */
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>

/* Code ANSI de chaque couleur, dans l'ordre de COLORS (BLACK, BLUE, GREEN, ...).
 * BLACK en fond et WHITE en texte gardent les couleurs normales du Terminal (clair ou sombre). */
static const int ANSI[16] = {30, 34, 32, 36, 31, 35, 33, 37, 90, 94, 92, 96, 91, 95, 93, 97};

void clrscr(void)
{
    printf("\033[2J\033[H");
}

void gotoxy(int x, int y)
{
    printf("\033[%d;%dH", y + 1, x + 1);   /* le Terminal compte à partir de 1 */
}

void set_color(int colorT, int colorBg)
{
    printf("\033[0m");   /* on repart des couleurs normales */
    if (colorT != WHITE) {
        printf("\033[%dm", ANSI[colorT]);
    }
    if (colorBg != BLACK) {
        printf("\033[%dm", ANSI[colorBg] + 10);   /* code du fond = code du texte + 10 */
    }
}

void text_color(int color)
{
    set_color(color, BLACK);
}

void hide_cursor(void) { printf("\033[?25l"); }
void show_cursor(void) { printf("\033[?25h"); }

void attendre_ms(int ms)
{
    struct timespec duree;

    duree.tv_sec = ms / 1000;
    duree.tv_nsec = (long) (ms % 1000) * 1000000L;
    nanosleep(&duree, NULL);
}

static struct termios reglages_origine;
static int mode_touche = 0;         /* 1 : le terminal est en mode "touche par touche" */
static int touches[4], nb_touches = 0;   /* codes déjà lus, pas encore rendus par getch */

/* Remet le terminal comme avant (couleurs, curseur, saisie normale) : appelé en quittant */
static void retablir_terminal(void)
{
    printf("\033[0m\033[?25h");
    fflush(stdout);
    if (mode_touche) {
        tcsetattr(STDIN_FILENO, TCSANOW, &reglages_origine);
        mode_touche = 0;
    }
}

/* Ctrl+C ou fenêtre fermée : on remet quand même le terminal en état avant de quitter */
static void interruption(int signal_recu)
{
    (void) signal_recu;
    retablir_terminal();
    _exit(EXIT_FAILURE);
}

/* Terminal en mode "touche par touche" : sans écho, sans attendre Entrée, read() ne bloque pas */
static void passer_en_mode_touche(void)
{
    struct termios reglages;

    if (mode_touche || tcgetattr(STDIN_FILENO, &reglages_origine) != 0) {
        return;
    }
    reglages = reglages_origine;
    reglages.c_lflag &= ~(ICANON | ECHO);
    reglages.c_cc[VMIN] = 0;
    reglages.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &reglages);
    mode_touche = 1;
    atexit(retablir_terminal);
    signal(SIGINT, interruption);
    signal(SIGTERM, interruption);
    signal(SIGHUP, interruption);
}

/* Lit un octet du clavier, en attendant au plus "ms" millisecondes. Renvoie -1 si rien. */
static int lire_octet(int ms)
{
    unsigned char octet;

    do {
        if (read(STDIN_FILENO, &octet, 1) == 1) {
            return octet;
        }
        attendre_ms(5);
        ms -= 5;
    } while (ms > 0);
    return -1;
}

/* Lit une touche et la range dans "touches". Les flèches arrivent en 3 octets (Échap [ A) :
 * on les traduit comme sous Windows, en 224 puis le code de la flèche. */
static void lire_touche(int ms)
{
    int c = lire_octet(ms);

    if (c == -1) {
        return;
    }
    if (c == 27 && lire_octet(30) == '[') {
        switch (lire_octet(30)) {
            case 'A': touches[0] = 224; touches[1] = 72; nb_touches = 2; return;
            case 'B': touches[0] = 224; touches[1] = 80; nb_touches = 2; return;
            case 'D': touches[0] = 224; touches[1] = 75; nb_touches = 2; return;
            case 'C': touches[0] = 224; touches[1] = 77; nb_touches = 2; return;
            default: return;   /* autre touche spéciale : ignorée */
        }
    }
    touches[0] = c;   /* touche normale, ou Échap seule */
    nb_touches = 1;
}

int kbhit(void)
{
    passer_en_mode_touche();
    if (nb_touches == 0) {
        lire_touche(0);
    }
    return nb_touches > 0;
}

int getch(void)
{
    int c, i;

    fflush(stdout);
    passer_en_mode_touche();
    while (nb_touches == 0) {
        lire_touche(100);   /* bloquant : on attend une touche */
    }
    c = touches[0];
    for (i = 1; i < nb_touches; i++) {   /* on décale les codes restants */
        touches[i - 1] = touches[i];
    }
    nb_touches--;
    return c;
}

#endif
