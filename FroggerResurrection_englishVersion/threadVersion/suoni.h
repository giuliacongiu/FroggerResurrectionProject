#ifndef SUONI_H
#define SUONI_H

#include "SDL2/SDL.h"
#include "SDL2/SDL_mixer.h"
#include <unistd.h>
#include <string.h>
#include <semaphore.h>


void msleep(int milliseconds);
void* processoSuono(void* arg);
void riproduci(sem_t* sem, const char *nomeFile);
void riproduciLoop(sem_t* sem, const char *nomeFile);
void fermaRiproduzione(sem_t* sem);
//void pausa(sem_t* sem);
//void riprendi(sem_t* sem);

#endif