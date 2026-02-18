#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <ncurses.h>
#include <time.h>

#include <pthread.h>
#include <signal.h>

#include <string.h>

#include "main.h"
#include "suoni.h"
#include "thread_abs.h"

extern sem_t audio_semaphore;

typedef struct coccodrillo_info_str
{
    int index;
    int spawnY;
    int speed;
    int manche;
}Coccodrillo_info;

typedef struct {
    int x;
    int direzione;
    int active;
} PosizioneCoccodrillo;

PosizioneCoccodrillo posizione[NUMERO_COCCODRILLI];

void sistemaPosizione(Item *coccodrillo) {
    int indexCocc = coccodrillo->index;
    int distanzaMinima = (rand() % 5) + 25;  // random distance between 20 and 30

    // we update the crocodile's position in the array
    posizione[indexCocc].x = coccodrillo->x;
    posizione[indexCocc].direzione = coccodrillo->direzione;
    posizione[indexCocc].active = 1;

    // let's check the distance with the previous crocodile of our own flow
    int flowStart = (indexCocc / COCCODRILLI_FLUSSO) * COCCODRILLI_FLUSSO;
    for (int i = flowStart; i < indexCocc; i++) {
        if (posizione[i].active) {
            int distanza = abs(coccodrillo->x - posizione[i].x);
            
            // if the distance is less than the minimum then let's adjust it
            if (distanza < distanzaMinima) {
                if (coccodrillo->direzione == 0) { // moves to the right
                    coccodrillo->x = posizione[i].x - distanzaMinima;
                } else {  // moves to the left
                    coccodrillo->x = posizione[i].x + distanzaMinima;
                }
            }
        }
    }

    // let's check the screen and crocodile size
    if (coccodrillo->x < -coccodrillo->sizeX) {
        coccodrillo->x = MAX_WIDTH;
    } else if (coccodrillo->x > MAX_WIDTH) {
        coccodrillo->x = -coccodrillo->sizeX;
    }

    // we update the final position in the array
    posizione[indexCocc].x = coccodrillo->x;
}


int calcola_ritardo(int index, int speed) {
    int time_to_cross = MAX_WIDTH * speed;
    int interval = time_to_cross / COCCODRILLI_FLUSSO;
    int delay = interval * (index % COCCODRILLI_FLUSSO);
    int variazioneRandom = (interval * 10) / 100;
    int variazione = rand() % variazioneRandom;
    return delay + variazione; 
}

//* DETERMINE THE SPEED OF EACH FLOW
// called once for each row so that all crocodiles in the same row have the same speed
int getSpeed(int riga){
    srand(time(NULL) + riga);  // different seed for each row
    int base_speed = 40000 + (rand() % 5) * 10000;  // 40k-80k with step of 10k
    return base_speed * (1 + (riga % 2));  // toggle between basic and double speed
}


void *proiettile(void *arg)
{
    Item coccodrillo = (*(Item*)arg);

    Item proiettile = {coccodrillo.y, coccodrillo.x, 1, 1, 'j'};
    proiettile.tid = pthread_self();
    proiettile.index = coccodrillo.index; // inherits the same index as the crocodile
    proiettile.speed = coccodrillo.speed * MOLTIPLICATORE_SPEED; // how much faster the bullet will be than the crocodile
    proiettile.direzione = coccodrillo.direzione;
    riproduci(&audio_semaphore, "sounds/Laser_Gun_Shot_06.wav");

    while (1)
    {

        if (coccodrillo.direzione == 0)
        {
            proiettile.x = 0;
            proiettile.x = 1; // to the right
        }
        else
        {
            proiettile.x = 0;
            proiettile.x = -1; // to the left
        }
        
        write_thread(&proiettile);
        usleep(proiettile.speed);
    }
}

