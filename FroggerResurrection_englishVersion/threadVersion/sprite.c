#include "sprite.h"
#include "main.h"
#include "suoni.h"

#include <string.h>
#include <ncurses.h>

extern sem_t audio_semaphore;
static int music_playing = 0;

const char coccodrillodx[2][12] = {
    {'/', '-', '-', '-', '-', '-', '-', '-', '-', 'O', '-', '\\'},
    {'\\', '-', '-', '-', '-', '-', '-', '-', '-', 'O', '-', '/'}
};


const char coccodrillosx[2][12] = {
    {'/', '-', 'O', '^', '^', '^', '^', '^', '^', '^', '^', '\\'},
    {'\\', '-', 'O', '^', '^', '^', '^', '^', '^', '^', '^', '/'}
};


const char rana[2][4] = {
    {' ', 'O', 'O', ' '},
    {'(', '~', '~', ')'},
};

const char* top_patterns[] = {
    "█▀▀█ ", // 0
    "▄█─  ", // 1
    "█▀█  ", // 2
    "█▀▀█ ", // 3
    "─█▀█─", // 4
    "█▀▀  ", // 5
    "▄▀▀▄ ", // 6
    "▀▀▀█ ", // 7
    "▄▀▀▄ ", // 8
    "▄▀▀▄ ", // 9
};

const char* middle_patterns[] = {
    "█  █ ", // 0
    "─█─  ", // 1
    "─▄▀  ", // 2
    "──▀▄ ", // 3
    "█▄▄█▄", // 4
    "▀▀▄  ", // 5
    "█▄▄─ ", // 6
    "──█─ ", // 7
    "▄▀▀▄ ", // 8
    "▀▄▄█ ", // 9
};

const char* bottom_patterns[] = {
    "█▄▄█ ", // 0
    "▄█▄  ", // 1
    "█▄▄  ", // 2
    "█▄▄█ ", // 3
    "───█─", // 4
    "▄▄▀  ", // 5
    "▀▄▄▀ ", // 6
    "─▐▌─ ", // 7
    "▀▄▄▀ ", // 8
    "─▄▄▀ ", // 9
};

void print_score(WINDOW *win, int score) {


    const char *scritta = "SCORE";

    int max_x = MAX_WIDTH;

    int lunghezza = strlen(scritta);

    int startx = (max_x - lunghezza) / 2;
    int starty = 1;
    mvwprintw(win, starty, startx, "%s", scritta);

    char num_str[6];
    sprintf(num_str, "%05d", score); 
    const int digit_height = 3;
    const int digit_width = 5; 
    
    int screen_height = getmaxy(win);
    int screen_width = getmaxx(win);
    
    int y = 2;
    int x = (screen_width - (5 * digit_width)) / 2;    

    for(int i = 0; i < 5; i++) {
        int digit = num_str[i] - '0';
        mvwprintw(win, y,     x + (i * digit_width), "%s", top_patterns[digit]);
        mvwprintw(win, y + 1, x + (i * digit_width), "%s", middle_patterns[digit]);
        mvwprintw(win, y + 2, x + (i * digit_width), "%s", bottom_patterns[digit]);
    }
}

void schermata_nuova_manche(WINDOW *w2, int motivo)
{
    int colore = 0;

    if (motivo == 1)
        colore = COLOR_RED;
    else
        colore = COLOR_GREEN;

    start_color();
    init_pair(1, colore, COLOR_BLACK); // red text on black background

    // apply the color pair to the window
    wattron(w2, COLOR_PAIR(1));

    for (int i = 0; i < MAX_HEIGHT; i++)
    {
        for (int j = 0; j < MAX_WIDTH; j++)
        {
            mvwprintw(w2, i, j, "■");
            wrefresh(w2);
            usleep(100);
        }
    }

    // turn off the color pair
    wattroff(w2, COLOR_PAIR(1));

    // clear the contents of the window
    werase(w2);
    wrefresh(w2);
}

void printTane(WINDOW *win, int larghezzaschermo) {
    start_color();
    init_pair(8, COLOR_BLACK, COLOR_BLUE);

    wattron(win, COLOR_PAIR(8));

    // draw the first three solid lines
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < larghezzaschermo; j++) {
            mvwaddch(win, i, j, ':');
        }
    }

    int larghezzatana = 7; // width of each den
    int altezzatana = 2; // height of each den
    int num_tane = 5; // number of dens
    int spazio = (larghezzaschermo - num_tane * larghezzatana) / (num_tane + 1);

    // calculate the shift to balance the margins
    int shift = (larghezzaschermo - (num_tane * larghezzatana + (num_tane + 1) * spazio)) / 2;

    // draws holes and spaces in a single cycle
    for (int i = 2; i < 4; i++) {
        int temp_x = shift; // start with the shift
        for (int j = 0; j < num_tane + 1; j++) {
            // draw the empty space between the dens
            for (int k = 0; k < spazio; k++) {
                mvwaddch(win, i, temp_x + k, ':');
            }
            temp_x += spazio;

            // draw a den if we are not over the maximum number
            if (j < num_tane) {
                for (int k = 0; k < larghezzatana; k++) {
                    if (k == 0 || k == larghezzatana - 1) {
                        // draw the left and right walls of the den
                        mvwaddch(win, i, temp_x + k, ' ' | A_REVERSE);
                    } else {
                        // draw the "hole" of the den
                        mvwaddch(win, i, temp_x + k, ' ' | A_REVERSE);
                    }
                }
                temp_x += larghezzatana;
            }
        }
        // fills to the beginning and end of the line
        for (int k = 0; k < shift; k++) {
            mvwaddch(win, i, k, ':');
        }
        for (int k = temp_x; k < larghezzaschermo; k++) {
            mvwaddch(win, i, k, ':');
        }
    }

    wattroff(win, COLOR_PAIR(8));
}



