#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <ncurses.h>
#include <unistd.h>
#include <time.h>

#include <locale.h>
#include <pthread.h>
#include <errno.h>

#include "main.h"
#include "coccodrilli.h"
#include "sprite.h"
#include "suoni.h"
#include "thread_abs.h"
#include "player.h"

extern sem_t audio_semaphore;
static int music_playing = 0;

//* FOR BOMBS AND BULLETS
void uccidi_se_fuori(Item item[], int array_supporto[], int len)
{
    for (int i = 0; i < len; i++)
    {   
        if (item[i].type == 'b')
        {
            if ((item[i].x > MAX_WIDTH || item[i].x < 0) && item[i].tid != 0)
            {
                item[i].y = -1; // I reset this value and set the index as available again, but in theory it is no longer needed, it is performed inside the frog and crocodile
                pthread_cancel(item[i].tid);
                item[i].tid = 0;
            }
        }else if (item[i].type == 'j')
        {
            if ((item[i].x > MAX_WIDTH || item[i].x < 0) && item[i].tid != 0)
            {
                // we move the bullets off the map to a safe place until the control stops reading the queue of bullets that are already dead
                item[i].x = MAX_WIDTH/2;
                item[i].y = -10;
                
                item[i].y = -1; // I reset this value and set the index as available again, but in theory it is no longer needed, it is performed inside the frog and crocodile
                pthread_cancel(item[i].tid);
                item[i].tid = 0;
            }
        }
    }
}


// 0 if you are not dead, 1 if you are dead, if 2 we have finished the draw
int nuova_manche(int motivo, Item *player, Item coccodrillo[], Item proiettile[], Item bomba[], pthread_t tid_coccodrilli[], int *manche, int* score, int *vite, WINDOW* win, time_t *time_inizio_partita, int array_supporto_bombe[], int *blocca_movimento_giocatore)
{

    (*blocca_movimento_giocatore) = 1;
    schermata_nuova_manche(win, motivo);
    fermaRiproduzione(&audio_semaphore);
    music_playing = 0;

    (*manche)++;
    int status;

    if (motivo == 1)
    {
            // we take away 100 points if you die
        if ((*score) <= 50)
            (*score) = 0;
        else
            (*score) -= 100;

        (*vite)--;
        if ((*vite) == 0)
            return 0;

    }

    //* I KILL ALL PROCESSES
    for (int i = 0; i < NUMERO_COCCODRILLI; i++) {
        if (coccodrillo[i].y != -1 && coccodrillo[i].tid != 0) {
            if ((status = pthread_cancel(coccodrillo[i].tid)) != 0)
                {
                    endwin();
                    printf("Coccodrillo di indice: %d", i);
                    perror("errore: ");
                    exit(1);
                }
                    

        }
    }
    
    for (int i = 0; i < NUMERO_BOMBE; i++) {
        if (bomba[i].y != -1 && coccodrillo[i].tid != 0) {
            if ((status = pthread_cancel(bomba[i].tid)) != 0)
                {
                    endwin();
                    printf("Bomba di indice: %d", i);
                    perror("errore: ");
                    exit(1);
                }
        }
    }
    
    for (int i = 0; i < NUMERO_PROIETTILI; i++) {
        if (proiettile[i].y != -1 && proiettile[i].tid != 0) {
            if ((status = pthread_cancel(proiettile[i].tid)) != 0)
                {
                    endwin();
                    printf("Proiettile di indice: %d", i);
                    perror("errore: ");
                    exit(1);
                }
        }
    }


    Item temp; // garbage container

    // I set a delay to make sure the processes are finished
    usleep(50000);

    // I clear the buffer
    while (read_thread(&temp) != 1){}
    
    //*  RESET OF STRUCTURES
    for (int i = 0; i < NUMERO_COCCODRILLI; i++)
    {
        coccodrillo[i].y = -1;
        coccodrillo[i].tid = 0;
    }
    
    for (int i = 0; i < NUMERO_BOMBE; i++)
    {
        bomba[i].y = -1;
        bomba[i].tid = 0;
    }
    
    for (int i = 0; i < NUMERO_PROIETTILI; i++)
    {
        proiettile[i].y = -1;
        proiettile[i].tid = 0;
    }
    
    player->x = PLAYER_START_POSITION_X;
    player->y = PLAYER_START_POSITION_Y;

    riproduciLoop(&audio_semaphore, "sounds/POL-chubby-cat-short.wav");
    music_playing = 1;

    for (int i = 0; i < NUMERO_BOMBE; i++)
        array_supporto_bombe[i] = 0;

    // se il motivo è 2 la fine della partita saltiamo la generazione e il reset del tempo 
    if (motivo == 2)
        return 0;

    generazione(tid_coccodrilli, (*manche));
    (*time_inizio_partita) = time(NULL);

    return 0;
}

