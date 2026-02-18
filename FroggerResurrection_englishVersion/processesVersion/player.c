#include <stdio.h>
#include <ncurses.h>
#include <fcntl.h>
#include <unistd.h> // here is usleep
#include <signal.h>
#include <string.h>
#include <sys/wait.h>

#include "main.h"
#include "coccodrilli.h"
#include "suoni.h"
#include "sprite.h"

typedef struct pid_bombe_str
{
    pid_t bomba0;
    pid_t bomba1;

}pid_bombe;

void bomba(int fd[], int y, int x, int index)
{
    Item bomba = {y, x, 1, 1, 'b'};
    bomba.pid = getpid();
    bomba.index = index;

    if (bomba.index % 2 == 0) bomba.x += 3; // 4 is the player size

    close(fd[0]);

    while (1)
    {
        if (bomba.index % 2 == 0) // based on the index it goes right or left
            bomba.x++;
        else
            bomba.x--;
        
        write(fd[1], &bomba, sizeof(Item));
        usleep(VELOCITA_BOMBE);
    }

    _exit(0);
}

pid_bombe spawnerBombe(int fd[], int y, int x)
{
    pid_t pid[2];
    pid_bombe pidBombe;

    for (int i = 0; i < NUMERO_BOMBE; i++)
    {
        pid[i] = fork();

        if (pid[i] == 0)
        {   
            bomba(fd, y, x, i);
        }
    }

    pidBombe.bomba0 = pid[0];
    pidBombe.bomba1 = pid[1];
    return pidBombe;
}


// we will use this to allow the control to change the position of the player
void playerController(int fd[], int fd_player[], int fd_suono[])
{
    //* MAIN PIPE 
    close(fd[0]);
    
    //* PIPE PLAYER 
    close(fd_player[1]); // close in writing
    int retval = fcntl(fd_player[0], F_SETFL, fcntl(fd_player[0], F_GETFL) | O_NONBLOCK); // imposed non-blocking
    ssize_t bytes_read;
    Item temp; // on temp I keep the incoming flow of the control process

    keypad(stdscr, 1);
    nodelay(stdscr, TRUE);  

    // structure that I will pass to the control pretending to be a bomb, I inform the control that it is dead
    Item bomba_defunta = {-1, 3, 1, 1, 'b'};
    
    // initialization of the structure
    Item player = {0, 0, 2, 4, 'p'};

    player.flagNuovaManche = 0;
    player.x = PLAYER_START_POSITION_X;
    player.y = PLAYER_START_POSITION_Y;

    // *BOMBS
    pid_bombe pidBombe = {-1 , -1}; // structure where I store the pid of the bombs
    int status_bomba0 = -1;
    int status_bomba1 = -1;

    // we use this counter to keep track of how many bombs we have fired and how many have been destroyed
    // every time a bomb is destroyed the counter increases, if == 2 then we can fire more
    int maxBombe = 2;
    player.max_bombe = maxBombe; //* DEBUG
    player.counterDebug = 0; //* DEBUG

    int c;

    while (getch() != ERR){} // I clear the buffer before starting to take inputs

    while (1)
    {
        player.max_bombe = maxBombe; //* DEBUG

        // we read the data from the reverse pipe (what the control tells us)
        bytes_read = read(fd_player[0], &temp, sizeof(Item));

        //* LET'S CHECK FOR THE PRESENCE OF A NEW ROUND
        if (bytes_read > 0)
        {
            player.flagNuovaManche = temp.flagNuovaManche;
        }

        c = (int)getch();
        player.pressed_key = c;

        switch (c)
        {
            case KEY_UP:
                if (player.y > 2) player.y-=2;
                riproduci(fd_suono, "sounds/Hit_Impact_DRY_14.wav");
                break;
            
            case KEY_DOWN:
                if (player.y < MAX_HEIGHT-player.sizeY-2) player.y += 2;
                riproduci(fd_suono, "sounds/Hit_Impact_DRY_14.wav");
                break;

            case KEY_LEFT:
                if (player.x > 0) player.x -= 4;
                riproduci(fd_suono, "sounds/Hit_Impact_DRY_14.wav");
                break;

            case KEY_RIGHT:
                if (player.x < MAX_WIDTH - player.sizeX - 2) player.x += 4;
                riproduci(fd_suono, "sounds/Hit_Impact_DRY_14.wav");
                break;

            
            case (char)32:
                if (maxBombe >= 2)
                {
                    pidBombe = spawnerBombe(fd, player.y, player.x);
                    riproduci(fd_suono, "sounds/Teleport_DRY_01.wav");
                    maxBombe = 0;
                }
                break;

            default:
                // if there is no keyboard input
                if (c == ERR) {
                // if we received a new position from the pipe
                    if (bytes_read > 0)
                        // I update the new player position
                        player.x = temp.x;
                }
            break;
        }
        
        // we wait without waiting for the signal to release the bombs
        if (pidBombe.bomba0 != -1)
            waitpid(pidBombe.bomba0, &status_bomba0, WNOHANG);

        if (pidBombe.bomba1 != -1)
            waitpid(pidBombe.bomba1, &status_bomba1, WNOHANG);
        

        // we verify that the child (bomb) has been finished
        if (WIFSIGNALED(status_bomba0))
        {
            maxBombe++;
            status_bomba0 = -1;
            // I pretend to be a bomb
            bomba_defunta.index = 0;
            write(fd[1], &bomba_defunta, sizeof(Item));
        }

        if (WIFSIGNALED(status_bomba1))
        {
            maxBombe++;
            status_bomba1 = -1;
            // I pretend to be a bomb
            bomba_defunta.index = 1;
            write(fd[1], &bomba_defunta, sizeof(Item));
        }

        
        //* NEW ROUND START
        if (player.flagNuovaManche == 1) // reset player values
        {
            player.flagNuovaManche = 0;
            maxBombe = 2;            
            player.x = PLAYER_START_POSITION_X;
            player.y = PLAYER_START_POSITION_Y;
            write(fd[1], &player, sizeof(Item));
            
            // before I can let the player play I wait a certain number of seconds
            usleep(DELAY_INPUT_PLAYER_AFTER_NEW_MANCHE);
            while (getch() != ERR){} // I clear the buffer from any buttons the player pressed while waiting
            keypad(stdscr, TRUE);
              
            continue; // I'm skipping the last write
        }

        write(fd[1], &player, sizeof(Item));
    }
}