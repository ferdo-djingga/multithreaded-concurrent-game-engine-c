#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <termios.h>
#include <fcntl.h>
#include <ctype.h> //added for case insensitive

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
int GS_counter=0; // New global variable for storing collected gold shards
char map[ROW][COLUMN + 1];

/* 4 pthread_t */
pthread_t ADV_t;
pthread_t WAL_t_right[3]; // 3 walls moving right
pthread_t WAL_t_left[3];  // 3 walls moving left
pthread_t GS_t[6]; // 6 gold shards
pthread_mutex_t mutex;

/* function declarations */
int kbhit(void);
void map_print(void);
void *ADVENTURER(void *arg);
void *WALL(void *arg);
void *GOLDSHARD(void *arg);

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

/* main function */
int main(int argc, char *argv[])
{
    srand(time(NULL));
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

    // Create adventurer thread
    pthread_create(&ADV_t, NULL, ADVENTURER, NULL);

    // Create wall threads moving right
    int wall_pos_right[3][2]={{2,1},{6,1},{12,1}}; // Rows for walls moving right
    for (i=0; i<3; i++) {
        pthread_create(&WAL_t_right[i], NULL, WALL, (void *) wall_pos_right[i]);
    }

    // Create wall threads moving left
    int wall_pos_left[3][2]={{4,0},{10,0},{14,0}}; // Rows for walls moving left
    for (i=0; i<3; i++) {
        pthread_create(&WAL_t_left[i], NULL, WALL, (void *) wall_pos_left[i]);
    }

    // Create gold shard threads
    int gs_pos[6][2]={{1,1},{3,0},{5,1},{11,0},{13,1},{15,0}};
    for (i=0; i<6; i++) {
        pthread_create(&GS_t[i], NULL, GOLDSHARD, (void *) gs_pos[i]);
    }

    // Join adventurer thread
    pthread_join(ADV_t, NULL);

    // Join wall threads moving right
    for (i=0; i<3; i++) {
        pthread_join(WAL_t_right[i], NULL);
    }

    // Join wall threads moving left
    for (i=0; i<3; i++) {
        pthread_join(WAL_t_left[i], NULL);
    }

    // Join gold shard threads
    for (i=0; i<6; i++) {
        pthread_join(GS_t[i], NULL);
    }

    // Destroy mutex
    pthread_mutex_destroy(&mutex);

    return 0;
}

void *ADVENTURER(void *arg) {
    while (1) {
        pthread_mutex_lock(&mutex);
        if (kbhit()) {
            char c= getchar();
            c= tolower(c); // Convert to lowercase

            int nextpos_x= player_x;
            int nextpos_y= player_y;

            // Calculate next position based on user input
            if (c== 'w' && player_x>1) {
                nextpos_x= player_x-1;
            } else if (c== 's' && player_x<ROW-2) {
                nextpos_x= player_x+1;
            } else if (c== 'a' && player_y>1) {
                nextpos_y= player_y-1;
            } else if (c== 'd' && player_y<COLUMN-2) {
                nextpos_y= player_y+1;
            } else if (c== 'q') {
                printf("\033[H\033[2J");
                printf("You exit the game.\n");
                pthread_mutex_unlock(&mutex);
                exit(0); // Exit the program immediately
            }

            // Check if the next position contains a wall
            if (map[nextpos_x][nextpos_y]== WL) {
                printf("\033[H\033[2J");
                printf("You lose the game!!\n");
                pthread_mutex_unlock(&mutex);

                exit(0); // Exit the program immediately
            }

            // Update player position if not hitting a wall
            map[player_x][player_y]= ' ';
            player_x= nextpos_x;
            player_y= nextpos_y;
            map[player_x][player_y]= PLAYER;

            // Check if the current position contains a gold shard
            if (map[player_x][player_y]==GS) {
                GS_counter++; // Increment the counter
                // Remove the gold shard from the map
                map[player_x][player_y]= ' ';
            }
        }
        pthread_mutex_unlock(&mutex);
        map_print();
        usleep(75000);

        // Check if all gold shards are collected
        if (GS_counter==6) {
            printf("\033[H\033[2J");
            printf("You win the game!!\n");
            pthread_mutex_unlock(&mutex);
            exit(0); // Exit the program immediately
        }
    }
    pthread_exit(NULL);
}

