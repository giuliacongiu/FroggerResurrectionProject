// la struttura che conterrà tutte le informazioni

#ifndef MAIN_H
#define MAIN_H

#include <sys/types.h>
#include <time.h>

//* IMPOSTAZIONI GENERALI
#define DELAY_PRINCIPALE 20 //Lo utilizziamo per limitare i cicli del while così da migliorare le performance
#define DELAY_INPUT_PLAYER_AFTER_NEW_MANCHE 100000 //(verrà moltiplicato per 10)
#define LIVES_COUNT 3

#define COUNTDOWN_INIZIO_PARTITA 3 //in secondi
#define TEMPO_PARTITA 120 //singola manche in secondi

#define MAX_WIDTH 80
#define MAX_HEIGHT 28 //!DEVE ESSERE SEMPRE PARI
#define ALTEZZA_ARGINE_INFERIORE 4
#define ALTEZZA_ARGINE_TANE 6 // tane incluse (che hanno un'altezza di 4)

#define PLAYER_START_POSITION_Y MAX_HEIGHT - 2 - 2 //altezza player - spazio barra timer
#define PLAYER_START_POSITION_X (MAX_WIDTH/2)-4

#define NUMERO_TANE 5

#define MAX_HEIGHT_SCORE 6

//* PIPE
#define PIPE_READ 0
#define PIPE_WRITE 1

//* BOMBE
#define NUMERO_BOMBE 2 //MAX 2
#define VELOCITA_BOMBE 30000 //in microsecondi

//* COCCODRILLI
//IL NUMERO DEI COCCODRILLI DEFINISCE ANCHE IL NUMERO DEI PROIETTILI, IN QUANTO OGNI COCCODRILLI PUÒ GENERARE 1 PROIETTILE PER VOLTA
#define COCCODRILLI_FLUSSO 2
#define NUMERO_COCCODRILLI COCCODRILLI_FLUSSO * ((MAX_HEIGHT-2) - ALTEZZA_ARGINE_INFERIORE - ALTEZZA_ARGINE_TANE )/2

//* PROIETTILI
#define NUMERO_PROIETTILI NUMERO_COCCODRILLI
#define MOLTIPLICATORE_SPEED 0.3 //di quanto il proiettile sarà più veloce del coccodrillo (un numero minore implica una velocità maggiore, stiamo riducendo il delay)

//il range entro il quale il coccodrillo para i proiettili da MIN secondi a MAX secondi
#define MIN_SEC_PROIETTILI 2
#define MAX_SEC_PROIETTILI 8


//posY, posX, sizeY, sizeX, type, sprite, indexCoccodrillo, pidOggetti
typedef struct item_str
{
    int y, x, sizeY, sizeX;
    
    //questa variabile serve come identificatore alla pipe per smistare il traffico in arrivo
    //p = Player
    //c = coccodrillo
    //b = bomba
    //j = proiettile
    char type;

    char sprite[14][14];

    //questo valore contiene l'indice dell'oggetto che è stato generato tramite for
    //esempio: nella generazione del coccodrillo viene fatto in un for, ogni coccodrillo sarà identificato tramite un indice e questo servirà poi al controllo
    //i proiettili ereditano poi questo indice
    unsigned int index;

    //Salvare il pid permetterà ai coccodrilli, proiettili e bombe di essere uccisi dal controllo
    pid_t pid;

    unsigned int speed;
    //qua dentro verrà conservata la velocità del coccodrillo, per permettere ai proiettili di prendere il valore
    //e aumentarlo di un po' in modo che superino il coccodrillo

    unsigned int direzione; 

    int pressed_key; //tasti che il player sta premendo, servono al controllo per eventuali debug e menu di pausa
    int flagNuovaManche; //serve per indicare al player che alla nuova manche deve resettare i suoi valori
    int max_bombe; //contatore di bombe del player

    int timer_interno_coccodrillo; //*DEBUG - per i proiettili
    int soglia; //*DEBUG
    int counterDebug; //*PER DEBUG
    
}Item;

//struttura che usiamo per tenere traccia della posizione delle tane e delle loro coordinate per stampare la chiusura
typedef struct TanaPosition_str 
{
    int x_start;
    int x_end; 
    int chiudi_x;
    int chiudi_y;
} TanaPosition;

#endif
