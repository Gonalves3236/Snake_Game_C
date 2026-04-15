#include "include/raylib.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

#define mapa "mapa1.txt"

#define LARGURA 800
#define ALTURA 800
#define TILESIZE 40

#define SNAKECOLOR DARKGREEN
#define TAILCOLOR GREEN
#define TIPTAILCOLOR GREEN

#define MAX_RECORDS 10

#define NORTH 1
#define SOUTH 2
#define WEST 3
#define EAST 4

bool playing = false;

typedef enum {
    MENU_INICIAR_JOGO,
    MENU_OPCOES,
    MENU_SAIR,
    MENU_TOTAL_OPCOES
} MenuOption;

typedef struct Snake {
    Vector2 position;
    Vector2* tail;
    int tailSize;
    int maxTailSize;
    int speed;
    int direction;
    Color color;
} Snake;

Snake player = {
    .position = {10, 10},
    .tail = NULL,
    .tailSize = 1,
    .maxTailSize = 4,
    .speed = 0,
    .direction = EAST,
    .color = SNAKECOLOR
};

typedef struct {
    int x;
    int y;
} IntVector2;

bool allowMove = false;
int lastDir = EAST;
bool spawnFruit = true;

int rows, cols, num_objects;
IntVector2* objects;

int score = 0;

int pass = 0;

IntVector2 startPos;

int compareScores(const void *a, const void *b) {
    int scoreA = *(int *)a;
    int scoreB = *(int *)b;
    return scoreB - scoreA; // Descending order
}

void saveScore(int newScore) {
    int scores[MAX_RECORDS + 1]; // Array to hold up to 11 scores (10 existing + 1 new)
    int numScores = 0;

    // Open the file to read existing scores
    FILE *file = fopen("record.txt", "r");
    if (file != NULL) {
        while (fscanf(file, "%d", &scores[numScores]) != EOF && numScores < MAX_RECORDS) {
            numScores++;
        }
        fclose(file);
    }

    // Add the new score to the array
    scores[numScores++] = newScore;

    // Sort the scores in descending order
    qsort(scores, numScores, sizeof(int), compareScores);

    // Limit to the top 10 scores
    if (numScores > MAX_RECORDS) {
        numScores = MAX_RECORDS;
    }

    // Open the file to write the top 10 scores
    file = fopen("record.txt", "w");
    if (file != NULL) {
        for (int i = 0; i < numScores; i++) {
            fprintf(file, "%d\n", scores[i]);
        }
        fclose(file);
    } else {
        printf("Error opening file for writing!\n");
    }
}

bool isVector2InArray(Vector2 arr[], int size, Vector2 element) {
    for (int i = 0; i < size; i++) {
        if (arr[i].x == element.x && arr[i].y == element.y) {
            return true; // Element found
        }
    }
    return false; // Element not found
}

void initSnake(Snake* player) {
    player->tail = (Vector2*)malloc(player->maxTailSize * sizeof(Vector2));
    if (player->tail == NULL) {
        exit(1);
    }
    player->tail[0] = player->position;
    player->tailSize = 1;
}

void freeSnake(Snake* player) {
    free(player->tail);
    player->tail = NULL;
    player->tailSize = 0;
}

void increaseTailSize(Snake* player) {
    if (player->tailSize >= player->maxTailSize) {
        player->maxTailSize += 4;
        player->tail = (Vector2*)realloc(player->tail, player->maxTailSize * sizeof(Vector2));
        if (player->tail == NULL) {
            exit(1);
        }
    }
    player->tailSize++;
}

void updateTail(Snake* player) {
    for (int i = player->tailSize - 1; i > 0; i--) {
        player->tail[i] = player->tail[i - 1];
        if (player->position.x == player->tail[i].x && player->position.y == player->tail[i].y) {
            saveScore(score);
            playing = false;
        }
    }
    player->tail[0] = player->position;
}


void updatePosition(Snake* player, char** map, int frameCounter, int* lastDir) {
    if (frameCounter % (10-player->speed) == 0) {
        allowMove = true;
    }
    if (allowMove == true) {
        if (player->direction == EAST) {
            player->position.x += 1;
            allowMove = false;
            *lastDir = EAST;
        }
        if (player->direction == WEST) {
            player->position.x -= 1;
            allowMove = false;
            *lastDir = WEST;
        }
        if (player->direction == NORTH) {
            player->position.y -= 1;
            allowMove = false;
            *lastDir = NORTH;
        }
        if (player->direction == SOUTH) {
            player->position.y += 1;
            allowMove = false;
            *lastDir = SOUTH;
        }

        int x = player->position.x;
        int y = player->position.y;


        if(map[y][x] == '#'){
            saveScore(score);
            playing = false;
        }
        else if(map[y][x] == 'F'){
            map[y][x] = ' ';
            spawnFruit = true;
            increaseTailSize(player);
            score+=100;
        }
        else if(map[y][x] == 'E'){
            map[y][x] = ' ';
            spawnFruit = true;
            increaseTailSize(player);
            if(player->speed < 4){
                player->speed++;
            }
            score+=300;
        }
        else if(isdigit(map[y][x])) {
            int digit = map[y][x] - '0';
            Vector2 entrance1 = { -1, -1 };
            Vector2 entrance2 = { -1, -1 };

            for(int j = 0; j < rows; j++){
                for(int i = 0; i < cols; i++){
                    if(map[j][i] == digit + '0'){
                        if (entrance1.x == -1 && entrance1.y == -1) {
                            entrance1 = (Vector2){i, j};
                        } else {
                            entrance2 = (Vector2){i, j};
                        }
                    }
                }
            }

            if (player->position.x == entrance1.x && player->position.y == entrance1.y) {
                player->position.x = entrance2.x;
                player->position.y = entrance2.y;
                player->direction = objects[digit].x;
            } else if (player->position.x == entrance2.x && player->position.y == entrance2.y) {
                player->position.x = entrance1.x;
                player->position.y = entrance1.y;
                player->direction = objects[digit].y; 
            }
        }


        updateTail(player); // Update tail after moving
    }
}