/* Wall thread function */
void *WALL(void *arg) {
    int *pos= (int *) arg;
    int row= pos[0];
    int dir= pos[1]; // 0 for left, 1 for right
    int col_start= rand() % (COLUMN - 16) + 1; // Randomize initial column position
    int col[15];
    int i;

    // Initialize wall positions
    if (dir==0) {
        for (i=0; i<15; i++) {
            col[i]= (col_start+i) % (COLUMN-2)+1;
        }
    } else {
        for (i=0; i<15; i++) {
            col[i]= (col_start-i+(COLUMN-2))%(COLUMN-2)+1;
        }
    }

    while (1) {
        pthread_mutex_lock(&mutex);

        // Clear previous positions of '='
        for (i=0; i<15; i++) {
            if (map[row][col[i]]==WL) {
                map[row][col[i]]= ' ';
            }
        }

        // Update positions of '='
        for (i=0; i<15; i++) {
            col[i]+=(dir==0)?-1:1;

            // Check if '=' collides with border
            if (col[i]<=0) {
                col[i]=COLUMN-2;
            } else if (col[i]>=COLUMN-1) {
                col[i]=1;
            }
        }

        // Draw '=' at updated positions
        for (i=0; i<15; i++) {
            map[row][col[i]]= WL;
        }

        // Check if the adventurer's position overlaps with the moving wall
        if (map[player_x][player_y]==WL) {
            printf("\033[H\033[2J");
            printf("You lose the game!!\n");
            pthread_mutex_unlock(&mutex);
            exit(0); // Exit the program immediately
        }

        pthread_mutex_unlock(&mutex);
        usleep(85000);
    }

    pthread_exit(NULL);
}

void *GOLDSHARD(void *arg) {
    int *pos= (int *) arg;
    int row= pos[0];
    int dir= rand()%2; // Randomize initial dir: 0 for left, 1 for right
    int col= (dir==0)?rand()%15+1:COLUMN-15+rand()%15;
    int prevpos_x, prevpos_y;

    while (1) {
        pthread_mutex_lock(&mutex);

        // Check if the gold shard and adventurer overlap
        if (row==player_x && col==player_y) {
            GS_counter++; // Increment the counter
            if (GS_counter>6) {
                GS_counter=6; // Ensure the counter never exceeds 6
            }
            pthread_mutex_unlock(&mutex);
            break; // Exit the loop
        }

        // Check if the gold shard and adventurer are in adjacent positions or within a certain range
        // of each other, considering differing speeds and possible position update lags
        if ((abs(row-player_x)<=1 && abs(col-player_y)<=1) || (abs(row - prevpos_x) <= 1 && abs(col - prevpos_y) <= 1)) {
            // Remove the gold shard immediately
            map[row][col]= ' ';
            GS_counter++; // Increment the counter
            if (GS_counter>6) {
                GS_counter=6; // Ensure the counter never exceeds 6
            }
            pthread_mutex_unlock(&mutex);
            break; // Exit the loop
        }

        // Clear previous position of gold shard
        if (map[row][col]==GS) {
            map[row][col]= ' ';
        }

        // Move gold shard in the current dir
        if (dir==0) {
            col--;
            if (col==0) {
                col=COLUMN-2;
            }
        } else {
            col++;
            if (col==COLUMN-1) {
                col=1;
            }
        }

        // Check for collision with dungeon barriers and handle accordingly
        if (col<=0 || col>=COLUMN-1) {
            if (dir==0) {
                col=COLUMN-2; // Reappear on the opposite side
            } else {
                col=1; // Reappear on the opposite side
            }
        }

        // Draw gold shard at updated position
        map[row][col]= GS;

        pthread_mutex_unlock(&mutex);
        usleep(100000);

        // Update previous position of the adventurer
        prevpos_x= player_x;
        prevpos_y= player_y;
    }

    pthread_exit(NULL);
}