// this file will allow us to abstract the producer-consumer communication via the bounded buffer,
// making it much easier to convert from processes to threads
#include <stdio.h>
#include <semaphore.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>
#include <ncurses.h>

#include "thread_abs.h"
#include "main.h"

Item buffer[DIM_BUFFER];

sem_t sem_liberi, sem_occupati, audio_semaphore;
pthread_mutex_t mutex_produttori, audio_mutex;  // mutex to protect write access to the index

int i_scrivi = 0;  // shared writing index between producers

void inizializza_meccanismi_sincronizzazione()
{
    sem_init(&audio_semaphore, 0, 0);
    pthread_mutex_init(&audio_mutex, NULL);

    sem_init(&sem_occupati, 0, 0); // at the beginning, 0 elements are present in the bufferAt the beginning, 0 elements are present in the buffer
    sem_init(&sem_liberi, 0, DIM_BUFFER); // at the beginning all the buffer places are free
    pthread_mutex_init(&mutex_produttori, NULL); // initialize the mutex for producers
}

void dealloca_meccanismi_sincronizzazione()
{
    sem_destroy(&audio_semaphore);
    pthread_mutex_destroy(&audio_mutex);
    
    sem_destroy(&sem_occupati);
    sem_destroy(&sem_liberi);
    pthread_mutex_destroy(&mutex_produttori);
}

void wait_produttore()
{
    sem_wait(&sem_liberi);
}

void signal_produttore()
{
    sem_post(&sem_occupati); 
}

void wait_consumatore() 
{
    sem_wait(&sem_occupati);
}

void signal_consumatore()
{ 
    sem_post(&sem_liberi); 
}

int get_contatore_occupati()
{
    int contatore_occupati;
    sem_getvalue(&sem_occupati, &contatore_occupati);
    return contatore_occupati;
}

int read_thread(Item *item)
{
    int status;
    static int i_leggi = 0;  // reading index
    

    int occupati = get_contatore_occupati();
    if (occupati == 0)
        {
            status = 1;
            return status;
        }


    // wait until there is an element to read from the buffer
    wait_consumatore();
    
    //? CRITICAL SECTION
    
    (*item) = buffer[i_leggi];
    i_leggi = (i_leggi + 1) % DIM_BUFFER;

    // reports that you have just freed up a spot from the buffer
    signal_consumatore();

    // returns the read element
    return occupati; //! FIRST IT RETURNED STATUS, NOW IT RETURNED BUSY, BUT ONLY FOR DEBUG
}

void write_thread(Item *arg)
{
    Item *temp = arg;
    int pos_scrittura;

    // wait until there is a free space in the buffer to write
    wait_produttore();
    
    // critical Section: access to the write index
    pthread_mutex_lock(&mutex_produttori);
    pos_scrittura = i_scrivi;
    i_scrivi = (i_scrivi + 1) % DIM_BUFFER;
    pthread_mutex_unlock(&mutex_produttori);
    
    // write to buffer
    buffer[pos_scrittura] = (*temp);

    // report that you have just taken a buffer space: new item available
    signal_produttore();
}