void marciapiede(WINDOW *win, int larghezzaSchermo, int altezzaSchermo){
    start_color();
    init_pair(7, COLOR_YELLOW, COLOR_WHITE);
    wattron(win, COLOR_PAIR(7)); 
    for (int i = 4; i < 8; i++){ // sidewalk above
        for (int j = 0; j < larghezzaSchermo; j++){
            mvwaddch(win, i, j, ' ' | A_REVERSE);
        }
    }
    wattroff(win, COLOR_PAIR(7));

    wattron(win, COLOR_PAIR(7));
    for (int i = altezzaSchermo - 4; i < altezzaSchermo - 2; i++){ // sidewalk below
        for (int j = 0; j < larghezzaSchermo; j++){
            mvwaddch(win, i, j, ' ' | A_REVERSE);
        }
    }
    wattroff(win, COLOR_PAIR(7));
}



void sfondo(WINDOW *win, int altezzaschermo, int larghezzaschermo){ // print the river
    start_color();
    init_pair(6, COLOR_CYAN, COLOR_CYAN); 
    wattron(win, COLOR_PAIR(6)); 
    for (int i = 8; i < altezzaschermo - 4; i++) // - 4 because it makes no sense to fill in the last lines since the sidewalk is already printed there
    {
        for (int j = 0; j < larghezzaschermo; j++)
        {
            mvwaddch(win, i, j, ' ');
        }
        
    }    
    wattroff(win, COLOR_PAIR(6));
}

void printCoccDx(WINDOW *win, Item array[], const char coccdx[2][12], int row, int cols, int length, char type){ // to be used exclusively for printing the coccdx
    start_color();
    init_pair(4, COLOR_BLACK, COLOR_GREEN);
    init_pair(5, COLOR_RED, COLOR_GREEN); 


    char carattere = 'O';

    for(int k = 0; k < length; k++){

        if(array[k].y != -1){
            for (int i = 0; i < row; i++) 
            {
                for (int j = 0; j < cols; j++)
                {

                    int coordinataY = array[k].y + i;
                    int coordinataX = array[k].x + j;

                    bool carattereBool = (coccdx[i][j] == carattere);

                    if (array[k].direzione == 0 && array[k].type == 'c'){
                        if (carattereBool){
                            wattron(win, COLOR_PAIR(5));
                            mvwaddch(win, coordinataY, coordinataX, coccdx[i][j]);
                            wattroff(win, COLOR_PAIR(5));
                        }
                        else
                        {
                            wattron(win, COLOR_PAIR(4));
                            mvwaddch(win, coordinataY, coordinataX, coccdx[i][j]);
                            wattroff(win, COLOR_PAIR(4));

                        }
                    }
                }
            }            
        }
    }
}

void printCoccSx(WINDOW *win, Item array[], const char coccsx[2][12], int row, int cols, int length, char type){ // to be used exclusively for printing the coccsx
    start_color();
    init_pair(4, COLOR_BLACK, COLOR_GREEN); 
    init_pair(5, COLOR_RED, COLOR_GREEN); 

    char carattere = 'O';

    for(int k = 0; k < length; k++){

        if(array[k].y != -1){
            for (int i = 0; i < row; i++) 
            {
                for (int j = 0; j < cols; j++)
                {

                    int coordinataY = array[k].y + i;
                    int coordinataX = array[k].x + j;

                    bool carattereBool = (coccsx[i][j] == carattere);

                    if (array[k].direzione != 0 && array[k].type == 'c'){
                        if (carattereBool){
                            wattron(win, COLOR_PAIR(5));
                            mvwaddch(win, coordinataY, coordinataX, coccsx[i][j]);
                            wattroff(win, COLOR_PAIR(5));
                        }
                        else
                        {
                            wattron(win, COLOR_PAIR(4));
                            mvwaddch(win, coordinataY, coordinataX, coccsx[i][j]);
                            wattroff(win, COLOR_PAIR(4));

                        }
                    }
                }
            }            
        }
    }
}

void printRana(WINDOW *win, Item array[], const char rana[2][4], int row, int cols, int length, char type){ // to be used exclusively for printing the frog
    start_color();
    init_color(15, 0, 200, 0); // dark green color
    init_pair(3, COLOR_GREEN, 15);
    init_pair(13, COLOR_RED, 15); 
    
    char carattere = 'O';

    for(int k = 0; k < length; k++){

        if(array[k].y != -1){
            for (int i = 0; i < row; i++) 
            {
                for (int j = 0; j < cols; j++)
                {

                    int coordinataY = array[k].y + i;
                    int coordinataX = array[k].x + j;

                    bool carattereBool = (rana[i][j] == carattere);

                    if (array[k].type == 'p'){
                        if (carattereBool){
                            wattron(win, COLOR_PAIR(13));
                            mvwaddch(win, coordinataY, coordinataX, rana[i][j]);
                            wattroff(win, COLOR_PAIR(13));
                        }
                        else
                        {
                            wattron(win, COLOR_PAIR(3));
                            mvwaddch(win, coordinataY, coordinataX, rana[i][j]);
                            wattroff(win, COLOR_PAIR(3));

                        }
                    }
                }
            }            
        }
    }
}


