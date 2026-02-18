#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

//#include <sys/types.h>
#include <ncurses.h>
#include <time.h>
#include <fcntl.h>

#include <string.h>
#include <signal.h> //used to understand when children are killed

#include "main.h"
#include "suoni.h"

int calcola_ritardo(int index, int speed) {
    int time_to_cross = MAX_WIDTH * speed;
    int interval = time_to_cross / COCCODRILLI_FLUSSO;
    int delay = interval * (index % COCCODRILLI_FLUSSO);
    int variazioneRandom = (interval * 10) / 100;
    int variazione = rand() % variazioneRandom;
    return delay + variazione; 
}

//*DETERMINE THE SPEED OF EACH FLOW
//Called once for each row so that all crocodiles in the same row have the same speed
int getSpeed(int riga){
    srand(time(NULL) + riga);  // Different seed for each row
    int base_speed = 40000 + (rand() % 5) * 10000;  // 40k-80k with steps of 10k
    return base_speed * (1 + (riga % 2));  // Toggle between basic and double speed
}

void proiettile(int fd[], Item coccodrillo, int fd_suono[])
{
    Item proiettile = {coccodrillo.y, coccodrillo.x, 1, 1, 'j'};
    proiettile.pid = getpid();
    proiettile.index = coccodrillo.index; // inherits the same index as the crocodile
    proiettile.speed = coccodrillo.speed * MOLTIPLICATORE_SPEED; //how much faster the bullet will be than the crocodile
    riproduci(fd_suono, "sounds/Laser_Gun_Shot_06.wav");

    // if it goes from left to right the bomb has an offset of the length of the crocodile
    if (coccodrillo.direzione == 0)
        proiettile.x += coccodrillo.sizeX;

    close(fd[PIPE_READ]);

    while (1)
    {
        if (coccodrillo.direzione == 0)
        {
            proiettile.x++;
        }else
        {
            proiettile.x--;
        }

        write(fd[PIPE_WRITE], &proiettile, sizeof(Item));
        usleep(proiettile.speed);
    }
    _exit(0);
}

// each crocodile keeps its own PID inside the structure, so that it can be killed in each round
void coccodrillo(int fd[], int i, int spawnY, int speed, int manche, int fd_suono[])
{
    // the structure that I will pass to the control, pretending to be a bullet to signal to the control that I am dead
    Item proiettile_defunto = {-1, 3, 1, 1, 'j'};
    proiettile_defunto.index = i; //il proiettile ha lo stesso index del coccodrillo (un coccodrillo può spare un proiettile per volta)

    //* STRUCTURE INITIALIZATION
    Item coccodrillo = {spawnY, 0, 2, 12, 'c'};
    coccodrillo.index = i;
    coccodrillo.pid = getpid();
    coccodrillo.speed = speed; // this will then be used for the projectile

    // I do an xor with in pid so that each number generated is different for each crocodile as it depends on their pid
    int seed = time(NULL)^(int)coccodrillo.pid;
    srand(seed);

    // depending on the heat, the crocodiles change the direction of the flow
    if (manche % 2 == 0) //ad ogni manche invertono il flusso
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
    

    close(fd[PIPE_READ]);

    // bullets are spawned from MIN to MAX seconds
    int max = MAX_SEC_PROIETTILI;
    int min = MIN_SEC_PROIETTILI;

    // internal timer initialization
    int threshold = rand() % (max - min + 1) + min; // the threshold for projectile generation
    int startTime = (int) (time(NULL) & 0x7FFFFFFF);
    
    // BULLETS
    pid_t pid_proiettile = -1;
    int status = -1;
    int flag = 0;

    // I immediately start writing in the pipe so they are immediately loaded into their structures
    write(fd[PIPE_WRITE], &coccodrillo, sizeof(Item));

    //* DELAY WITH WHICH THEY WILL BREAK EQUAL
    int ritardo = calcola_ritardo(i, speed);
    usleep(ritardo);

    int ritardo_respawn = 200000 * (i % COCCODRILLI_FLUSSO);

    while (1)
    {
        //* CROCODILE TIMER
        int currentTime = (int) (time(NULL) & 0x7FFFFFFF);
        int tempoTrascorso = (int)(currentTime-startTime); 

        coccodrillo.timer_interno_coccodrillo = tempoTrascorso; //* DEBUG
        coccodrillo.soglia = threshold; //* DEBUG

        if (tempoTrascorso >= threshold && flag == 0)
        {
            threshold = rand() % (max - min + 1) + min; // threshold setting
            startTime = (int) (time(NULL) & 0x7FFFFFFF); // timer reset

            pid_proiettile = fork();

            flag = 1;

            if (pid_proiettile == 0)
            {
                proiettile(fd, coccodrillo, fd_suono);
            }
        }


        // if the bullet exists we do the waitpid
        if (pid_proiettile != -1)
            waitpid(pid_proiettile, &status, WNOHANG);

        // we check the child's exit status, if it is terminated due to a signal then
        if (WIFSIGNALED(status))
        {
            flag = 0;
            status = -1;
            write(fd[PIPE_WRITE], &proiettile_defunto, sizeof(Item)); // I write on the pipe in the name of the bullet to make it appear dead at the check
        }

        if (coccodrillo.direzione == 0)
        {
            if (coccodrillo.x < MAX_WIDTH)
            {
                coccodrillo.x++;
                write(fd[PIPE_WRITE], &coccodrillo, sizeof(Item));
            }
            else{ // we went out of bounds
                    usleep(500000);
                    coccodrillo.x = -coccodrillo.sizeX;
                }
        }else
        {
            if (coccodrillo.x + coccodrillo.sizeX > 0)
               {
                coccodrillo.x--; 
                write(fd[PIPE_WRITE], &coccodrillo, sizeof(Item));
               }
            else // we went out of bounds
                {;
                    usleep(100000);
                    coccodrillo.x = MAX_WIDTH;
                }
        }

        usleep(coccodrillo.speed);
    }
    
    _exit(0); // just in case
}

// generation will receive as an argument an integer called run, which will then be passed to each crocodile to reverse their flow
void generazione(int fd[], int manche, int fd_suono[])
{
    pid_t container_pid_coccodrillo[NUMERO_COCCODRILLI];
    int spawnPointY = ALTEZZA_ARGINE_TANE;

    for (int k = 0; k < (NUMERO_COCCODRILLI);)
    {
        spawnPointY += 2;
        if (spawnPointY >= MAX_HEIGHT-ALTEZZA_ARGINE_INFERIORE) break; // just in case

        int velocita = getSpeed(spawnPointY); // pass spawnPointY to get a random seed

        for (int j = 0; j < COCCODRILLI_FLUSSO && k < NUMERO_COCCODRILLI; j++)
        {     
            container_pid_coccodrillo[k] = fork();

            if (container_pid_coccodrillo[k] == 0)
            {   
                coccodrillo(fd, k, spawnPointY, velocita, manche, fd_suono);
            }
            k++; 
        }
    }
}