// each crocodile keeps its own PID inside the structure, so that it can be killed in each round
void *coccodrillo_fun(void * arg)
{
    Coccodrillo_info info = (*(Coccodrillo_info*)arg);
    free(arg); // free the allocated memory

    //* DEAD BULLET
    // the structure that I will pass to the control, pretending to be a bullet to signal to the control that I am dead
    Item proiettile_defunto = {-9, 3, 1, 1, 'j'};
    proiettile_defunto.tid = 0; // will allow control to understand when bombs can be spawned
    proiettile_defunto.index = info.index; // the bullet has the same index as the crocodile (a crocodile can fire one bullet at a time)

    //* STRUCTURE INITIALIZATION
    Item coccodrillo = {info.spawnY, 0, 2, 12, 'c'};
    coccodrillo.index = info.index;
    coccodrillo.tid = pthread_self();
    coccodrillo.speed = info.speed; // this will then be used for the projectile

    // I do an or with in pid so that each number generated is different for each crocodile as it depends on their pid
    int seed = time(NULL)^(int)coccodrillo.tid;
    srand(seed);

    // depending on the heat, the crocodiles change the direction of the flow
    if (info.manche % 2 == 0) // at each round they reverse the flow
    {
        if (coccodrillo.y % 4 == 0) // the flow alternates between the crocodiles (one right and one left)
        {
            coccodrillo.x = -coccodrillo.sizeX;
            coccodrillo.direzione = 0;
        }
        else
        {
            coccodrillo.x = MAX_WIDTH;
            coccodrillo.direzione = 1;
        }
    }
    else 
        if (coccodrillo.y % 4 == 0)
        {
            coccodrillo.x = MAX_WIDTH;
            coccodrillo.direzione = 1;
        }
        else
        {
            coccodrillo.x = -coccodrillo.sizeX;
            coccodrillo.direzione = 0;
        }
    

    // bullets are spawned from MIN to MAX seconds
    int max = MAX_SEC_PROIETTILI;
    int min = MIN_SEC_PROIETTILI;

    //* INTERNAL TIMER INITIALIZATION
    int threshold = rand() % (max - min + 1) + min; // the threshold for projectile generation
    int startTime = (int) (time(NULL) & 0x7FFFFFFF);
    
    //*BULLETS
    pthread_t tid_proiettile = 0;
    int flag = 0;

    // I immediately start writing to the buffer so they are loaded immediately
    write_thread(&coccodrillo);

    //! DELAY WITH WHICH THEY WILL BREAK EQUAL
    int ritardo = calcola_ritardo(info.manche, info.speed);
    usleep(ritardo); // the delay must be calculated for each crocodile and the correct formula used for delays that depend on the flow (height at which they are located)

    while (1)
    {
        //* CROCODILE TIMER
        int currentTime = (int) (time(NULL) & 0x7FFFFFFF);
        int tempoTrascorso = (int)(currentTime-startTime); 

        coccodrillo.timer_interno_coccodrillo = tempoTrascorso; //* DEBUG
        coccodrillo.soglia = threshold; //* DEBUG

        
        if (tempoTrascorso >= threshold && flag == 0)
        {
            threshold = rand() % (max - min + 1) + min; // I set the threshold
            startTime = (int) (time(NULL) & 0x7FFFFFFF); // I reset the timer
            flag = 1;

            if (pthread_create(&tid_proiettile, NULL, &proiettile, &coccodrillo) < 0) break;;
        }

        //* VERIFY THAT THE TREAD IS DEAD
        if (tid_proiettile != 0 && pthread_tryjoin_np(tid_proiettile, NULL) == 0) // if the thread is dead
            {
                flag = 0;
                tid_proiettile = 0;
                write_thread(&proiettile_defunto);
            }
        
        if (coccodrillo.direzione == 0)
        {
            if (coccodrillo.x < MAX_WIDTH)
                coccodrillo.x++;
            else{ // we went out of bounds
                coccodrillo.x = -coccodrillo.sizeX;
                }
        }else
        {
            if (coccodrillo.x + coccodrillo.sizeX > 0)
                coccodrillo.x--;
            else // we went out of bounds
                {
                    coccodrillo.x = MAX_WIDTH;
                }
        }

        sistemaPosizione(&coccodrillo);

        // random delay in pipe writing results in different crocodile speeds
        write_thread(&coccodrillo);
        usleep(coccodrillo.speed);
    }
}

// generation will need to receive as an argument an integer called run, which will then be passed to each crocodile, this will reverse their flow
void generazione(pthread_t tid_coccodrilli[], int manche)
{
    int spawnPointY = ALTEZZA_ARGINE_TANE;
    int last_coccodrillo_x = -1;  // initialize to -1 for the first crocodile

    memset(posizione, 0, sizeof(posizione));

    for (int k = 0; k < (NUMERO_COCCODRILLI);)
    {
        spawnPointY += 2;

        int velocita = getSpeed(spawnPointY); // I pass spawnPointY to get a random rand()

        for (int j = 0; j < COCCODRILLI_FLUSSO && k < NUMERO_COCCODRILLI; j++)
        {

            Coccodrillo_info* info = malloc(sizeof(Coccodrillo_info));
            if (!info)
                {
                    endwin();
                    perror("Errore allocazione memoria: ");
                    sleep(1);
                    exit(1);
                }

            info->speed = velocita;
            info->index = k;
            info->manche = manche;
            info->spawnY = spawnPointY;

            if (pthread_create(&tid_coccodrilli[k], NULL, &coccodrillo_fun, info) > 0)
                {
                    endwin();
                    perror("Errore creazione thread");
                    exit(1);
                }
            k++;
        }
    }
}