void printSprite(WINDOW *win, Item array[], int length, char type){
    start_color();
    init_pair(9, COLOR_BLUE, COLOR_MAGENTA);
    wattron(win, COLOR_PAIR(9));

    for(int k = 0; k < length; k++){
        if(array[k].y != -1){
            if (array[k].type == 'b'){
                mvwprintw(win, array[k].y, array[k].x, "●");
            }else
            {
                mvwprintw(win, array[k].y, array[k].x, "╺");
            }
        }
    }
    wattroff(win, COLOR_PAIR(9));            
}

// timer fuction
int barraTimer(WINDOW *win, int y, int x, int secondi, int width, time_t inizio) {
    start_color();
    init_pair(11, COLOR_RED, COLOR_BLACK);
    init_pair(12, COLOR_WHITE, COLOR_BLACK);

    time_t tempoAttuale = time(NULL); 
    int tempoTrascorso = tempoAttuale - inizio;
    int tempoRimanente = secondi - tempoTrascorso;

    // check if time is up
    if (tempoRimanente <= 0) {
        mvwprintw(win, y, x, "Time Ended");
        wrefresh(win);
        return tempoRimanente;
    }

    // bar length
    int barraRiempita = (tempoRimanente * width) / secondi;

    // draw bar
    mvwprintw(win, y, x, "[");
    for (int i = 0; i < width; i++) {
        if (i < barraRiempita) {
            if (tempoRimanente <= 30) {
                wattron(win, COLOR_PAIR(11));
            } else {
                wattron(win, COLOR_PAIR(12));
            }
            mvwaddch(win, y, x + i + 1, ' ' | A_REVERSE);
            if (tempoRimanente <= 30) {
                wattroff(win, COLOR_PAIR(11));
            } else {
                wattroff(win, COLOR_PAIR(12));
            }
        } else {
            mvwaddch(win, y, x + i + 1, ' '); 
        }
    }
    mvwprintw(win, y, x + width + 1, "] %02d:%02d", tempoRimanente / 60, tempoRimanente % 60);
    return tempoRimanente;
}

int checkTempo(int tempoMassimo, time_t inizioPartita){
    time_t tempoAttuale = time(NULL);
    return (tempoAttuale - inizioPartita) >= tempoMassimo; // returns 1 if time is up
}


