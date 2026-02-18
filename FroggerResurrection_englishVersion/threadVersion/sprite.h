#include "ncurses.h"
#include "main.h"
#include "suoni.h"

#include <unistd.h> //serve per lo usleep della stampaIntro
#include <stdlib.h> //serve per rand in stampaIntro

#define STAMPE

extern const char coccodrillodx[2][12];
extern const char coccodrillosx[2][12];
extern const char rana[2][4];

void printTane(WINDOW *win, int larghezzaschermo);
void marciapiede(WINDOW *win, int larghezzaSchermo, int altezzaSchermo);

void sfondo(WINDOW *win, int altezzaschermo, int larghezzaschermo); //usa per fiume 

void printCoccDx(WINDOW *win, Item array[], const char coccdx[2][12], int row, int cols, int length, char type);
void printCoccSx(WINDOW *win, Item array[], const char coccsx[2][12], int row, int cols, int length, char type);
void printRana(WINDOW *win, Item array[], const char rana[2][4], int row, int cols, int length, char type);
void printSprite(WINDOW *win, Item array[], int length, char type);

//funzioni per la gestione della barra del tempo
int barraTimer(WINDOW *win, int y, int x, int secondi, int width, time_t inizio);
int checkTempo(int tempoMassimo, time_t inizioParita);

int game_over_menu(WINDOW *win, char esito, int punteggio);
void printTaneChiuse(WINDOW *win, TanaPosition tana[], int tane_chiuse[]);
void printVite(WINDOW *win, int numeroVite);
void stampaIntro(WINDOW *win, sem_t* sem);
void tastiIntro(WINDOW *win, int tastoSelezionato);
//void printPunteggio(WINDOW *win, int punteggio);
void print_score(WINDOW* win, int score);
void fileRegole(WINDOW *win);
void schermata_nuova_manche(WINDOW *w2, int motivo);
void menuPausa(WINDOW *win);