#define _GNU_SOURCE
#include <stdio.h>
#include <ncurses.h>
#include <unistd.h> // here is usleep
#include <signal.h>
#include <string.h>
#include <sys/wait.h>

#include <pthread.h>
#include <signal.h>

#include "main.h"
#include "coccodrilli.h"
#include "suoni.h"
#include "sprite.h"
#include "thread_abs.h"

extern sem_t audio_semaphore;

void *bomba(void *arg)
{
    Item bomba = {-1, 0, 1, 1, 'b'};
    bomba.tid = pthread_self();
    bomba.index = (*(int*)arg);

    while (1)
    {
        if (bomba.index % 2 == 0)
        {
            bomba.x = 0;
            bomba.x = 1; // to the right
        }
        else
        {
            bomba.x = 0;
            bomba.x = -1; // to the left
        }
        
        write_thread(&bomba);
        usleep(VELOCITA_BOMBE);
    }

}

void spawnerBombe(pthread_t tidBombe[])
{
    int index[2];
    for (int i = 0; i < NUMERO_BOMBE; i++)
    {
        index[i] = i;
        pthread_create(&tidBombe[i], NULL, &bomba, &index[i]);
    }
}


// we will use this to allow the control to change the position of the player
void *playerController(void * none)
{
    Item temp; // I keep track of the incoming flow of the control process over time

    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);  

    // structure that I passed through the control pretending to be a bomb
    Item bomba_defunta = {-9, 3, 1, 1, 'b'};
    // the -9 tells the control that the player thread knows the bomb is dead and this is the last element in the queue for that bomb
    // but that it doesn't have to assign the position yet, it only serves to reset the bomb support array
    
    // initialization of the structure
    Item player = {0, 0, 2, 4, 'p'};

    // BOMBS
    pthread_t tidBombe[2] = {0 , 0}; // structure where I store the pid of the bombs

    // we use this counter to keep track of how many bombs we have fired and how many have been destroyed
    // every time a bomb is destroyed the counter increases, if == 2 then we can fire more
    int maxBombe = 2;

    player.max_bombe = maxBombe; //* DEBUG
    player.counterDebug = 0; //* DEBUG

    int c;

    // I clear the buffer before starting to take inputs
    while (getch() != ERR){}

    while (1)
    {
        // input reset
        player.y = 0;
        player.x = 0;

        c = (int)getch();
        player.pressed_key = c;
        player.max_bombe = maxBombe;

        switch (c)
        {
            case KEY_UP:
                    player.y = -1;
                    riproduci(&audio_semaphore, "sounds/Hit_Impact_DRY_14.wav");
                break;
            
            case KEY_DOWN:
                    player.y = 1;
                    riproduci(&audio_semaphore, "sounds/Hit_Impact_DRY_14.wav");
                break;

            case KEY_LEFT:
                    player.x = -1;
                    riproduci(&audio_semaphore, "sounds/Hit_Impact_DRY_14.wav");
                break;

           case KEY_RIGHT:
                    player.x = 1;
                    riproduci(&audio_semaphore, "sounds/Hit_Impact_DRY_14.wav");
                break;
         
            case (char)32:
                if (maxBombe >= 2)
                {
                    spawnerBombe(tidBombe);
                    riproduci(&audio_semaphore, "sounds/Teleport_DRY_01.wav");
                    maxBombe = 0;
                }
                break;
        }

        for (int i = 0; i < NUMERO_BOMBE; i++)
        {
            if (tidBombe[i] != 0)
                if (pthread_tryjoin_np(tidBombe[i], NULL) == 0) // if it's dead
                {
                    bomba_defunta.index = i;
                    maxBombe++;
                    tidBombe[i] = 0;
                    write_thread(&bomba_defunta);
                }
        }
        write_thread(&player);
    }
}