int game_over_menu(WINDOW *win, char esito, int punteggio){  // the outcome is used to recycle the function in both cases of victory and defeat

    int c;
    int choice = 1;
    int tastoSelezionato = 0;


    while (getch() != ERR){} // I clean the buffer

    keypad(stdscr, TRUE);

    start_color();

    init_pair(1, COLOR_RED, COLOR_BLACK);   
    init_pair(2, COLOR_YELLOW, COLOR_BLACK);  
    init_pair(3, COLOR_WHITE, COLOR_BLACK);  

    werase(win);


    const char *tasto1 = "Play again";
    const char *tasto2 = "Exit";

    int max_y = MAX_HEIGHT + MAX_HEIGHT_SCORE;
    int max_x = MAX_WIDTH;

    int lunghezzaTasto1 = strlen(tasto1) + 4; // the + 4 is for the space dedicated to the edges
    int lunghezzaTasto2 = strlen(tasto2) + 4; // so they are the same length

    int y = (max_y - 5) / 2 - 13; 
    int x = (max_x - 53) / 2;

    int startx1 = (max_x - lunghezzaTasto1) / 2;
    int starty1 = (max_y / 2) - 5;

    int startx2 = (max_x - lunghezzaTasto2) / 2;
    int starty2 = (max_y / 2) - 1;


    const char haiVinto[5][53] = { // you won
        "  _   _    _    ___  __     _____ _   _ _____ ___  _ ",
        " | | | |  / \\  |_ _| \\ \\   / /_ _| \\ | |_   _/ _ \\| |",
        " | |_| | / _ \\  | |   \\ \\ / / | ||  \\| | | || | | | |",
        " |  _  |/ ___ \\ | |    \\ V /  | || |\\  | | || |_| |_|",
        " |_| |_/_/   \\_\\___|    \\_/  |___|_| \\_| |_| \\___/(_)",
    };

    const char haiPerso[5][53] = { // you lost                                                                                 
        " _   _    _    ___   ____  _____ ____  ____   ___  _ ",
        "| | | |  / \\  |_ _| |  _ \\| ____|  _ \\/ ___| / _ \\| |",
        "| |_| | / _ \\  | |  | |_) |  _| | |_) \\___ \\| | | | |",
        "|  _  |/ ___ \\ | |  |  __/| |___|  _ < ___) | |_| |_|",
        "|_| |_/_/   \\_\\___| |_|   |_____|_| \\_\\____/ \\___/(_)",
    };

    while(1){

        // victory outcome
        if (esito == 'v'){
            for (int step = 0; step <= 5; step++) { // 5 step of fade-in
                for (int i = 0; i < 5; i++) {
                    for (int j = 0; j < 53; j++) {
                        if (haiVinto[i][j] != ' ') { 
                            if (step % 2 == 0) { // alternate flash
                                wattron(win, COLOR_PAIR(1) | A_BOLD); 
                            } else {
                                wattron(win, COLOR_PAIR(2) | A_BOLD);
                            }
                            mvwaddch(win, y + i, x + j, haiVinto[i][j]);
                            wattroff(win, COLOR_PAIR(1) | A_BOLD);
                            wattroff(win, COLOR_PAIR(2) | A_BOLD);
                        }
                    }
                }
                wrefresh(win);
                usleep(100000); 
            }

            const char *punti = "You've earned a whopping %d points!";
            int lunghezzaPunti = strlen(punti);
            int startx = (max_x - lunghezzaPunti) / 2;
            int starty = y + 7;
            mvwprintw(win, starty, startx, punti, punteggio);

        // loss outcome
        } else if (esito == 'l'){
            for (int step = 0; step <= 5; step++) { // 5 step of fade-in
                for (int i = 0; i < 5; i++) {
                    for (int j = 0; j < 53; j++) {
                        if (haiPerso[i][j] != ' ') { 
                            if (step % 2 == 0) { // alternate flash
                                wattron(win, COLOR_PAIR(1) | A_BOLD); 
                            } else {
                                wattron(win, COLOR_PAIR(2) | A_BOLD);
                            }
                            mvwaddch(win, y + i, x + j, haiPerso[i][j]);
                            wattroff(win, COLOR_PAIR(1) | A_BOLD);
                            wattroff(win, COLOR_PAIR(2) | A_BOLD);
                        }
                    }
                }
                wrefresh(win);
                usleep(100000); 
            }
        }        

        mvwprintw(win, starty1, startx1, "▛");
        for (int i = 0; i < lunghezzaTasto1 - 2; i++) mvwprintw(win, starty1, startx1 + i + 1, "▀");
        mvwprintw(win, starty1, startx1 + lunghezzaTasto1 - 1, "▜");
        mvwprintw(win, starty1 + 1, startx1, "▌ %s ▐", tasto1);
        mvwprintw(win, starty1 + 2, startx1, "▙");
        for (int i = 0; i < lunghezzaTasto1- 2; i++) mvwprintw(win, starty1 + 2, startx1+ i + 1, "▄");
        mvwprintw(win, starty1 + 2, startx1 + lunghezzaTasto1 - 1, "▟");


        mvwprintw(win, starty2, startx2, "▛");
        for (int i = 0; i < lunghezzaTasto2 - 2; i++) mvwprintw(win, starty2, startx2 + i + 1, "▀");
        mvwprintw(win, starty2, startx2 + lunghezzaTasto2 - 1, "▜");
        mvwprintw(win, starty2 + 1, startx2, "▌ %s ▐", tasto2);
        mvwprintw(win, starty2 + 2, startx2, "▙");
        for (int i = 0; i < lunghezzaTasto2 - 2; i++) mvwprintw(win, starty2 + 2, startx2 + i + 1, "▄");
        mvwprintw(win, starty2 + 2, startx2 + lunghezzaTasto2 - 1, "▟");

        if (tastoSelezionato == 0){

            mvwprintw(win, starty1, startx1, "▛");
            for (int i = 0; i < lunghezzaTasto1 - 2; i++) mvwprintw(win, starty1, startx1 + i + 1, "▀");
            mvwprintw(win, starty1, startx1 + lunghezzaTasto1 - 1, "▜");
            mvwprintw(win, starty1 + 1, startx1, "▌ %s ▐", tasto1);
            mvwprintw(win, starty1 + 2, startx1, "▙");
            for (int i = 0; i < lunghezzaTasto1- 2; i++) mvwprintw(win, starty1 + 2, startx1+ i + 1, "▄");
            mvwprintw(win, starty1 + 2, startx1 + lunghezzaTasto1 - 1, "▟");

            wrefresh(win);

            usleep(20);

            wrefresh(win);

            wattron(win, A_REVERSE);
            mvwprintw(win, starty1, startx1, "▛");
            for (int i = 0; i < lunghezzaTasto1 - 2; i++) mvwprintw(win, starty1, startx1 + i + 1, "▀");
            mvwprintw(win, starty1, startx1 + lunghezzaTasto1 - 1, "▜");
            mvwprintw(win, starty1 + 1, startx1, "▌ %s ▐", tasto1);
            mvwprintw(win, starty1 + 2, startx1, "▙");
            for (int i = 0; i < lunghezzaTasto1- 2; i++) mvwprintw(win, starty1 + 2, startx1+ i + 1, "▄");
            mvwprintw(win, starty1 + 2, startx1 + lunghezzaTasto1 - 1, "▟");   
            wattroff(win, A_REVERSE);

            usleep(200000);
        } else if (tastoSelezionato == 1){

            mvwprintw(win, starty2, startx2, "▛");
            for (int i = 0; i < lunghezzaTasto2 - 2; i++) mvwprintw(win, starty2, startx2 + i + 1, "▀");
            mvwprintw(win, starty2, startx2 + lunghezzaTasto2 - 1, "▜");
            mvwprintw(win, starty2 + 1, startx2, "▌ %s ▐", tasto2);
            mvwprintw(win, starty2 + 2, startx2, "▙");
            for (int i = 0; i < lunghezzaTasto2 - 2; i++) mvwprintw(win, starty2 + 2, startx2 + i + 1, "▄");
            mvwprintw(win, starty2 + 2, startx2 + lunghezzaTasto2 - 1, "▟");

            wrefresh(win);

            usleep(20);

            wrefresh(win);

            wattron(win, A_REVERSE);
            mvwprintw(win, starty2, startx2, "▛");
            for (int i = 0; i < lunghezzaTasto2 - 2; i++) mvwprintw(win, starty2, startx2 + i + 1, "▀");
            mvwprintw(win, starty2, startx2 + lunghezzaTasto2 - 1, "▜");
            mvwprintw(win, starty2 + 1, startx2, "▌ %s ▐", tasto2);
            mvwprintw(win, starty2 + 2, startx2, "▙");
            for (int i = 0; i < lunghezzaTasto2 - 2; i++) mvwprintw(win, starty2 + 2, startx2 + i + 1, "▄");
            mvwprintw(win, starty2 + 2, startx2 + lunghezzaTasto2 - 1, "▟");
            wattroff(win, A_REVERSE);

            usleep(200000);
        }
        
        c = (int)getch();

        if (c == KEY_UP){
            tastoSelezionato = 0;
            choice = 1;
        } else if (c == KEY_DOWN){
            tastoSelezionato = 1;
            choice = -1;
        }else if (c == 32) 
        {
            riproduci(&audio_semaphore, "sounds/UI_Select_07.wav");
            return choice;
        }

        doupdate();
    }
}

