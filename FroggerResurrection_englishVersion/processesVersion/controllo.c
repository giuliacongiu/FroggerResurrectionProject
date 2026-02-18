#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <ncurses.h>
#include <unistd.h>
#include <time.h>

#include <fcntl.h>
#include <locale.h>
#include <signal.h> // to manage zombies

#include "main.h"
#include "coccodrilli.h"
#include "sprite.h"
#include "suoni.h"

static int music_playing = 0;

//* FOR GRENADES AND BULLETS
void uccidi_se_fuori(Item item[], int len)
{
    for (int i = 0; i < len; i++)
    {
        if ((item[i].x > MAX_WIDTH || item[i].x < 0) && item[i].y != -1)
        {
            item[i].y = -1; // I reset this value and set the index as available again, but in theory it is no longer needed, it is performed inside the frog and crocodile
            kill(item[i].pid, 9);
        }
    }
}

// it is called at the end of the game
void uccidi_processi(Item coccodrillo[], Item proiettile[], Item bomba[])
{
        for (int i = 0; i < NUMERO_COCCODRILLI; i++) {
        if (coccodrillo[i].y != -1) {
            kill(coccodrillo[i].pid, 9);
        }
    }
    
    for (int i = 0; i < NUMERO_BOMBE; i++) {
        if (bomba[i].y != -1) {
            kill(bomba[i].pid, 9);
        }
    }
    
    for (int i = 0; i < NUMERO_PROIETTILI; i++) {
        if (proiettile[i].y != -1) {
            kill(proiettile[i].pid, 9);
        }
    }
}

void nuova_manche(int fd[], int fd_player[], Item *player, Item coccodrillo[], Item proiettile[], Item bomba[], int fd_suono[], int fd_generazione[], int *manche)
{
    fermaRiproduzione(fd_suono);
    music_playing = 0;
    (*manche)++;

    //* I KILL ALL PROCESSES
    for (int i = 0; i < NUMERO_COCCODRILLI; i++) {
        if (coccodrillo[i].y != -1) {
            kill(coccodrillo[i].pid, 9);
        }
    }
    
    for (int i = 0; i < NUMERO_BOMBE; i++) {
        if (bomba[i].y != -1) {
            kill(bomba[i].pid, 9);
        }
    }
    
    for (int i = 0; i < NUMERO_PROIETTILI; i++) {
        if (proiettile[i].y != -1) {
            kill(proiettile[i].pid, 9);
        }
    }

    // I set a delay to make sure the processes are finished
    usleep(50000);
    
    //* PIPE CLEANING
    Item temp; // I put the residual garbage from the pipe here

    fcntl(fd[0], F_SETFL, O_NONBLOCK);  // I set the pipe to non-blocking
    while (read(fd[0], &temp, sizeof(Item)) > 0){} // pipe cleaning
    fcntl(fd[0], F_SETFL, fcntl(fd[0], F_GETFL) & ~O_NONBLOCK);  // restore normal pipe behavior
    
    //* RESET OF STRUCTURES
    for (int i = 0; i < NUMERO_COCCODRILLI; i++) {
        coccodrillo[i].y = -1;
    }
    
    for (int i = 0; i < NUMERO_BOMBE; i++) {
        bomba[i].y = -1;
    }
    
    for (int i = 0; i < NUMERO_PROIETTILI; i++) {
        proiettile[i].y = -1;
    }

    player->x = PLAYER_START_POSITION_X;
    player->y = PLAYER_START_POSITION_Y;
    player->flagNuovaManche = 1;
    write(fd_player[PIPE_WRITE], player, sizeof(Item)); // I signal to the player that a new round has started

    generazione(fd_generazione, (*manche), fd_suono);
    
    riproduciLoop(fd_suono, "sounds/POL-chubby-cat-short.wav");
    music_playing = 1;
}


// function to initialize the y-1 of the structures
void inizializza_struttura(Item item[], unsigned int len)
{
    for (int i = 0; i < len; i++)
        item[i].y = -1;
}