// I use it to initialize the y-1 of the structures
void inizializza_struttura(Item item[], unsigned int len)
{
    for (int i = 0; i < len; i++)
    {
        item[i].y = -1;
        item[i].tid = 0;
    }
}

// 0 no collision, 1 den collision, -1 wall collision
int check_tana_collision(TanaPosition tana_positions[], Item *player, int tana[], int *flag_collisione, int *taneChiuse, int *score)
{
    // if we are not in y = -2 (the height of the dens)
    if (player->y != 2)
    {
        (*flag_collisione) = 0;
    }

    // if we are at the height of the dens and in a den
    for (int i = 0; i < NUMERO_TANE; i++)
    {
        if (player->x >= tana_positions[i].x_start && player->x <= tana_positions[i].x_end && player->y == 2 && tana[i] == 0 && (*flag_collisione) == 0)
        {
            riproduci(&audio_semaphore, "sounds/Get_Item_07.wav");

            (*flag_collisione) = 1;
            tana[i] = 1;
            (*taneChiuse)++;
            (*score) += 500;

            // when the number of closed dens is equal to the maximum, the control takes care of it
            if ((*taneChiuse) < NUMERO_TANE)
            {
                return 1;
            }
        }
            
    }

    // otherwise we hit the wall
    if ((*flag_collisione) == 0 && (*taneChiuse) < NUMERO_TANE && player->y == 2)
    {
        (*flag_collisione) = 1;

        // 10 extra penalty points if you miss the den
        if ((*score) <= 30)
            (*score) = 0;
        else
            (*score) -= 30;

        return -1;
    }

    return 0;
}

void inizializza_struttura_locale(Item* item, char type)
{
    if (type == 'p')
        {
            item->y = PLAYER_START_POSITION_Y;
            item->x = PLAYER_START_POSITION_X;
            item->type = type;
        }
}

void leggi_coordinate(Item *temp, Item *item)
{
    item->type = temp->type;
    item->index = temp->index;
    item->tid = temp->tid;
    item->sizeX = temp->sizeX;
    item->sizeY = temp->sizeY;
    item->max_bombe = temp->max_bombe;
    item->pressed_key = temp->pressed_key;

    if (temp->type == 'p')
    {
        if (temp->y > 0)
        {
            if (item->y < MAX_HEIGHT-item->sizeY-2/*timer height*/) 
                item->y+=2;
        }
        else if (temp->y < 0)
        {
            if (item->y > 2) 
                item->y-=2;
        }
        
        if (temp->x > 0) // to the right
        {
            if (item->x < MAX_WIDTH-item->sizeX) // let's check that we are not within the limits of the map
                    item->x+=4;
        }
        else if (temp->x < 0) // to the left
        {
            if (item->x >= item->sizeX)
                item->x-=4;
        }
    }
    else if (temp->type == 'b' || temp->type == 'j')
    {
        if (temp->x > 0) // to the right
        {
            item->x+=1;
        }
        else if (temp->x < 0) // to the left
        {
            item->x-=1;
        }
    }
}

void debug_viewer(WINDOW *win, int *index, Item coccodrillo[], int *debug_counter)
{                
    mvwprintw(win, 1, 1, "index debugger: %d | type: %c | tid: NA", (*index), coccodrillo[(*index)].type);
    mvwprintw(win, 2, 1, "index item: %d| y: %d, x: %d, sizeY: %d, SizeX: %d",coccodrillo[(*index)].index, coccodrillo[(*index)].y, coccodrillo[(*index)].x, coccodrillo[(*index)].sizeY, coccodrillo[(*index)].sizeX);
    mvwprintw(win, 3, 1, "debug counter: %d | item debug counter: %d", (*debug_counter), coccodrillo[(*index)].counterDebug);
}


/*
 ██████  ██████  ███    ██ ████████ ██████   ██████  ██      ██       ██████  
██      ██    ██ ████   ██    ██    ██   ██ ██    ██ ██      ██      ██    ██ 
██      ██    ██ ██ ██  ██    ██    ██████  ██    ██ ██      ██      ██    ██ 
██      ██    ██ ██  ██ ██    ██    ██   ██ ██    ██ ██      ██      ██    ██ 
 ██████  ██████  ██   ████    ██    ██   ██  ██████  ███████ ███████  ██████                                                                                                                                                                                              
*/

