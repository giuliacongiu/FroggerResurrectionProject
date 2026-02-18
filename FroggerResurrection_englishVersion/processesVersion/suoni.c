#include "suoni.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <sys/select.h>  

#define BUFFER_SIZE 256
#define CMD_PLAY 'P'
#define CMD_LOOP 'L'
#define CMD_STOP 'S'
#define CMD_RIPRENDI 'R'

#define MAX_SUONI 10

#define CANALE_MUSICA 0
#define CANALE_SUONI 1

#define VOLUME_MUSICA 45
#define VOLUME_SUONI 47

typedef struct {
    char comando;
    char nomeFile[BUFFER_SIZE];
    int canale;
} ComandoAudio;

typedef struct {
    Mix_Chunk* chunk;
    int canale;
    char nomeFile[BUFFER_SIZE];
    bool in_uso;
} EffettoSuono;

void msleep(int milliseconds) {
    struct timespec ts;
    ts.tv_sec = milliseconds / 1000;
    ts.tv_nsec = (milliseconds % 1000) * 1000000;
    nanosleep(&ts, NULL);
}

void processoSuono(int fd) {
    ComandoAudio cmd;
    Mix_Chunk *music = NULL;
    EffettoSuono effettiSuono[MAX_SUONI] = {0};
    bool loop_attivo = false;
    fd_set readfds;
    struct timeval tv;
    
    if (SDL_Init(SDL_INIT_AUDIO) < 0) {
        fprintf(stderr, "Error SDL: %s\n", SDL_GetError());
        exit(EXIT_FAILURE);
    }
    
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        fprintf(stderr, "Error SDL_mixer: %s\n", Mix_GetError());
        SDL_Quit();
        exit(EXIT_FAILURE);
    }

    Mix_AllocateChannels(MAX_SUONI + 1);

    Mix_Volume(CANALE_MUSICA, VOLUME_MUSICA);
    for (int i = 0; i < MAX_SUONI; i++)
    {
        Mix_Volume(i, VOLUME_SUONI);
    }
    
    while (1) {
        FD_ZERO(&readfds);
        FD_SET(fd, &readfds);
        tv.tv_sec = 0;
        tv.tv_usec = 10000; // 10ms timeout

        int ret = select(fd + 1, &readfds, NULL, NULL, &tv);
        
        if (ret > 0 && FD_ISSET(fd, &readfds)) {
            ssize_t bytes_read = read(fd, &cmd, sizeof(ComandoAudio));
            if (bytes_read <= 0) break; // closed pipe or error

            switch(cmd.comando) {
                case CMD_PLAY:
                    int slot = -1; 
                    for (int i = 0; i < MAX_SUONI; i++)
                    {
                        if (!effettiSuono[i].in_uso){ // find a free slot for the new sound
                            slot = i;
                            break;
                        }
                    }
                    if (slot >= 0){
                        effettiSuono[slot].chunk = Mix_LoadWAV(cmd.nomeFile);
                        if (effettiSuono[slot].chunk){
                            effettiSuono[slot].in_uso = true;
                            strncpy(effettiSuono[slot].nomeFile, cmd.nomeFile, BUFFER_SIZE - 1);
                            Mix_VolumeChunk(effettiSuono[slot].chunk, VOLUME_SUONI);
                            effettiSuono[slot].canale = Mix_PlayChannel(-1, effettiSuono[slot].chunk, 0);

                            if (effettiSuono[slot].canale == -1){
                                Mix_FreeChunk(effettiSuono[slot].chunk);
                                effettiSuono[slot].in_uso = false;
                            }
                        }
                    }
                    
                    break;
                    
                case CMD_LOOP:
                    if (music) Mix_FreeChunk(music);
                    music = Mix_LoadWAV(cmd.nomeFile);
                    if (music) {
                        Mix_VolumeChunk(music, VOLUME_MUSICA);
                        loop_attivo = true;
                        Mix_PlayChannel(CANALE_MUSICA, music, -1); // -1 is used for the infinite loop
                    }
                    break;
                    
                case CMD_STOP:
                    if (cmd.canale == CANALE_MUSICA){
                        loop_attivo = false;
                        Mix_HaltChannel(CANALE_MUSICA);
                        if (music){
                            Mix_FreeChunk(music);
                            music = NULL;
                        }
                    } else {
                        Mix_HaltChannel(cmd.canale);
                    }
                    break;
            }
        }
        for (int i = 0; i < MAX_SUONI; i++)
        {
            if(effettiSuono[i].in_uso && !Mix_Playing(effettiSuono[i].canale)){
                Mix_FreeChunk(effettiSuono[i].chunk);
                effettiSuono[i].in_uso = false;
            }
        }
        msleep(10);
    }

    if(music) Mix_FreeChunk(music);
    for (int i = 0; i < MAX_SUONI; i++)
    {
        if (effettiSuono[i].in_uso){
            Mix_FreeChunk(effettiSuono[i].chunk);
        }
    }
    
    Mix_CloseAudio();
    SDL_Quit();
    close(fd);
}

void riproduci(int fd[], const char *nomeFile) {
    ComandoAudio cmd;
    cmd.comando = CMD_PLAY;
    cmd.canale = CANALE_SUONI;
    strncpy(cmd.nomeFile, nomeFile, BUFFER_SIZE - 1);
    cmd.nomeFile[BUFFER_SIZE - 1] = '\0';
    write(fd[1], &cmd, sizeof(ComandoAudio));
}

void riproduciLoop(int fd[], const char *nomeFile) {
    ComandoAudio cmd;
    cmd.comando = CMD_LOOP;
    cmd.canale = CANALE_MUSICA;
    strncpy(cmd.nomeFile, nomeFile, BUFFER_SIZE - 1);
    cmd.nomeFile[BUFFER_SIZE - 1] = '\0';
    write(fd[1], &cmd, sizeof(ComandoAudio));
}

void fermaRiproduzione(int fd[]) {
    ComandoAudio cmd;
    cmd.comando = CMD_STOP;
    cmd.canale = CANALE_MUSICA;
    cmd.nomeFile[0] = '\0';
    write(fd[1], &cmd, sizeof(ComandoAudio));
}