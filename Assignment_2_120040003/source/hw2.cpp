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
int GS_counter=0;
char map[ROW][COLUMN + 1];

//4 pthread_t
pthread_t ADV_t;
pthread_t WAL_t_right[3];
pthread_t WAL_t_left[3];
pthread_t GS_t[6];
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

    //create mutex
    pthread_mutex_init(&mutex, NULL);

    //create adventurer thread
    pthread_create(&ADV_t, NULL, ADVENTURER, NULL);

    //wall threads moving right
    int wall_pos_right[3][2]={{2,1},{6,1},{12,1}};
    for (i=0; i<3; i++) {
        pthread_create(&WAL_t_right[i], NULL, WALL, (void *) wall_pos_right[i]);
    }

    //wall threads moving left
    int wall_pos_left[3][2]={{4,0},{10,0},{14,0}};
    for (i=0; i<3; i++) {
        pthread_create(&WAL_t_left[i], NULL, WALL, (void *) wall_pos_left[i]);
    }

    //create gold shard threads
    int gs_pos[6][2]={{1,1},{3,0},{5,1},{11,0},{13,1},{15,0}};
    for (i=0; i<6; i++) {
        pthread_create(&GS_t[i], NULL, GOLDSHARD, (void *) gs_pos[i]);
    }

    //join adventurer thread
    pthread_join(ADV_t, NULL);

    //join wall threads
    for (i=0; i<3; i++) {
        pthread_join(WAL_t_right[i], NULL);
    }
    for (i=0; i<3; i++) {
        pthread_join(WAL_t_left[i], NULL);
    }

    //join gold shard threads
    for (i=0; i<6; i++) {
        pthread_join(GS_t[i], NULL);
    }

    //destroy mutex
    pthread_mutex_destroy(&mutex);

    return 0;
}

void *ADVENTURER(void *arg) {
    while (1) {
        pthread_mutex_lock(&mutex);
        if (kbhit()) {
            char c= getchar();
            c= tolower(c);

            int nextpos_x= player_x;
            int nextpos_y= player_y;

            //user inputs, quitting condition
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
                exit(0);
            }

            //losing condition
            if (map[nextpos_x][nextpos_y]== WL) {
                printf("\033[H\033[2J");
                printf("You lose the game!!\n");
                pthread_mutex_unlock(&mutex);

                exit(0);
            }

            //update adventurer position
            map[player_x][player_y]= ' ';
            player_x= nextpos_x;
            player_y= nextpos_y;
            map[player_x][player_y]= PLAYER;

            //check for gold shard and disappear
            if (map[player_x][player_y]==GS) {
                GS_counter++;
                map[player_x][player_y]= ' ';
            }
        }
        pthread_mutex_unlock(&mutex);
        map_print();
        usleep(75000);

        //winning condition
        if (GS_counter==6) {
            printf("\033[H\033[2J");
            printf("You win the game!!\n");
            pthread_mutex_unlock(&mutex);
            exit(0);
        }
    }
    pthread_exit(NULL);
}

/* Wall thread function */
void *WALL(void *arg) {
    int *pos= (int *) arg;
    int row= pos[0];
    int dir= pos[1];
    int col_start= rand()%(COLUMN-16)+1; //randomize
    int col[15];
    int i;

    //initial wall position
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

        //clear positions for wall movement
        for (i=0; i<15; i++) {
            if (map[row][col[i]]==WL) {
                map[row][col[i]]= ' ';
            }
        }

        //update wall movement position
        for (i=0; i<15; i++) {
            col[i]+=(dir==0)?-1:1;

            //check for collision with border
            if (col[i]<=0) {
                col[i]=COLUMN-2;
            } else if (col[i]>=COLUMN-1) {
                col[i]=1;
            }
        }

        for (i=0; i<15; i++) {
            map[row][col[i]]= WL;
        }

        //losing condition
        if (map[player_x][player_y]==WL) {
            printf("\033[H\033[2J");
            printf("You lose the game!!\n");
            pthread_mutex_unlock(&mutex);
            exit(0);
        }

        pthread_mutex_unlock(&mutex);
        usleep(85000);
    }

    pthread_exit(NULL);
}

void *GOLDSHARD(void *arg) {
    int *pos= (int *) arg;
    int row= pos[0];
    int dir= rand()%2; //randomize direction
    int col= (dir==0)?rand()%15+1:COLUMN-15+rand()%15;
    int prevpos_x, prevpos_y;

    while (1) {
        pthread_mutex_lock(&mutex);

        //0-$ collision 2
        if (row==player_x && col==player_y) {
            GS_counter++;
            if (GS_counter>6) {
                GS_counter=6;
            }
            pthread_mutex_unlock(&mutex);
            break;
        }

        //0-$ condition 3
        if ((abs(row-player_x)<=1 && abs(col-player_y)<=1) || (abs(row-prevpos_x)<=1 && abs(col-prevpos_y)<=1)) {
            map[row][col]= ' ';
            GS_counter++;
            if (GS_counter>6) {
                GS_counter=6;
            }
            pthread_mutex_unlock(&mutex);
            break;
        }

        //update gold shard position
        if (map[row][col]==GS) {
            map[row][col]= ' ';
        }

        //gold shard movement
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

        //collision with barriers and reappear
        if (col<=0 || col>=COLUMN-1) {
            if (dir==0) {
                col=COLUMN-2;
            } else {
                col=1;
            }
        }

        //update gold shard position
        map[row][col]= GS;

        pthread_mutex_unlock(&mutex);
        usleep(100000);

        //previous position of adventurer
        prevpos_x= player_x;
        prevpos_y= player_y;
    }

    pthread_exit(NULL);
}