void printTaneChiuse(WINDOW *win, TanaPosition tana[], int tane_chiuse[])
{
    for (int i = 0; i < NUMERO_TANE ;i++)
        if (tane_chiuse[i] == 1)
        {
            mvwprintw(win, 2, tana[i].chiudi_x-1, "▚▚▚▚▚▚▚");
            mvwprintw(win, 3, tana[i].chiudi_x-1, "▚▚▚▚▚▚▚");
        }
}

void printVite(WINDOW *win, int numeroVite){
    start_color();
    init_pair(10, COLOR_RED, COLOR_BLACK);
    
    int posizioneIniziale = MAX_WIDTH - 2 - (numeroVite * 2); // start printing from the right
    
    wattron(win, COLOR_PAIR(10));

    // erase before redrawing
    mvwhline(win, MAX_HEIGHT - 2, posizioneIniziale, ' ', MAX_WIDTH - 2);

    for (int i = 0; i < numeroVite; i++) {
        mvwprintw(win, MAX_HEIGHT - 2, posizioneIniziale + (i * 2), "❤");
    }

    wattroff(win, COLOR_PAIR(10));
}

void stampaIntro(WINDOW *win, sem_t* sem) {
    riproduciLoop(&audio_semaphore, "sounds/frogger-101soundboards.wav");
    const char *logo[] = {                                                        
        "    _/_/_/_/                                                              ",
        "   _/        _/  _/_/    _/_/      _/_/_/    _/_/_/    _/_/    _/  _/_/   ",
        "  _/_/_/    _/_/      _/    _/  _/    _/  _/    _/  _/_/_/_/  _/_/        ",
        " _/        _/        _/    _/  _/    _/  _/    _/  _/        _/           ",
        "_/        _/          _/_/      _/_/_/    _/_/_/    _/_/_/  _/            ",
        "                                _/        _/                              ",
        "                            _/_/      _/_/                                ",

    };

    int max_y = MAX_HEIGHT + MAX_HEIGHT_SCORE;
    int max_x = MAX_WIDTH;

    const int height = 7;    
    const int width = 74; 

    const int startY = (max_y - height) / 2 - 5;
    const int startX = (max_x - width) / 2;
    
    
    char visualizzati[height][width]; // support matrix to see what I've already viewed
    for (int i = 0; i < height; i++) { // I initialize everything to 0
        for (int j = 0; j < width; j++) {
            visualizzati[i][j] = 0;
        }
    }
    // all these colors are for the final flash
    start_color();
    init_pair(1, COLOR_GREEN, COLOR_BLACK);   
    init_pair(2, COLOR_YELLOW, COLOR_BLACK); 
    init_pair(3, COLOR_CYAN, COLOR_BLACK); 
    init_pair(4, COLOR_RED, COLOR_BLACK);     
    init_pair(5, COLOR_MAGENTA, COLOR_BLACK); 
    
    const int tempo = 3000000; // duration seconds
    const int steps = 60; // fade-in steps
    const int delayPerStep = tempo / steps; // duration of each step
    
    // fade-in with colori
    for (int step = 0; step < steps; step++) {
        werase(win);
        
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width; j++) {
                if (!visualizzati[i][j]) {  // if the character has not been activated
                    if (rand() % (steps - step + 5) == 0) { // rand is used to choose which character appears, so as step increases, the probability that another character will be displayed also increases
                        visualizzati[i][j] = 1; 
                    }
                }
                // depending on what type of character it is then it colors it
                if (visualizzati[i][j]) { // if the character has been activated
                    if (logo[i][j] == '|' || logo[i][j] == '_') {
                        wattron(win, COLOR_PAIR(3) | A_BOLD);
                        mvwaddch(win, startY + i, startX + j, logo[i][j]);
                        wattroff(win, COLOR_PAIR(3) | A_BOLD);
                    }
                    else if (logo[i][j] == '/') {
                        wattron(win, COLOR_PAIR(1) | A_BOLD);
                        mvwaddch(win, startY + i, startX + j, logo[i][j]);
                        wattroff(win, COLOR_PAIR(1) | A_BOLD);
                    }
                }
            }
        }
        
        wrefresh(win);
        usleep(delayPerStep); // this is used to create a sort of "pause" to achieve the fade-in effect
    }
    
    // the logo is shown
    usleep(200000);
    
    // final colored flash
    const int numFlashes = 3; 
    for (int flash = 0; flash < numFlashes; flash++) {
        for (int colorPair = 1; colorPair <= 5; colorPair++) {
            wattron(win, COLOR_PAIR(colorPair) | A_BOLD);
            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    mvwaddch(win, startY + y, startX + x, logo[y][x]);
                }
            }
            wattroff(win, COLOR_PAIR(colorPair) | A_BOLD);
            wrefresh(win);
            usleep(50000); // pause between flashes
        }
    }
    
    // returns to the original colors
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            if (logo[i][j] == '|' || logo[i][j] == '_') {
                wattron(win, COLOR_PAIR(3) | A_BOLD);
                mvwaddch(win, startY + i, startX + j, logo[i][j]);
                wattroff(win, COLOR_PAIR(3) | A_BOLD);
            }
            else {
                wattron(win, COLOR_PAIR(1) | A_BOLD);
                mvwaddch(win, startY + i, startX + j, logo[i][j]);
                wattroff(win, COLOR_PAIR(1) | A_BOLD);
            }
            wrefresh(win);
            usleep(1000);
        }
    }

    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            wattron(win, COLOR_PAIR(1) | A_BOLD);
            mvwaddch(win, startY + i, startX + j, logo[i][j]);
            wattroff(win, COLOR_PAIR(1) | A_BOLD);        
        }
    }
}

