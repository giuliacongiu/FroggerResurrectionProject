#include "suoni.h"
#include "thread_abs.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <pthread.h>

#define BUFFER_SIZE 256

#define CMD_PLAY 'P'
#define CMD_LOOP 'L'
#define CMD_STOP 'S'
#define CMD_PAUSA 'T'
#define CMD_RIPRENDI 'R'

#define MAX_SUONI 10 // at the same time

#define CANALE_MUSICA 0
#define CANALE_SUONI 1

#define VOLUME_MUSICA 45
#define VOLUME_SUONI 47

extern sem_t audio_semaphore; // synchronize the main thread and the audio thread
extern pthread_mutex_t audio_mutex;

// this structure is used to pass the command, the file to play and the channel (music or sound)
typedef struct {
    char comando; 
    char nomeFile[BUFFER_SIZE];
    int canale;
} ComandoAudio;

// this structure is used to manage the actual sound
typedef struct {
    Mix_Chunk *chunk; // load the sound into memory
    int canale; // which channel
    char nomeFile[BUFFER_SIZE];
    bool in_uso; // true if sound is playing
} EffettoSuono;

// it is used to save the audio state globally
typedef struct {
    Mix_Chunk *music; // music loop
    EffettoSuono effettiSuono[MAX_SUONI];
    bool loop_attivo; // true if music is playing
    bool thread_running;
    ComandoAudio ultimoComando; // last command received
} AudioState;

static AudioState audioState = {0};

void msleep(int milliseconds) {
    struct timespec ts;
    ts.tv_sec = milliseconds / 1000;
    ts.tv_nsec = (milliseconds % 1000) * 1000000;
    nanosleep(&ts, NULL);
}