void moveSnake(Snake* player, char** map, int frameCounter) {
    updatePosition(player, map, frameCounter, &lastDir);

    if (IsKeyPressed(KEY_KP_3)) {
        if (lastDir != WEST) {
            player->direction = EAST;
        }
    }
    if (IsKeyPressed(KEY_KP_1)) {
        if (lastDir != EAST) {
            player->direction = WEST;
        }
    }
    if (IsKeyPressed(KEY_KP_5)) {
        if (lastDir != SOUTH) {
            player->direction = NORTH;
        }
    }
    if (IsKeyPressed(KEY_KP_2)) {
        if (lastDir != NORTH) {
            player->direction = SOUTH;
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        exit(1);
    }

    for (int i = 0; i < player->tailSize; i++) {
        if(i == 0){
            DrawRectangle(player->tail[i].x*TILESIZE, player->tail[i].y*TILESIZE, TILESIZE, TILESIZE, SNAKECOLOR);
        }
        else if(i == player->tailSize-1){
            DrawRectangle(player->tail[i].x*TILESIZE, player->tail[i].y*TILESIZE, TILESIZE, TILESIZE, TAILCOLOR);
        }
        else{
            DrawRectangle(player->tail[i].x*TILESIZE, player->tail[i].y*TILESIZE, TILESIZE, TILESIZE, TIPTAILCOLOR);
        }
    }
}

char** readmap(const char* filename, int* rows, int* cols, IntVector2** objects, int* num_objects) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        printf("Error opening file\n");
        return NULL;
    }

    // Read map dimensions
    fscanf(file, "%d %d", rows, cols);

    // Read the number of objects
    fscanf(file, "%d", num_objects);

    *objects = (IntVector2*)malloc(*num_objects * sizeof(IntVector2));

    // fgetc(file);

    // Print object lines
    for (int i = 0; i < *num_objects; i++) {
        fscanf(file, "%d %d", &(*objects)[i].x, &(*objects)[i].y);
    }

    fgetc(file);

    // Allocate memory for the map matrix
    char** map = (char**)malloc(*rows * sizeof(char*));
    for (int i = 0; i < *rows; i++) {
        map[i] = (char*)malloc((*cols + 2) * sizeof(char));// +1 for null terminator
        fgets(map[i], *cols + 2, file); // +2 to include newline and null terminator
        map[i][*cols] = '\0'; // Ensure the string is null-terminated
    }

    fclose(file);
    return map;
}

void renderMap(char** map, int rows, int cols) {
    int tileSize = TILESIZE;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            int x = j * tileSize;
            int y = i * tileSize;
            DrawRectangleLines(x, y, tileSize, tileSize, BLACK);

            if (map[i][j] == '#') {
                DrawRectangle(x, y, tileSize, tileSize, BROWN);
            }
            else if (map[i][j] == '0') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, BLUE);
            }
            else if (map[i][j] == '1') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, RED);
            }
            else if (map[i][j] == '2') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, GRAY);
            }
            else if (map[i][j] == '3') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, YELLOW);
            }
            else if (map[i][j] == '4') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, GREEN);
            }
            else if (map[i][j] == '5') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, ORANGE);
            }
            else if (map[i][j] == '6') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, PINK);
            }
            else if (map[i][j] == '7') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, BLACK);
            }
            else if (map[i][j] == '8') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, PURPLE);
            }
            else if (map[i][j] == '9') {
                DrawRing((Vector2){x + tileSize / 2, y + tileSize / 2}, tileSize / 4, tileSize / 2, 0, 360, 32, VIOLET);
            }
            else if (map[i][j] == 'F') {
                DrawCircle(x + tileSize / 2, y + tileSize / 2, tileSize / 2, ORANGE);
            }
            else if (map[i][j] == 'E') {
                DrawCircle(x + tileSize / 2, y + tileSize / 2, tileSize / 2, RED);
            }
            else if (map[i][j] == 'S') {
                startPos.x = j;
                startPos.y = i;
            }
        }
    }
}