void decrementa_vita(int *devia_flusso, int *vite, int fd[], int fd_player[], int fd_generazione[], int *manche, Item *player, Item coccodrillo[], Item proiettile[], Item bomba[], int fd_suono[])
{
    riproduci(fd_suono, "sounds/Negative_Jingle_06.wav");
    msleep(200);

    keypad(stdscr, FALSE);

    (*devia_flusso) = 0;

    (*vite)--;
    if ((*vite) >= 1)
    {
        nuova_manche(fd, fd_player, player, coccodrillo, proiettile, bomba, fd_suono, fd_generazione, manche);
    }
}

// 0 no collision, 1 lot of collision, -1 wall collision
int check_tana_collision(int *debug_counter, time_t *time_inizio_partita, TanaPosition tana_positions[], Item *player, int tana[], int *flag_collisione, int *taneChiuse, int fd_suono[])
{
    int dev_flusso = 0; // I use this because we have already reached the banks and we stopped diverting the flow a while ago

    // if we are not in y = -2 (the height of the dents)
    if (player->y != 2)
    {
        (*flag_collisione) = 0;
    }

    // if we are at the height of the dens and in a dent
    for (int i = 0; i < NUMERO_TANE; i++)
    {
        if (player->x >= tana_positions[i].x_start && player->x <= tana_positions[i].x_end && player->y == 2 && tana[i] == 0 && (*flag_collisione) == 0)
        {
            riproduci(fd_suono, "sounds/Get_Item_07.wav");

            (*flag_collisione) = 1;
            tana[i] = 1;
            (*time_inizio_partita) = time(NULL);
            (*taneChiuse)++;

            // when the number of closed dens is equal to the maximum, the control takes care of it
            if ((*taneChiuse) < NUMERO_TANE)
            {
                (*debug_counter)++;
                return 1;
            }
        }
            
    }

    // otherwise we hit the wall
    if ((*flag_collisione) == 0 && (*taneChiuse) < NUMERO_TANE && player->y == 2)
    {
        (*flag_collisione) = 1;
        return -1;
    }

    return 0;
}

void smista_struttura(Item *temp, Item *player, int *devia_flusso)
{
    // if the flow is not diverted we have the updated coordinates
    if ((*devia_flusso) == 0)
    {
        player->x = temp->x;
        player->y  = temp->y;
    }

    player->sizeX = temp->sizeX;
    player->sizeY = temp->sizeY;
    player->type = temp->type;
    player->pressed_key = temp->pressed_key;
    player->flagNuovaManche = temp->flagNuovaManche;
    player->counterDebug = temp->counterDebug; //* DEBUG
    player->max_bombe = temp->max_bombe; //* DEBUG
}

// to monitor crocodile values
void debug_viewer(WINDOW *win, int *index, Item coccodrillo[], int *debug_counter)
{   
    if ((*index) >= 0 && (*index) < NUMERO_COCCODRILLI)
    {
        mvwprintw(win, 1, 1, "index debugger: %d/%d | type: %c | tid: %d", (*index), NUMERO_COCCODRILLI, coccodrillo[(*index)].type, coccodrillo[(*index)].pid);
        mvwprintw(win, 2, 1, "index item: %d| y: %d, x: %d, sizeY: %d, SizeX: %d",coccodrillo[(*index)].index, coccodrillo[(*index)].y, coccodrillo[(*index)].x, coccodrillo[(*index)].sizeY, coccodrillo[(*index)].sizeX);
        mvwprintw(win, 3, 1, "debug counter: %d | item debug counter: %d", (*debug_counter), coccodrillo[(*index)].counterDebug);
        mvwprintw(win, 4, 1, "velocità: %d", coccodrillo[(*index)].speed);
    }
}


/*
 ██████  ██████  ███    ██ ████████ ██████   ██████  ██      ██       ██████  
██      ██    ██ ████   ██    ██    ██   ██ ██    ██ ██      ██      ██    ██ 
██      ██    ██ ██ ██  ██    ██    ██████  ██    ██ ██      ██      ██    ██ 
██      ██    ██ ██  ██ ██    ██    ██   ██ ██    ██ ██      ██      ██    ██ 
 ██████  ██████  ██   ████    ██    ██   ██  ██████  ███████ ███████  ██████                                                                                                                                                                                              
*/