void* processoSuono(void* arg) { // the thread here is completely independent from the main thread
    if (SDL_Init(SDL_INIT_AUDIO) < 0) { // initialize sdl
        fprintf(stderr, "Error SDL: %s\n", SDL_GetError());
        return NULL;
    }
    
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) { // open audio device (sdl)
        fprintf(stderr, "Error SDL_mixer: %s\n", Mix_GetError());
        SDL_Quit();
        return NULL;
    }

    Mix_AllocateChannels(MAX_SUONI + 1); // sounds + 1 music

    Mix_Volume(CANALE_MUSICA, VOLUME_MUSICA); // vol music
    for (int i = 0; i < MAX_SUONI; i++) {
        Mix_Volume(i, VOLUME_SUONI); // vol sounds
    }

    // initialize audio state
    audioState.music = NULL; // no music 
    audioState.loop_attivo = false; // no loop
    audioState.thread_running = true; // it helps us understand whether to continue the thread

    ComandoAudio cmd;

    memset(&cmd, 0, sizeof(ComandoAudio)); 

    while (audioState.thread_running) {
        // the thread is stopped until it receives a command
        sem_wait(&audio_semaphore); // sinc1

        // copy the command into a variable atomically
        // so it is protected from concurrent changes in the main thread
        pthread_mutex_lock(&audio_mutex); 
        cmd = audioState.ultimoComando;   // sc
        pthread_mutex_unlock(&audio_mutex);

        switch(cmd.comando) {
            case CMD_PLAY: {
                int slot = -1; 
                for (int i = 0; i < MAX_SUONI; i++) {
                    if (!audioState.effettiSuono[i].in_uso) {
                        slot = i;
                        break;
                    }
                }
                if (slot >= 0) { //se è libero
                    audioState.effettiSuono[slot].chunk = Mix_LoadWAV(cmd.nomeFile); // load the sound
                    if (audioState.effettiSuono[slot].chunk) {
                        audioState.effettiSuono[slot].in_uso = true; 
                        // save file name
                        strncpy(audioState.effettiSuono[slot].nomeFile, cmd.nomeFile, BUFFER_SIZE - 1);

                        Mix_VolumeChunk(audioState.effettiSuono[slot].chunk, VOLUME_SUONI); // set the volume
                        audioState.effettiSuono[slot].canale = Mix_PlayChannel(-1, audioState.effettiSuono[slot].chunk, 0); // play

                        // check for errors
                        if (audioState.effettiSuono[slot].canale == -1) {
                            fprintf(stderr, "Audio playback error: %s\n", Mix_GetError());
                            Mix_FreeChunk(audioState.effettiSuono[slot].chunk);
                            audioState.effettiSuono[slot].in_uso = false;
                        }
                    } else {
                        fprintf(stderr, "Audio loading error: %s\n", Mix_GetError());
                    }
                }
                break;
            }
            case CMD_LOOP: {
                if (audioState.music) Mix_FreeChunk(audioState.music);
                audioState.music = Mix_LoadWAV(cmd.nomeFile);
                if (audioState.music) {
                    Mix_VolumeChunk(audioState.music, VOLUME_MUSICA);
                    audioState.loop_attivo = true;
                    Mix_PlayChannel(CANALE_MUSICA, audioState.music, -1); // -1 is for infinite loop
                } else {
                    fprintf(stderr, "Loop music loading error: %s\n", Mix_GetError());
                }
                break;
            }
            case CMD_STOP: {
                if (cmd.canale == CANALE_MUSICA) {
                    audioState.loop_attivo = false; // if it's false stop everything

                    Mix_HaltChannel(CANALE_MUSICA);
                    if (audioState.music) {
                        Mix_FreeChunk(audioState.music);
                        audioState.music = NULL;
                    }
                } else {
                    Mix_HaltChannel(cmd.canale);
                }
                break;
            }

            case CMD_RIPRENDI: {
                if (cmd.canale == CANALE_MUSICA && audioState.loop_attivo) {
                    Mix_Resume(CANALE_MUSICA); // music continue
                }
                if (cmd.canale < MAX_SUONI) {
                    Mix_Resume(cmd.canale); // effect continue
                }
                break;
            }
        }

        // after processing finishes reset the command
        pthread_mutex_lock(&audio_mutex);
        audioState.ultimoComando.comando = 0; // sc
        pthread_mutex_unlock(&audio_mutex);

        for (int i = 0; i < MAX_SUONI; i++) {
            if (audioState.effettiSuono[i].in_uso && !Mix_Playing(audioState.effettiSuono[i].canale)) {
                Mix_FreeChunk(audioState.effettiSuono[i].chunk); // frees memory
                audioState.effettiSuono[i].in_uso = false;
            }
        }

        msleep(10);
    }

    // resources are freed up
    if (audioState.music) Mix_FreeChunk(audioState.music);
    for (int i = 0; i < MAX_SUONI; i++) {
        if (audioState.effettiSuono[i].in_uso) {
            Mix_FreeChunk(audioState.effettiSuono[i].chunk);
        }
    }
    
    Mix_CloseAudio();
    SDL_Quit();

    return NULL;
}

void riproduci(sem_t* sem, const char *nomeFile) {
    ComandoAudio cmd = {0};
    cmd.comando = CMD_PLAY;
    cmd.canale = CANALE_SUONI;
    strncpy(cmd.nomeFile, nomeFile, BUFFER_SIZE - 1);
    cmd.nomeFile[BUFFER_SIZE - 1] = '\0';

    // write the command atomically
    pthread_mutex_lock(&audio_mutex);
    audioState.ultimoComando = cmd; //sc
    pthread_mutex_unlock(&audio_mutex);

    sem_post(sem); // if the audio thread was waiting, wake it up (sinc2)
}

void riproduciLoop(sem_t* sem, const char *nomeFile) {
    ComandoAudio cmd = {0};
    cmd.comando = CMD_LOOP;
    cmd.canale = CANALE_MUSICA;
    strncpy(cmd.nomeFile, nomeFile, BUFFER_SIZE - 1);
    cmd.nomeFile[BUFFER_SIZE - 1] = '\0';

    pthread_mutex_lock(&audio_mutex);
    audioState.ultimoComando = cmd; // sc
    pthread_mutex_unlock(&audio_mutex);

    sem_post(sem);
}

void fermaRiproduzione(sem_t* sem) {
    ComandoAudio cmd = {0};
    cmd.comando = CMD_STOP;
    cmd.canale = CANALE_MUSICA;
    cmd.nomeFile[0] = '\0';

    pthread_mutex_lock(&audio_mutex);
    audioState.ultimoComando = cmd;
    pthread_mutex_unlock(&audio_mutex);

    sem_post(sem);
}