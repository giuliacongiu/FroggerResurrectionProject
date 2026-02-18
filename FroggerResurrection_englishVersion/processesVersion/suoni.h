#ifndef SUONI_H
#define SUONI_H

#include "SDL2/SDL.h"
#include "SDL2/SDL_mixer.h"
#include <unistd.h> 
#include <string.h>

void msleep(int milliseconds);
void processoSuono(int fd);
void riproduci(int fd[], const char *nomeFile);
void riproduciLoop(int fd[], const char *nomeFile);
void fermaRiproduzione(int fd[]);
//void pausa(int fd[]);
//void riprendi(int fd[]);

#endif