void controllo(int fd[], int fd_player[], int fd_suono[])
{

    setlocale(LC_ALL, ""); // needs to support UTF-8
    int debug_counter = 0; // counter used for the debug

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
    Item temp = {-1}; // data temporarily saved as it enters the pipe before being routed
    Item player = {-1};
    Item bomba[NUMERO_BOMBE];
    Item coccodrillo[NUMERO_COCCODRILLI];
    Item proiettile[NUMERO_COCCODRILLI]; // this implies 1 bullet per crocodile (until the bullet[s] dies the crocodile[s] cannot spawn another one)

    inizializza_struttura(bomba, NUMERO_BOMBE);
    inizializza_struttura(coccodrillo, NUMERO_COCCODRILLI);
    inizializza_struttura(proiettile, NUMERO_COCCODRILLI);

    int tana[NUMERO_TANE]; // we keep track of open and closed dens
    for (int i = 0; i < NUMERO_TANE; i++)
        tana[i] = 0;

    //* DUPLICATION OF MAIN PIPE IN WRITING
    int fd_principale_generazione[2];
    fd_principale_generazione[PIPE_WRITE] = dup(fd[PIPE_WRITE]); // I duplicate so that I have the open writing end to pass to the generation function
    fd_principale_generazione[PIPE_READ] = dup(fd[PIPE_READ]);
    close(fd_principale_generazione[PIPE_READ]);

    //* NON-BLOCKING PLAYER AND CROCODILE PIPES
    fcntl( fd_player[1], F_SETFL, fcntl(fd_player[1], F_GETFL) | O_NONBLOCK);
    close(fd[PIPE_WRITE]); // the control reads only
    close(fd_player[PIPE_READ]); // control write the new position in the player

    //* VARIABLES FOR COLLISION MANAGEMENT AND MOVEMENT ON CROCODILES
    int distanza = 0;
    int shift_on_coccodrillo = 0;
    int on_coccodrillo = 0;
    int flag = 0; // used by crocodiles
    int flag_collisione_fiume = 0; // used by the river
    int flag_collisione = 0; // used by the river
    int devia_flusso = 0;

    //* GENERAL VARIABLES
    int vite = LIVES_COUNT;
    int taneChiuse = 0; // we also use this to understand if the player has won or not
    int score = 0;
    int manche = 0;
    time_t inizioPartita = time(NULL);
    time_t tempoPartita = TEMPO_PARTITA;

    int flag_player_morto = 0;
    
    //* VARIABLE KEY PRESSED
    int key = -1;

    //* INITIALIZING BACKGROUND MUSIC
    riproduciLoop(fd_suono, "sounds/POL-chubby-cat-short.wav");
    music_playing = 1;

    int debug_view = 0; // hide the score to see debug information

    //! DEBUG
    int index_debugger = 0;
    while (1)
    {
        // management of zombie children
        for(int i = 0; i <NUMERO_COCCODRILLI; i++)
            waitpid(coccodrillo[i].pid, NULL, WNOHANG);

        werase(w1);
        werase(w2);

        box(w1, ACS_VLINE, ACS_HLINE);
        box(w2, ACS_VLINE, ACS_HLINE);
        
        if (debug_view == 1)
        {
        mvwprintw(w1, 0, 5, "score: %d", score);
        mvwprintw(w1, 3, 5, "Vite: %d, Manche %d, bombe %d, debug counter: %d, player debug counter %d", vite, manche, player.max_bombe, debug_counter, player.counterDebug); //* DEBUG
        mvwprintw(w1, 4, 5, "T1: %d - T2: %d - T3: %d - T4: %d -T5: %d, tot tane chiuse: %d, flag coll: %d", tana[0], tana[1], tana[2], tana[3], tana[4], taneChiuse, flag_collisione); //* DEBUG
        mvwprintw(w1, 2, 5, "player y: %d, player x: %d, flusso deviato: %d", player.y, player.x, devia_flusso);
        mvwprintw(w1, 1, 5, "Collisione fiume %d, on coccodrillo: %d", flag_collisione_fiume, on_coccodrillo);
        }else if (debug_view == 0)
            print_score(w1, score);

        //* GAME ELEMENTS
        sfondo(w2, MAX_HEIGHT, MAX_WIDTH);
        printTane(w2, MAX_WIDTH);
        marciapiede(w2, MAX_WIDTH, MAX_HEIGHT);
        barraTimer(w2, MAX_HEIGHT - 2 , 1, TEMPO_PARTITA, 60, inizioPartita); // If I want it to go down one notch every second, I would need to increase the width to 120 (playing time), otherwise it goes down one notch every two seconds (as it does with 60)
        printVite(w2, vite);

        if (player.max_bombe >= 2) // I print the bombs if loaded
            mvwprintw(w2, MAX_HEIGHT - 2, MAX_WIDTH - 11, "💣"); 
        time_t tempoRimanente = barraTimer(w2, MAX_HEIGHT - 2 , 1, TEMPO_PARTITA, 60, inizioPartita); 
        

        //* MAIN PIPE
        read(fd[0], &temp, sizeof(Item));

        //* I SORT THE FLOW INCOMING FROM THE PIPE
        if (temp.type == 'p') smista_struttura(&temp, &player, &devia_flusso);
        else if (temp.type == 'c')
        {
            int index = temp.index;
            coccodrillo[index] = temp;
        }
        else if (temp.type == 'b')
        {
            int index = temp.index;
            bomba[index] = temp;
        }
        else if (temp.type == 'j')
        {
            int index = temp.index;
            proiettile[index] = temp;
        }

        if (player.y != -1)
        {
            key = player.pressed_key;
        }

        if (key != -1) // if I press a button the flow stops being diverted (by the crocodiles)
        {
            devia_flusso = 0;
        }
        

        if (checkTempo(TEMPO_PARTITA, inizioPartita) == 1) 
        {
            inizioPartita = time(NULL);
            if (score >= 50){
                score -= 50;
            }
            decrementa_vita(&devia_flusso, &vite, fd, fd_player, fd_principale_generazione, &manche, &player, coccodrillo, proiettile, bomba, fd_suono);
            schermata_perdita_manche(w2);
        }

        //* DEBUG KEYS
        if (key == KEY_END) //* JUST DEBUG
        {   
            schermata_perdita_manche(w2);
            if (score >= 50){
                score -= 50;
            }
            decrementa_vita(&devia_flusso, &vite, fd, fd_player, fd_principale_generazione, &manche, &player, coccodrillo, proiettile, bomba, fd_suono);
        }

        if (debug_view == 3)
        {
            debug_viewer(w1, &index_debugger, coccodrillo, &debug_counter);
            if (key == KEY_PPAGE)
                index_debugger++;
            else if (key == KEY_NPAGE)
                index_debugger--;
        }

        //* ITEMS PRINT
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

                    if (key == -1 || key  == 32 || key == KEY_LEFT || key == KEY_RIGHT) // if we don't press any button then the crocodile takes control of the player's x
                    {
                        if (flag == 0)
                        {
                            distanza = player.x - coccodrillo[i].x + shift_on_coccodrillo;
                            flag = 1;
                        }
                        flag_collisione_fiume = 0;
                        player.x = coccodrillo[i].x + distanza;
                        devia_flusso = 1; // by doing this we only update the local position, but in the meantime the new one is loaded on the player

                        //* PLAYER COLLISION MANAGEMENT WITH THE END OF THE MAP
                        if (player.x <= 0)
                        {
                            devia_flusso = 1;
                            player.x = 0;        
                        }
                        else if (player.x >= MAX_WIDTH-player.sizeX)
                        {
                            devia_flusso = 1;    
                            player.x = MAX_WIDTH-player.sizeX;
                        }
                        write(fd_player[1], &player, sizeof(Item)); // player will only read position x
                    }

                    shift_on_coccodrillo = 0; // let's save the offset on the crocodile
                    if (key == KEY_LEFT) shift_on_coccodrillo -= player.sizeX;
                    else if (key == KEY_RIGHT) shift_on_coccodrillo += player.sizeX;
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
                    inizioPartita = time(NULL);
                    if (score >= 50){
                        score -= 50;
                    }
                    decrementa_vita(&devia_flusso, &vite, fd, fd_player, fd_principale_generazione, &manche, &player, coccodrillo, proiettile, bomba, fd_suono);
                    schermata_perdita_manche(w2);
                    break;
                }

            //* COLLISIONS BETWEEN BULLETS AND BOMBS
            for (int j = 0; j < NUMERO_BOMBE; j++)
                if (proiettile[i].x == bomba[j].x && proiettile[i].y == bomba[j].y && bomba[j].y != -1)
                {
                    score += 10; // 10 points if you kill a bomb
                    kill(proiettile[i].pid, 9);
                    kill(bomba[j].pid, 9);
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
            devia_flusso = 0;
            flag_collisione_fiume = 1;
            inizioPartita = time(NULL);
            if (score >= 50){
                score -= 50;
            }
            schermata_perdita_manche(w2);
            decrementa_vita(&devia_flusso, &vite, fd, fd_player, fd_principale_generazione, &manche, &player, coccodrillo, proiettile, bomba, fd_suono);
            

        }

        //* COLLISION MANAGEMENT WITH THE END OF THE MAP
        uccidi_se_fuori(bomba, NUMERO_BOMBE);
        uccidi_se_fuori(proiettile, NUMERO_COCCODRILLI);


        //* COLLISION WITH THE DENTS
        int collcheck = check_tana_collision(&debug_counter, &inizioPartita, tana_positions, &player, tana, &flag_collisione, &taneChiuse, fd_suono);
        
        if (collcheck > 0)
        {
            score += 500;
            //debug_counter++;
            nuova_manche(fd, fd_player, &player, coccodrillo, proiettile, bomba, fd_suono, fd_principale_generazione, &manche);
        }
        else if (collcheck < 0)
        {
            // 10 extra penalty points if you miss the den
            if (score <= 10)
                score = 0;
            else
                score -= 10;

            if (score >= 50){
                score -= 50;
            }
            decrementa_vita(&devia_flusso, &vite, fd, fd_player, fd_principale_generazione, &manche, &player, coccodrillo, proiettile, bomba, fd_suono);
            schermata_perdita_manche(w2);
        }         

        wnoutrefresh(w1);
        wnoutrefresh(w2);
        doupdate();


        //* END OF GAME
        if (vite <= 0 || taneChiuse == NUMERO_TANE)
        {
            fermaRiproduzione(fd_suono);
            music_playing = 0;

            // I kill the processes so they don't continue to live even with the screen
            uccidi_processi(coccodrillo, proiettile, bomba); 

            int choice;
            if (vite <= 0) // we lost
            {
                score = 0;
                msleep(700);
                riproduci(fd_suono, "sounds/Negative_Jingle_DRY_08.wav");
                wclear(stdscr);
                choice = game_over_menu(w2, 'l', 0, fd_suono); // l = lost

            }
            else if (taneChiuse == NUMERO_TANE) // we won
            {
                msleep(700);
                riproduci(fd_suono,"sounds/Positive_Jingle_DRY_04.wav");
                wclear(stdscr);
                choice = game_over_menu(w2, 'v', score, fd_suono);  // v = victory
            }

            // let's check the choice
            if (choice > 0) // NEW GAME
            {
                vite = LIVES_COUNT;
                inizioPartita = time(NULL);
                score = 0;
                manche = 0;
                taneChiuse = 0;
                for (int i = 0; i < NUMERO_TANE; i++)
                    tana[i] = 0;
                
                nuova_manche(fd, fd_player, &player, coccodrillo, proiettile, bomba, fd_suono, fd_principale_generazione, &manche);

            }else if (choice <= 0) // CLOSE GAME
                break;
        }

        usleep(DELAY_PRINCIPALE); // I limit the cycles so as to optimize performance at least a little
    }

    //* RETURN TO MAIN
    uccidi_processi(coccodrillo, proiettile, bomba);
}