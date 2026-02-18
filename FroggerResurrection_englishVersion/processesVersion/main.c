#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <ncurses.h>
#include <unistd.h>

#include "main.h"
#include "player.h"
#include "controllo.h"
#include "coccodrilli.h"
#include "sprite.h"
#include "suoni.h"

#include <locale.h>


int main()
{
    setlocale(LC_ALL, "");

    // I initialize on the main since we then copy the resources to the fork
    initscr();
    noecho();
    cbreak();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);

    system("printf '\e[8;34;80t'");
    
    WINDOW* w3;
    w3 = newwin(0, 0, 0, 0);

    int c;

    int tastoSelezionato = 0; // 0 for key 3, 1 for key 4

    pid_t pid_player, pid_coccodrillo, pid_suono;

    int fd_suono[2];

    if (pipe(fd_suono) == -1){perror("Errore pipe suono"); exit(EXIT_FAILURE);}
    
    pid_suono = fork();
    
    if (pid_suono == -1){
        perror("Errore fork suono"); exit(EXIT_FAILURE);}

    if (pid_suono == 0){
        close(fd_suono[1]);
        processoSuono(fd_suono[0]);
        exit(EXIT_SUCCESS);
    } else {
        close(fd_suono[0]);
    }
    
    stampaIntro(w3, fd_suono);

    
    while (1)
    {  
        c = (int)getch();

        if (c == KEY_UP){
            tastoSelezionato = 0;
        }
        if (c == KEY_DOWN){
            tastoSelezionato = 1;
        }
        tastiIntro(w3, tastoSelezionato); // just for printing

        if (c == 32 && tastoSelezionato == 0){
            fermaRiproduzione(fd_suono);
            riproduci(fd_suono, "sounds/UI_Select_07.wav");
            msleep(700);
            break;
        } else if (c == 32 && tastoSelezionato == 1){
            riproduci(fd_suono, "sounds/UI_Select_07.wav");
            wclear(w3);
            fileRegole(w3, fd_suono);
        }
        wrefresh(w3);
        usleep(100000);
    }
    keypad(stdscr, FALSE);

    // support pipe that allows the control to send messages to the player
    int fd_player[2];
    pipe(fd_player);

    // main pipe
    int fd[2];
    pipe(fd);

    // control condition for the pipe
    if (pipe < 0) {perror("Errore creazione pipe"); exit(1);}

    pid_t pid = fork();

    if (pid < 0)
    {
        perror("Errore creazione fork"); exit(1);
    }
    else if (pid == 0)
    {
        playerController(fd, fd_player, fd_suono);
    }else
    {
        // pid_cont contains the pid of the newly created child
        pid_player = pid;

        // I'm the father
        pid = fork();
        if (pid < 0) {perror("Errore creazione fork 2"); exit(1);}
        else if (pid == 0)
        {
            generazione(fd, 0, fd_suono);
        }else
        {  
            pid_coccodrillo = pid;
            controllo(fd, fd_player, fd_suono);

            kill(pid_coccodrillo, 9);
            kill(pid_player, 9);
            
            endwin();
        }
    }

}