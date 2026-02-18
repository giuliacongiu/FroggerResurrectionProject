#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <ncurses.h>
#include <unistd.h>

//librerie threads
#include <pthread.h>
#include <semaphore.h>
#include <locale.h>

#include "main.h"
#include "player.h"
#include "controllo.h"
#include "coccodrilli.h"
#include "sprite.h"
#include "suoni.h"
#include "thread_abs.h"

extern sem_t audio_semaphore;


int main()
{
    setlocale(LC_ALL, "");

    initscr();
    noecho();
    cbreak();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);


    system("printf '\e[8;34;80t'");
    
    WINDOW* w3;
    w3 = newwin(0, 0, 0, 0);

    pthread_t tid_player, tid_controllo, tid_suono;
    
    inizializza_meccanismi_sincronizzazione();

    if (pthread_create(&tid_suono, NULL, processoSuono, NULL) != 0)
        perror("Error creating sound thread");

    stampaIntro(w3, &audio_semaphore);

    int c;
    int tastoSelezionato = 0; // 0 for key 3, 1 for key 4

    while (1)
    {  
        c = (int)getch();
        tastiIntro(w3, tastoSelezionato); // just for printing

        if (c != ERR){
            if (c == KEY_UP){
                tastoSelezionato = 0;
            }
            if (c == KEY_DOWN){
                tastoSelezionato = 1;
            }
            
            if (c == 32 && tastoSelezionato == 0){
                fermaRiproduzione(&audio_semaphore);
                riproduci(&audio_semaphore, "sounds/UI_Select_07.wav");
                msleep(700);
                break;
            } else if (c == 32 && tastoSelezionato == 1){
                riproduci(&audio_semaphore, "sounds/UI_Select_07.wav");
                wclear(w3);
                fileRegole(w3);
            }
        }
        
        wrefresh(w3);
        usleep(100000);
    }

    keypad(stdscr, FALSE);
    endwin();

    //* THREAD CREATION
    if (pthread_create(&tid_player, NULL, &playerController, NULL) > 0)
        perror("Error creating player thread");

    if (pthread_create(&tid_controllo, NULL, &controllo, NULL) > 0)
        perror("Error creating control thread");

    if (pthread_join(tid_controllo, NULL) > 0)
        perror("Error controllo join");

    dealloca_meccanismi_sincronizzazione();

}