void *controllo(void *arg)
{
    setlocale(LC_ALL, ""); // is used to support UTF-8

    initscr();
    noecho();
    cbreak();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);

    int debug_counter = 0; // counter used for debugging

    //* WE INITIALIZE TID CROCODILES AND CALL THE GENERATION FUNCTION
    pthread_t tid_coccodrilli[NUMERO_COCCODRILLI];
    generazione(tid_coccodrilli, 0); // SEGFAULT PROBLEM IN BULLETS

    //* I INITIALIZE THE DENTS
    TanaPosition tana_positions[NUMERO_TANE] = {
    {8, 11, 9, 16}, //T0
    {22, 25, 23, 30}, //T1
    {36, 40, 37, 44}, //T2
    {50, 54, 51, 58}, //T3
    {64, 68, 65, 72} //T4
    };

    WINDOW *w1;
    WINDOW *w2;
    // we initialize the w1 (score) window
    w1 = newwin(MAX_HEIGHT_SCORE, MAX_WIDTH, 0 , 0);
    box(w1, ACS_VLINE, ACS_HLINE);

    // I initialize the w2 window (game window)
    w2 = newwin(MAX_HEIGHT, MAX_WIDTH, getmaxy(w1), 0);
    box(w2, ACS_VLINE, ACS_HLINE);

    //* DECLARATION AND INITIALIZATION OF STRUCTURES    
    // I initialize the first value to -1. I use this to prevent attempts to read values ​​that have not yet been initialized
    
    //? LOCAL STRUCTURES
    Item temp = {-1}; // data temporarily saved as it enters the pipe before being routed
    Item player = {-1};
    Item bomba[NUMERO_BOMBE];

    //? STRUCTURES ON THREADS
    Item coccodrillo[NUMERO_COCCODRILLI];
    Item proiettile[NUMERO_COCCODRILLI]; // this implies 1 bullet per crocodile (until the bullet[s] dies the crocodile[s] cannot spawn another)


    inizializza_struttura_locale(&player, 'p');

    inizializza_struttura(bomba, NUMERO_BOMBE);
    inizializza_struttura(coccodrillo, NUMERO_COCCODRILLI);
    inizializza_struttura(proiettile, NUMERO_COCCODRILLI);

    int tana[NUMERO_TANE]; // we keep track of open and closed dens
    for (int i = 0; i < NUMERO_TANE; i++)
        tana[i] = 0;

    //* VARIABLES FOR COLLISION MANAGEMENT AND MOVEMENT ON CROCODILES
    int distanza = 0;
    int shift_on_coccodrillo = 0;
    int on_coccodrillo = 0;
    int flag = 0; // used by crocodiles
    int flag_collisione_fiume = 0; // used by the river
    int flag_collisione = 0; // used by dens
    int devia_flusso = 0;

    //* GENERAL VARIABILS
    int vite = LIVES_COUNT;
    int taneChiuse = 0; // we also use this to understand if the player has won or not
    int score = 0;
    int manche = 0;
    time_t inizioPartita = time(NULL);
    time_t tempoPartita = TEMPO_PARTITA;

    int flag_player_morto = 0;
    
    //* VARIABLE KEY PRESSED
    int key = -1;

    //* MUSIC INITIALIZATION
    riproduciLoop(&audio_semaphore, "sounds/POL-chubby-cat-short.wav");
    music_playing = 1;

    int debug_view = 0; // hide the score to see debug information
    int index_debugger = 3;

    int flag_bomba_spawnata[NUMERO_BOMBE] = {0, 0};
    
    int flag_proiettile_spawnato[NUMERO_PROIETTILI];
    for (int i = 0; i < NUMERO_PROIETTILI; i++)
        flag_proiettile_spawnato[i] = 0;
    
    int contatore_buffer_occupati = 0;
    int blocca_movimento_giocatore = 0;

    //---------------------------------------------------------------------
    //---------------------------------------------------------------------
    //---------------------------------------------------------------------
    //---------------------------------------------------------------------

    while (1)
    {
        werase(w1);
        werase(w2);

        box(w1, ACS_VLINE, ACS_HLINE);
        box(w2, ACS_VLINE, ACS_HLINE);
        
        if (debug_view == 1)
        {
            mvwprintw(w1, 0, 5, "score: %d, flag bomba 0: %d , flag bomba 1: %d", score, flag_bomba_spawnata[0], flag_bomba_spawnata[1]);
            mvwprintw(w1, 3, 5, "Vite: %d, Manche %d, bombe %d, debug counter: %d, player debug counter %d", vite, manche, player.max_bombe, debug_counter, player.counterDebug); //* DEBUG
            mvwprintw(w1, 4, 5, "T1: %d - T2: %d - T3: %d - T4: %d -T5: %d, tot tane chiuse: %d, flag coll: %d", tana[0], tana[1], tana[2], tana[3], tana[4], taneChiuse, flag_collisione); //* DEBUG
            mvwprintw(w1, 2, 5, "player y: %d, player x: %d, player sizeY: %d, player sizeX: %d", player.y, player.x, player.sizeY, player.sizeX);
            mvwprintw(w1, 1, 5, "Collisione fiume %d, on coccodrillo: %d", flag_collisione_fiume, on_coccodrillo);
        }else if (debug_view == 0)
            print_score(w1, score);
        else if (debug_view == 3)
            debug_viewer(w1, &index_debugger, coccodrillo, &debug_counter);

        //* GAME ELEMENTS
        sfondo(w2, MAX_HEIGHT, MAX_WIDTH);
        printTane(w2, MAX_WIDTH);
        marciapiede(w2, MAX_WIDTH, MAX_HEIGHT);
        barraTimer(w2, MAX_HEIGHT - 2 , 1, TEMPO_PARTITA, 60, inizioPartita); // if I want it to go down one notch every second, I would need to increase the width to 120 (playing time), otherwise it goes down one notch every two seconds (as it does with 60)
        printVite(w2, vite);

        if (player.max_bombe >= 2) // I print the bombs if loaded
            mvwprintw(w2, MAX_HEIGHT-2, MAX_WIDTH-11, "💣");
        time_t tempoRimanente = barraTimer(w2, MAX_HEIGHT - 2 , 1, TEMPO_PARTITA, 60, inizioPartita); 

        //* BUFFER CONSUMPTION
        contatore_buffer_occupati = read_thread(&temp);
        //mvwprintw(w1, 4, 1, "buffer: %d/%d", contatore_buffer_occupati, DIM_BUFFER); //* DEBUG

        //* I SORT OUT THE READ STRUCTURE
        if (temp.type == 'p' && blocca_movimento_giocatore == 0) leggi_coordinate(&temp, &player);
        else if (temp.type == 'c')
        {
            int index = temp.index;
            coccodrillo[index] = temp;
        }
        else if (temp.type == 'b')
        {
            int index = temp.index;
            if (temp.tid == 0)
            {
                flag_bomba_spawnata[index] = 0;
                debug_counter++;
            }

            if (temp.y != -9 && flag_bomba_spawnata[index] == 0) // if it just spawned
            {
                if (temp.index % 2 == 0){
                    // takes the player's position
                    bomba[index].x = player.x;
                    bomba[index].y = player.y;
                    flag_bomba_spawnata[index] = 1;
                }
                else{
                    // takes the player's position
                    bomba[index].x = player.x+player.sizeX;
                    bomba[index].y = player.y;
                    flag_bomba_spawnata[index] = 1;
                    }
            }
                leggi_coordinate(&temp, &bomba[index]);
        }
        else if (temp.type == 'j')
        {
            int index = temp.index;

            // this coincides with the signal that the crocodile sends when it notices that the thread has been killed, it will be the last one in the buffer for the i bullet
            if (temp.tid == 0)
            {
                flag_proiettile_spawnato[index] = 0;
            }

            if (temp.y != -9 && flag_proiettile_spawnato[index] == 0)
                if (temp.direzione)
                {
                    // takes the crocodile position
                    proiettile[index].x = coccodrillo[index].x;
                    proiettile[index].y = coccodrillo[index].y;
                    flag_proiettile_spawnato[index] = 1; // when you delete the thread it must be reset
                }
                else
                {
                    // takes the player's position
                    proiettile[index].x = coccodrillo[index].x+coccodrillo[index].sizeX;
                    proiettile[index].y = coccodrillo[index].y;
                    flag_proiettile_spawnato[index] = 1;
                }
            
            leggi_coordinate(&temp, &proiettile[index]);

        }

        if (player.y != -1)
            key = player.pressed_key; // we save the key that is pressing

        //! WE USE THIS TO DEBUG AND SCROLL THROUGH MEMORY
        if (debug_view == 3)
        {
            if (key == KEY_PPAGE)
                index_debugger++;
            else if (key == KEY_NPAGE)
                index_debugger--;
        }

        // only when the last crocodile has been correctly loaded then the player can move
        if (blocca_movimento_giocatore == 1)
            if (coccodrillo[NUMERO_COCCODRILLI-1].tid != 0)
                blocca_movimento_giocatore = 0;

        if (checkTempo(TEMPO_PARTITA, inizioPartita) == 1) 
        {
            nuova_manche(1, &player, coccodrillo, proiettile, bomba, tid_coccodrilli, &manche, &score, &vite, w2, &inizioPartita, flag_bomba_spawnata, &blocca_movimento_giocatore);
        }

        //* DEBUG KEYS
        if (key == KEY_END) //* DEBUG
        {   
            nuova_manche(1, &player, coccodrillo, proiettile, bomba, tid_coccodrilli, &manche, &score, &vite, w2, &inizioPartita, flag_bomba_spawnata, &blocca_movimento_giocatore);
        }

        //* ITEMS PRINTING
        printCoccDx(w2, coccodrillo, coccodrillodx, 2, 12, NUMERO_COCCODRILLI, 'c');
        printCoccSx(w2, coccodrillo, coccodrillosx, 2, 12, NUMERO_COCCODRILLI, 'c');
        printSprite(w2, bomba, NUMERO_BOMBE, 'b');
        printSprite(w2, proiettile, NUMERO_PROIETTILI, 'j');
        printTaneChiuse(w2, tana_positions, tana);
        printRana(w2, &player, rana, 2, 4, 1, 'p');

 
        //* CROCODILE COLLISION CONTROL
        on_coccodrillo = 0;

        for (int i = 0; i < NUMERO_COCCODRILLI; i++)
        {
            if(coccodrillo[i].y != -1) // check if the structure is empty, if not we check for collision
            {

                if(player.x + player.sizeX > coccodrillo[i].x &&
                player.x < coccodrillo[i].x + coccodrillo[i].sizeX &&
                player.y + player.sizeY > coccodrillo[i].y &&
                player.y < coccodrillo[i].y + coccodrillo[i].sizeY && !flag_player_morto)
                {    
                    on_coccodrillo = 1; // I'm on a crocodile

                    if (key == -1) // if we don't press any button then the crocodile takes control of the player's x
                    {
                        if (flag == 0)
                        {
                            distanza = player.x - coccodrillo[i].x + shift_on_coccodrillo;
                            flag = 1;
                        }
                        flag_collisione_fiume = 0;
                        player.x = coccodrillo[i].x + distanza;
                        devia_flusso = 1; // by doing this we only update the local position, but in the meantime the new one is loaded on the player

                        // we can't go outside the edges of the screen on a crocodile
                        if (player.x >= MAX_WIDTH-player.sizeX)
                            player.x = MAX_WIDTH-player.sizeX;
                        else if (player.x <= 0)
                            player.x = 0;
                    }

                    shift_on_coccodrillo = 0; // let's save the offset on the crocodile
                }
            }
        }         
        if (key != -1) flag = 0;


        
        //* BULLET COLLISION CONTROL
        for (int i = 0; i < NUMERO_PROIETTILI; i++)
        {
            if ((player.x + player.sizeX >= proiettile[i].x && player.x <= proiettile[i].x) && player.y == proiettile[i].y && !flag_player_morto)
                {
                    flag_player_morto = 1;
                    nuova_manche(1, &player, coccodrillo, proiettile, bomba, tid_coccodrilli, &manche, &score, &vite, w2, &inizioPartita, flag_bomba_spawnata, &blocca_movimento_giocatore);
                }

            //* COLLISIONS BETWEEN BULLETS AND BOMBS
            for (int j = 0; j < NUMERO_BOMBE; j++)
                if (proiettile[i].x == bomba[j].x && proiettile[i].y == bomba[j].y && bomba[j].y != -1)
                {
                    score+=10; // 10 points if you kill a bomb
                    
                    if (bomba[j].tid != 0)
                    {
                        pthread_cancel(bomba[j].tid);
                        bomba[j].tid = 0;
                        bomba[j].y = -1;
                    }
                    if (proiettile[i].tid != 0)
                    {
                        pthread_cancel(proiettile[i].tid);
                        proiettile[i].tid = 0;
                        proiettile[i].y = -1;
                        proiettile[i].x = MAX_WIDTH/2; // I put it in a safe place in the center of the map
                    }
                    break;
                }
        }

      
        //* COLLISION CONTROL OF EMBANKMENTS
        if (!(player.y > ALTEZZA_ARGINE_TANE && player.y <= (MAX_HEIGHT-ALTEZZA_ARGINE_INFERIORE-1)))
        {
            flag_collisione_fiume = 0;  // reset the flag when we are not in the river area
            if (coccodrillo[NUMERO_COCCODRILLI-1].y != -1)
                flag_player_morto = 0; // as soon as all the crocodiles have spawned we reset the flag
        }


            
        //* RIVER COLLISION CONTROL
        if ((player.y > ALTEZZA_ARGINE_TANE) && (player.y <= (MAX_HEIGHT-ALTEZZA_ARGINE_INFERIORE-1)) && !on_coccodrillo && flag_collisione_fiume == 0 && !flag_player_morto)     
        {
            flag_player_morto = 1;
            flag_collisione_fiume = 1;
            nuova_manche(1, &player, coccodrillo, proiettile, bomba, tid_coccodrilli, &manche, &score, &vite, w2, &inizioPartita, flag_bomba_spawnata, &blocca_movimento_giocatore);
        }
    
        uccidi_se_fuori(bomba, flag_bomba_spawnata, NUMERO_BOMBE);
        uccidi_se_fuori(proiettile, flag_proiettile_spawnato, NUMERO_PROIETTILI);
        

        
        //* COLLISION WITH THE DENTS
        int collcheck = check_tana_collision(tana_positions, &player, tana, &flag_collisione ,&taneChiuse, &score);
        if (collcheck > 0) // we entered the den
            nuova_manche(0, &player, coccodrillo, proiettile, bomba, tid_coccodrilli, &manche, &score, &vite, w2, &inizioPartita, flag_bomba_spawnata, &blocca_movimento_giocatore);
        else if (collcheck < 0) { // we hit a wall
            if (score <= 10)
                score = 0;
            else
                score -= 10;
            nuova_manche(1, &player, coccodrillo, proiettile, bomba, tid_coccodrilli, &manche, &score, &vite, w2, &inizioPartita, flag_bomba_spawnata, &blocca_movimento_giocatore);
        }

        wnoutrefresh(w1);
        wnoutrefresh(w2);
        doupdate();


        //* END OF GAME
        if (vite <= 0 || taneChiuse == NUMERO_TANE)
        {
            blocca_movimento_giocatore = 1;
            // number 2 kills processes without activating generation
            nuova_manche(2, &player, coccodrillo, proiettile, bomba, tid_coccodrilli, &manche, &score, &vite, w2, &inizioPartita, flag_bomba_spawnata, &blocca_movimento_giocatore);

            int choice;
            if (vite <= 0) //* YOU LOST
            {
                score = 0;
                fermaRiproduzione(&audio_semaphore);
                music_playing = 0;
                msleep(700);
                riproduci(&audio_semaphore, "sounds/Negative_Jingle_DRY_08.wav");
                wclear(stdscr);
                choice = game_over_menu(w2, 'l', 0); // l = lose

            }
            else if (taneChiuse == NUMERO_TANE) //* YOU WON
            {
                fermaRiproduzione(&audio_semaphore);
                music_playing = 0;
                msleep(700);
                riproduci(&audio_semaphore,"sounds/Positive_Jingle_DRY_04.wav");
                wclear(stdscr);
                choice = game_over_menu(w2, 'v', score);  //v = victory
            }

            if (choice > 0) //* new game
            {
                vite = LIVES_COUNT;
                inizioPartita = time(NULL);
                score = 0;
                
                // dens reset    
                taneChiuse = 0;
                for (int i = 0; i < NUMERO_TANE; i++)
                    tana[i] = 0;

                nuova_manche(0, &player, coccodrillo, proiettile, bomba, tid_coccodrilli, &manche, &score, &vite, w2, &inizioPartita, flag_bomba_spawnata, &blocca_movimento_giocatore);

            }else if (choice <= 0) // CLOSE GAME
                break;
        }

        usleep(DELAY_PRINCIPALE); //* I limit the cycles so as to optimize performance at least a little
    }

    endwin();
    //? RETURN TO MAIN
}