void tastiIntro(WINDOW *win, int tastoSelezionato) {
    const char *logo[] = {                                                        
        "    _/_/_/_/                                                              ",
        "   _/        _/  _/_/    _/_/      _/_/_/    _/_/_/    _/_/    _/  _/_/   ",
        "  _/_/_/    _/_/      _/    _/  _/    _/  _/    _/  _/_/_/_/  _/_/        ",
        " _/        _/        _/    _/  _/    _/  _/    _/  _/        _/           ",
        "_/        _/          _/_/      _/_/_/    _/_/_/    _/_/_/  _/            ",
        "                                _/        _/                              ",
        "                            _/_/      _/_/                                ",
    };

    int max_y2 = MAX_HEIGHT + MAX_HEIGHT_SCORE;
    int max_x2 = MAX_WIDTH;

    const int height = 7;    
    const int width = 74; 

    const int startY = (max_y2- height) / 2 - 5;
    const int startX = (max_x2 - width) / 2;
    
    start_color();
    init_pair(1, COLOR_GREEN, COLOR_BLACK);   
    
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            wattron(win, COLOR_PAIR(1) | A_BOLD);
            mvwaddch(win, startY + i, startX + j, logo[i][j]);
            wattroff(win, COLOR_PAIR(1) | A_BOLD);        
        }
    }
    const char *stringaistruzioni = "To move, use the arrow keys. To select a button, press the spacebar.";

    int lunghezza = strlen(stringaistruzioni);
    int starty2 = (max_y2 / 2);
    int startx2 = (max_x2 - lunghezza) / 2;

    mvwprintw(win, starty2, startx2, " %s ", stringaistruzioni);

    const char *tasto3 = "Start game";
    const char *tasto4 = "Read the rules of the game";

    int max_y, max_x;
    getmaxyx(win, max_y, max_x);

    int lunghezzaTasto3 = strlen(tasto3) + 4;
    int lunghezzaTasto4 = strlen(tasto4) + 4;

    int startx3 = (max_x - lunghezzaTasto3) / 2;
    int starty3 = (max_y / 2) + 2;

    int startx4 = (max_x - lunghezzaTasto4) / 2;
    int starty4 = (max_y / 2) + 6;

    mvwprintw(win, starty3, startx3, "▛");
    for (int i = 0; i < lunghezzaTasto3 - 2; i++) mvwprintw(win, starty3, startx3 + i + 1, "▀");
    mvwprintw(win, starty3, startx3 + lunghezzaTasto3 - 1, "▜");
    mvwprintw(win, starty3 + 1, startx3, "▌ %s ▐", tasto3);
    mvwprintw(win, starty3 + 2, startx3, "▙");
    for (int i = 0; i < lunghezzaTasto3 - 2; i++) mvwprintw(win, starty3 + 2, startx3 + i + 1, "▄");
    mvwprintw(win, starty3 + 2, startx3 + lunghezzaTasto3 - 1, "▟");

    mvwprintw(win, starty4, startx4, "▛");
    for (int i = 0; i < lunghezzaTasto4 - 2; i++) mvwprintw(win, starty4, startx4 + i + 1, "▀");
    mvwprintw(win, starty4, startx4 + lunghezzaTasto4 - 1, "▜");
    mvwprintw(win, starty4 + 1, startx4, "▌ %s ▐", tasto4);
    mvwprintw(win, starty4 + 2, startx4, "▙");
    for (int i = 0; i < lunghezzaTasto4 - 2; i++) mvwprintw(win, starty4 + 2, startx4 + i + 1, "▄");
    mvwprintw(win, starty4 + 2, startx4 + lunghezzaTasto4 - 1, "▟");

    if (tastoSelezionato == 0){

        mvwprintw(win, starty3, startx3, "▛");
        for (int i = 0; i < lunghezzaTasto3 - 2; i++) mvwprintw(win, starty3, startx3 + i + 1, "▀");
        mvwprintw(win, starty3, startx3 + lunghezzaTasto3 - 1, "▜");
        mvwprintw(win, starty3 + 1, startx3, "▌ %s ▐", tasto3);
        mvwprintw(win, starty3 + 2, startx3, "▙");
        for (int i = 0; i < lunghezzaTasto3 - 2; i++) mvwprintw(win, starty3 + 2, startx3 + i + 1, "▄");
        mvwprintw(win, starty3 + 2, startx3 + lunghezzaTasto3 - 1, "▟");

        wrefresh(win);

        usleep(20);

        wrefresh(win);

        wattron(win, A_REVERSE);
        mvwprintw(win, starty3, startx3, "▛");
        for (int i = 0; i < lunghezzaTasto3 - 2; i++) mvwprintw(win, starty3, startx3 + i + 1, "▀");
        mvwprintw(win, starty3, startx3 + lunghezzaTasto3 - 1, "▜");
        mvwprintw(win, starty3 + 1, startx3, "▌ %s ▐", tasto3);
        mvwprintw(win, starty3 + 2, startx3, "▙");
        for (int i = 0; i < lunghezzaTasto3 - 2; i++) mvwprintw(win, starty3 + 2, startx3 + i + 1, "▄");
        mvwprintw(win, starty3 + 2, startx3 + lunghezzaTasto3 - 1, "▟");
        wattroff(win, A_REVERSE);

        usleep(200000);
    } else if (tastoSelezionato == 1){

        mvwprintw(win, starty4, startx4, "▛");
        for (int i = 0; i < lunghezzaTasto4 - 2; i++) mvwprintw(win, starty4, startx4 + i + 1, "▀");
        mvwprintw(win, starty4, startx4 + lunghezzaTasto4 - 1, "▜");
        mvwprintw(win, starty4 + 1, startx4, "▌ %s ▐", tasto4);
        mvwprintw(win, starty4 + 2, startx4, "▙");
        for (int i = 0; i < lunghezzaTasto4 - 2; i++) mvwprintw(win, starty4 + 2, startx4 + i + 1, "▄");
        mvwprintw(win, starty4 + 2, startx4 + lunghezzaTasto4 - 1, "▟");

        wrefresh(win);

        usleep(20);

        wrefresh(win);

        wattron(win, A_REVERSE);
        mvwprintw(win, starty4, startx4, "▛");
        for (int i = 0; i < lunghezzaTasto4 - 2; i++) mvwprintw(win, starty4, startx4 + i + 1, "▀");
        mvwprintw(win, starty4, startx4 + lunghezzaTasto4 - 1, "▜");
        mvwprintw(win, starty4 + 1, startx4, "▌ %s ▐", tasto4);
        mvwprintw(win, starty4 + 2, startx4, "▙");
        for (int i = 0; i < lunghezzaTasto4 - 2; i++) mvwprintw(win, starty4 + 2, startx4 + i + 1, "▄");
        mvwprintw(win, starty4 + 2, startx4 + lunghezzaTasto4 - 1, "▟");
        wattroff(win, A_REVERSE);

        usleep(200000);
    }
    
}

