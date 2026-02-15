#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <termios.h>
#include <fcntl.h>
#include <ctype.h> //case insensitive

/* const numbers define */
#define ROW 17
#define COLUMN 49
#define HORI_LINE '-'
#define VERT_LINE '|'
#define CORNER '+'
#define PLAYER '0'
#define WL '='
#define GS '$'

/* global variables */
int player_x;
int player_y;
int GS_counter=0;
char map[ROW][COLUMN + 1];

/* 1 pthread variables */
pthread_t game_t;
pthread_mutex_t mutex;

/* function declarations */
int kbhit(void);
void map_print(void);
void *game_thread(void *arg);

/* Determine a keyboard is hit or not.
 * If yes, return 1. If not, return 0. */
int kbhit(void)
{
    struct termios oldt, newt;
    int ch;
    int oldf;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    if (ch != EOF)
    {
        ungetc(ch, stdin);
        return 1;
    }
    return 0;
}

/* Print the map */
void map_print(void)
{
    printf("\033[H\033[2J");
    int i;
    for (i = 0; i <= ROW - 1; i++)
        puts(map[i]);
}

int main(int argc, char *argv[])
{
    int i, j;

    /* initialize the map */
    memset(map, 0, sizeof(map));
    for (i = 1; i <= ROW - 2; i++)
    {
        for (j = 1; j <= COLUMN - 2; j++)
        {
            map[i][j] = ' ';
        }
    }
    for (j = 1; j <= COLUMN - 2; j++)
    {
        map[0][j] = HORI_LINE;
        map[ROW - 1][j] = HORI_LINE;
    }
    for (i = 1; i <= ROW - 2; i++)
    {
        map[i][0] = VERT_LINE;
        map[i][COLUMN - 1] = VERT_LINE;
    }
    map[0][0] = CORNER;
    map[0][COLUMN - 1] = CORNER;
    map[ROW - 1][0] = CORNER;
    map[ROW - 1][COLUMN - 1] = CORNER;

    player_x = ROW / 2;
    player_y = COLUMN / 2;
    map[player_x][player_y] = PLAYER;

    map_print();

    // Create mutex
    pthread_mutex_init(&mutex, NULL);

    // Create game thread
    pthread_create(&game_t, NULL, game_thread, NULL);

    // Join game thread
    pthread_join(game_t, NULL);

    // Destroy mutex
    pthread_mutex_destroy(&mutex);

    return 0;
}

void *game_thread(void *arg) {
    int i;
    int j;
    srand(time(NULL));

    // Initialize wall positions
    int wall_pos[6][2]={{2,1},{4,0},{6,1},{10,0},{12,1},{14,0}};
    int col_s[6];
    for (i=0; i<6; i++) {
        col_s[i]= rand()%(COLUMN-16)+1;
    }

    // Initialize gold shard positions
    int gs_pos[6][2]= {{1,1},{3,0},{5,1},{11,0},{13,1},{15,0}};
    int gs_col[6];
    int gs_dir[6];
    for (i=0; i<6; i++) {
        gs_col[i]= rand()%15+1;
        gs_dir[i]= rand() % 2;
    }

    while (1) {
        pthread_mutex_lock(&mutex);

        // Adventurer movement
        if (kbhit()) {
            char c= getchar();
            c= tolower(c);

            int nextpos_x= player_x;
            int nextpos_y= player_y;

            if (c== 'w' && player_x>1) {
                nextpos_x= player_x-1;
            } else if (c== 's' && player_x<ROW-2) {
                nextpos_x= player_x + 1;
            } else if (c== 'a' && player_y>1) {
                nextpos_y= player_y - 1;
            } else if (c== 'd' && player_y<COLUMN-2) {
                nextpos_y= player_y + 1;
            } else if (c== 'q') {
                printf("\033[H\033[2J");
                printf("You exit the game.\n");
                pthread_mutex_unlock(&mutex);
                exit(0);
            }

            if (map[nextpos_x][nextpos_y]== WL) {
                printf("\033[H\033[2J");
                printf("You lose the game!!\n");
                pthread_mutex_unlock(&mutex);
                exit(0);
            }

            map[player_x][player_y]= ' ';
            player_x= nextpos_x;
            player_y= nextpos_y;
            map[player_x][player_y]= PLAYER;

            // Check for collision with gold shards
            for (i = 0; i < 6; i++) {
                if (gs_pos[i][0] == player_x && gs_col[i] == player_y) {
                    GS_counter++;
                    gs_pos[i][0] = -1; // Mark the gold shard as collected
                    break;
                }
            }
        }

        // Wall movement and representation
        for (i=0; i<6; i++) {
            int row= wall_pos[i][0];
            int dir= wall_pos[i][1];
            int col_start= col_s[i];
            int col[15];

            // Initialize wall positions
            if (dir== 0) {
                for (j=0; j<15; j++) {
                    col[j]= (col_start+j)%(COLUMN-2)+1;
                }
            } else {
                for (j=0; j<15; j++) {
                    col[j]= (col_start-j+(COLUMN-2))%(COLUMN-2)+1;
                }
            }

            // Clear previous positions of '='
            for (j=0; j<15; j++) {
                if (map[row][col[j]]== WL) {
                    map[row][col[j]]= ' ';
                }
            }

            // Update positions of '='
            for (j=0; j<15; j++) {
                col[j]+= (dir==0)?-1:1;

                // Check if '=' collides with border
                if (col[j]<=0) {
                    col[j]=COLUMN-2;
                } else if (col[j]>=COLUMN-1) {
                    col[j]=1;
                }
            }

            // Draw '=' at updated positions
            for (j=0; j<15; j++) {
                map[row][col[j]]= WL;
            }

            // Check if the adventurer's position overlaps with the moving wall
            if (map[player_x][player_y]==WL) {
                printf("\033[H\033[2J");
                printf("You lose the game!!\n");
                pthread_mutex_unlock(&mutex);
                exit(0);
            }

            // Update column start for next iteration
            col_s[i]= (dir==0) ?col_s[i]-1:col_s[i]+1;
            if (col_s[i]<=0) {
                col_s[i]=COLUMN - 2;
            } else if (col_s[i]>=COLUMN-1) {
                col_s[i]=1;
            }
        }

        // Gold shard movement
        for (i=0; i<6; i++) {
            int row= gs_pos[i][0];
            int col= gs_col[i];
            int dir= gs_dir[i];

            if (row == -1) {
                continue; // Skip collected gold shards
            }

            // Clear previous position of '$'
            if (map[row][col]== GS) {
                map[row][col]= ' ';
            }

            // Update position of '$'
            col+= (dir==0)?-1:1;

            // Check if '$' collides with border
            if (col<=0 || col>=COLUMN-1) {
                col= (dir==0)?COLUMN-2:1;
            }

            map[row][col]= GS;
            gs_col[i]= col;

            // Check for collision with adventurer
            if (row == player_x && col == player_y) {
                GS_counter++;
                gs_pos[i][0] = -1; // Mark the gold shard as collected
                map[row][col] = PLAYER; // Set the player character on the map
            }
        }

        pthread_mutex_unlock(&mutex);
        map_print();
        usleep(85000);

        // Check if all gold shards are collected
        if (GS_counter==6) {
            printf("\033[H\033[2J");
            printf("You win the game!!\n");
            pthread_mutex_unlock(&mutex);
            exit(0);
        }
    }

    return NULL;
}
