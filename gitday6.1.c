#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BOARD_SIZE 3
#define INPUT_SIZE 128

static void display_board(const char board[BOARD_SIZE][BOARD_SIZE])
{
    int position = 1;

    printf("\n");
    for (int row = 0; row < BOARD_SIZE; row++) {
        printf(" ");
        for (int column = 0; column < BOARD_SIZE; column++) {
            char cell = board[row][column];
            printf(" %c ", cell == ' ' ? ('0' + position) : cell);
            if (column < BOARD_SIZE - 1) {
                printf("|");
            }
            position++;
        }
        printf("\n");
        if (row < BOARD_SIZE - 1) {
            printf(" ---+---+---\n");
        }
    }
    printf("\n");
}

static int has_won(const char board[BOARD_SIZE][BOARD_SIZE], char mark)
{
    for (int index = 0; index < BOARD_SIZE; index++) {
        if ((board[index][0] == mark && board[index][1] == mark &&
             board[index][2] == mark) ||
            (board[0][index] == mark && board[1][index] == mark &&
             board[2][index] == mark)) {
            return 1;
        }
    }

    return (board[0][0] == mark && board[1][1] == mark &&
            board[2][2] == mark) ||
           (board[0][2] == mark && board[1][1] == mark &&
            board[2][0] == mark);
}

static int read_position(int *position)
{
    char input[INPUT_SIZE];

    if (fgets(input, sizeof(input), stdin) == NULL) {
        return 0;
    }

    size_t length = strlen(input);
    if (length > 0 && input[length - 1] != '\n') {
        int character = getchar();
        if (character != EOF) {
            while (character != '\n' && character != EOF) {
                character = getchar();
            }
        }
        printf("Input is too long. Enter a number from 1 to 9.\n");
        return -1;
    }

    errno = 0;
    char *end = NULL;
    long value = strtol(input, &end, 10);
    while (isspace((unsigned char)*end)) {
        end++;
    }

    if (end == input || *end != '\0' || errno == ERANGE ||
        value < 1 || value > 9) {
        printf("Invalid input. Enter a number from 1 to 9.\n");
        return -1;
    }

    *position = (int)value;
    return 1;
}

int main(void)
{
    char board[BOARD_SIZE][BOARD_SIZE];
    memset(board, ' ', sizeof(board));

    char current_mark = 'X';
    int moves = 0;

    printf("Tic-Tac-Toe\n");
    printf("Choose a square by entering its number (1-9).\n");

    while (moves < BOARD_SIZE * BOARD_SIZE) {
        display_board(board);
        printf("Player %c, choose a square: ", current_mark);
        fflush(stdout);

        int position;
        int result = read_position(&position);
        if (result == 0) {
            printf("\nGame ended.\n");
            return 0;
        }
        if (result < 0) {
            continue;
        }

        int row = (position - 1) / BOARD_SIZE;
        int column = (position - 1) % BOARD_SIZE;
        if (board[row][column] != ' ') {
            printf("That square is already taken. Choose another.\n");
            continue;
        }

        board[row][column] = current_mark;
        moves++;

        if (has_won(board, current_mark)) {
            display_board(board);
            printf("Player %c wins!\n", current_mark);
            return 0;
        }

        if (moves == BOARD_SIZE * BOARD_SIZE) {
            display_board(board);
            printf("It's a draw!\n");
            return 0;
        }

        current_mark = current_mark == 'X' ? 'O' : 'X';
    }

    return 0;
}