void printPunteggio(WINDOW *win, int punteggio){
    char punteggioFormattato[6];
    start_color();
    init_pair(1, COLOR_YELLOW, COLOR_BLACK);
    init_pair(2, COLOR_GREEN, COLOR_BLACK);

    wattron(win, A_BOLD | COLOR_PAIR(1));
    mvwprintw(win, 2, MAX_WIDTH / 2 - 3, "SCORE");
    wattroff(win, A_BOLD | COLOR_PAIR(1));

    wattron(win, COLOR_PAIR(2));
    sprintf(punteggioFormattato, "%05d", punteggio);
    mvwprintw(win, 3, MAX_WIDTH / 2 - 3, "%s", punteggioFormattato);
    wattroff(win, COLOR_PAIR(2) | A_BOLD);
}

void fileRegole(WINDOW *win){
    
    while(1){
        start_color();
        init_pair(1, COLOR_RED, COLOR_BLACK);
        
        const char* titolo[] = { // game rules
            " ___  ___   __   _   _    ___   __   ___  _      __  _   _    __   _  ",
            "| o \\| __| / _| / \\ | |  | __| |  \\ | __|| |    / _|| | / \\  / _| / \\ ",
            "|   /| _| ( |_n( o )| |_ | _|  | o )| _| | |_  ( |_n| |( o )( (_ ( o )",
            "|_|\\ |___| \\__/ \\_/ |___||___| |__/ |___||___|  \\__/|_| \\_/  \\__| \\_/ ",
        };

        int max_y = MAX_HEIGHT + MAX_HEIGHT_SCORE;
        int max_x = MAX_WIDTH;

        const int height = 4;    
        const int width = 70; 

        const int startY = 1;
        const int startX = (max_x - width) / 2;

            for (int i = 0; i < height; i++) {
                for (int j = 0; j < width; j++) {
                    if (titolo[i][j] != ' ') {
                        wattron(win, COLOR_PAIR(1));
                        mvwaddch(win, startY + i, startX + j, titolo[i][j]);
                        wattroff(win, COLOR_PAIR(1));
                    }
                }
            }
            wrefresh(win);
            usleep(100000); 
        
        const char *stringa1 = "Hello! Here you'll find all the information you need to play.";
        const char *stringa2 = "You have to be able to cross the entire river by jumping";
        const char *stringa3 = "above the crocodiles. You can move with the directional keys.";
        const char *stringa4 = "Be careful! Crocodiles shoot projectiles and";
        const char *stringa5 = "you have to avoid them to avoid losing your life.";
        const char *stringa6 = "You can defend yourself from crocodile bullets by shooting";
        const char *stringa7 = "bombs that will neutralize them (press the SPACEBAR).";
        const char *stringa8 = "Watch out for the time, if it runs out you'll lose a life!";
        const char *stringa9 = "Your mission is to close all 5 lairs, but";
        const char *stringa10 = "be careful: do not touch the wall next to the dens and";
        const char *stringa11 = "Don't enter a closed den or you'll lose a life!";
        const char *stringa14 = "Good luck!";

        int lunghezza1 = strlen(stringa1);
        int lunghezza2 = strlen(stringa2);
        int lunghezza3 = strlen(stringa3);
        int lunghezza4 = strlen(stringa4);
        int lunghezza5 = strlen(stringa5);
        int lunghezza6 = strlen(stringa6);
        int lunghezza7 = strlen(stringa7);
        int lunghezza8 = strlen(stringa8);
        int lunghezza9 = strlen(stringa9);
        int lunghezza10 = strlen(stringa10);
        int lunghezza11 = strlen(stringa11);
        int lunghezza14 = strlen(stringa14);
        
        int starty1 = (max_y / 2) - 10;
        int startx1 = (max_x - lunghezza1) / 2;
        int starty2 = (max_y / 2) - 8;
        int startx2 = (max_x - lunghezza2) / 2;        
        int starty3 = (max_y / 2) - 7;            
        int startx3 = (max_x - lunghezza3) / 2;        
        int starty4 = (max_y / 2) - 5;
        int startx4 = (max_x - lunghezza4) / 2;        
        int starty5 = (max_y / 2) - 4;
        int startx5 = (max_x - lunghezza5) / 2;        
        int starty6 = (max_y / 2) - 2; 
        int startx6 = (max_x - lunghezza6) / 2;        
        int starty7 = (max_y / 2) - 1;
        int startx7 = (max_x - lunghezza7) / 2;        
        int starty8 = (max_y / 2) + 1;
        int startx8 = (max_x - lunghezza8) / 2; 
        int starty9 = (max_y / 2) + 3;
        int startx9 = (max_x - lunghezza9) / 2;
        int starty10 = (max_y / 2) + 4;
        int startx10 = (max_x - lunghezza10) / 2;
        int starty11 = (max_y / 2) + 5;
        int startx11 = (max_x - lunghezza11) / 2;    
        int starty14 = (max_y / 2) + 10;
        int startx14 = (max_x - lunghezza14) / 2; 

        mvwprintw(win, starty1, startx1, " %s ", stringa1);
        mvwprintw(win, starty2, startx2, " %s ", stringa2);
        mvwprintw(win, starty3, startx3, " %s ", stringa3);
        mvwprintw(win, starty4, startx4, " %s ", stringa4);
        mvwprintw(win, starty5, startx5, " %s ", stringa5);
        mvwprintw(win, starty6, startx6, " %s ", stringa6);
        mvwprintw(win, starty7, startx7, " %s ", stringa7);
        mvwprintw(win, starty8, startx8, " %s ", stringa8);
        mvwprintw(win, starty9, startx9, " %s ", stringa9);
        mvwprintw(win, starty10, startx10, " %s ", stringa10);
        mvwprintw(win, starty11, startx11, " %s ", stringa11);
        mvwprintw(win, starty14, startx14, " %s ", stringa14);


        const char *stringa15 = "Return to the main menu";
        int lunghezza15 = strlen(stringa15) + 4;
        int starty15 = (max_y / 2) + 12;
        int startx15 = (max_x - lunghezza15) / 2; 

        mvwprintw(win, starty15, startx15, "▛");
        for (int i = 0; i < lunghezza15 - 2; i++) mvwprintw(win, starty15, startx15 + i + 1, "▀");
        mvwprintw(win, starty15, startx15 + lunghezza15 - 1, "▜");
        mvwprintw(win, starty15 + 1, startx15, "▌ %s ▐", stringa15);
        mvwprintw(win, starty15 + 2, startx15, "▙");
        for (int i = 0; i < lunghezza15 - 2; i++) mvwprintw(win, starty15 + 2, startx15 + i + 1, "▄");
        mvwprintw(win, starty15 + 2, startx15 + lunghezza15 - 1, "▟");

        wrefresh(win);

        usleep(20000);

        wrefresh(win);

        wattron(win, A_REVERSE);
        mvwprintw(win, starty15, startx15, "▛");
        for (int i = 0; i < lunghezza15 - 2; i++) mvwprintw(win, starty15, startx15 + i + 1, "▀");
        mvwprintw(win, starty15, startx15 + lunghezza15 - 1, "▜");
        mvwprintw(win, starty15 + 1, startx15, "▌ %s ▐", stringa15);
        mvwprintw(win, starty15 + 2, startx15, "▙");
        for (int i = 0; i < lunghezza15 - 2; i++) mvwprintw(win, starty15 + 2, startx15 + i + 1, "▄");
        mvwprintw(win, starty15 + 2, startx15 + lunghezza15 - 1, "▟");
        wattroff(win, A_REVERSE);

        usleep(200000);
        int c;
        c = (int)getch();
        if (c == 32){
            riproduci(&audio_semaphore, "sounds/UI_Select_07.wav");
            wclear(win);
            break;
        }
    }
}