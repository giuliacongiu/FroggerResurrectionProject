#ifndef THREAD_ABS
#define THREAD_ABS

#define DIM_BUFFER 400

#include "main.h"

int read_thread(Item *item);
void write_thread(Item *arg);
void inizializza_meccanismi_sincronizzazione();
void dealloca_meccanismi_sincronizzazione();

#endif