void fruit(char** map, int rows, int cols, Snake* player) {
    if (spawnFruit == true) {
        while( spawnFruit ){
            int randomRow = GetRandomValue(0, rows - 1);
            int randomCol = GetRandomValue(0, cols - 1);

            if (map[randomRow][randomCol] == ' ') {
                Vector2 randomPosition = {randomCol * TILESIZE, randomRow * TILESIZE};

                if (!isVector2InArray(player->tail, player->tailSize, randomPosition)) {
                    if(GetRandomValue(0, 7) == 0){
                        map[randomRow][randomCol] = 'E';
                        spawnFruit = false;
                    }
                    else{
                        map[randomRow][randomCol] = 'F';
                        spawnFruit = false;
                    }
                }
            }
        }
    }
}

void updateScoreText(char* texto, int score) {
    sprintf(texto, "Pontuação: %d", score); // Format the text with the score
}

int playGame(){
    playing = true;
    char** map = readmap(mapa, &rows, &cols, &objects, &num_objects);
    if (map == NULL) {
        return 1; // Error handling if file cannot be read
    }
    
    renderMap(map, rows, cols);

    printf("Objects:\n");
    for (int i = 0; i < num_objects; i++) {
        printf("Object %d: (%d, %d)\n", i + 1, objects[i].x, objects[i].y);
    }
    char texto[50] = "Pontuação: "; // Initial text

    SetTargetFPS(60);

    initSnake(&player);

    int frameCounter = 0; 
    // Main loop
    player.position.x = startPos.x;
    player.position.y = startPos.y;
    player.direction = EAST;
    while (!WindowShouldClose() && playing) {
        // Handle user input
        moveSnake(&player, map, frameCounter);

        updateScoreText(texto, score);

        // Drawing
        BeginDrawing();
        ClearBackground(RAYWHITE);

        fruit(map, rows, cols, &player);
        renderMap(map, rows, cols);

        // Draw the text
        DrawText(texto, 0, 0, TILESIZE, RED);

        EndDrawing();
        frameCounter++;
    }

    // Free allocated memory
    for (int i = 0; i < rows; i++) {
        free(map[i]);
    }
    free(map);
    freeSnake(&player);
    return 0;
}

void showScores() {
    FILE *file = fopen("record.txt", "r");
    if (file == NULL) {
        printf("Error opening file for reading!\n");
        return;
    }

    int scores[MAX_RECORDS];
    int numScores = 0;
    while (fscanf(file, "%d", &scores[numScores]) != EOF && numScores < MAX_RECORDS) {
        numScores++;
    }
    fclose(file);


    bool done = false; // Variable to track if the user wants to return to the menu

    while (!WindowShouldClose() && !done) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        char text[50];
        sprintf(text, "Top %d Recordes:", MAX_RECORDS);
        DrawText(text, 10, 10, 20, BLACK);

        for (int i = 0; i < numScores; i++) {
            sprintf(text, "%d. %d", i + 1, scores[i]);
            DrawText(text, 10, 40 + i * 30, 20, BLACK);
        }

        DrawText("Press Enter or Escape to return to menu", 10, ALTURA - 30, 20, GRAY);

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE)) {
            done = true; // Set done to true to exit the loop
        }

        EndDrawing();
    }
}



int menu() {
    MenuOption selectedOption = MENU_INICIAR_JOGO;

    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_DOWN)) {
            selectedOption = (selectedOption + 1) % MENU_TOTAL_OPCOES;
        }
        if (IsKeyPressed(KEY_UP)) {
            selectedOption = (selectedOption - 1 + MENU_TOTAL_OPCOES) % MENU_TOTAL_OPCOES;
        }

        if (IsKeyPressed(KEY_ENTER)) {
            if (selectedOption == MENU_INICIAR_JOGO) {
                spawnFruit = true;
                score = 0;
                playGame();
            }
            else if (selectedOption == MENU_OPCOES) {
                showScores(); // Call showScores to display the scores
            }
            else if (selectedOption == MENU_SAIR) {
                CloseWindow();
            }
        }

        BeginDrawing();
        ClearBackground(DARKGRAY);

        char text[50] = "SNAKE II";
        int textWidth = MeasureText(text, 20);
        DrawText(text, LARGURA / 2 - textWidth, ALTURA / 4, 40, GREEN);

        const char* menuText[] = {"Iniciar Jogo", "Mostrar recordes", "Sair"};
        for (int i = 0; i < MENU_TOTAL_OPCOES; i++) {
            if (i == selectedOption) {
                DrawText(menuText[i], LARGURA / 2 - MeasureText(menuText[i], 20) / 2, ALTURA / 2 + i * 30, 20, RED);
            } else {
                DrawText(menuText[i], LARGURA / 2 - MeasureText(menuText[i], 20) / 2, ALTURA / 2 + i * 30, 20, BLACK);
            }
        }

        EndDrawing();
    }
    return 0;
}


int main() {
    InitWindow(LARGURA, ALTURA, "SNAKE");
    SetTargetFPS(60);
    menu();
    CloseWindow();
    return 0;
}