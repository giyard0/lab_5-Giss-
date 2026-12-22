#include <stdio.h>
#include <stdlib.h>

// СПОСОБ 1: Решение «в лоб» с использованием матрицы доски

// Я проверяю, не бьёт ли новый ферзь в (row, col) уже стоящих ферзей на доске.
// Так как ферзи расставляются  построчно сверху вниз, проверяютсятолько столбец и диагонали выше.
static int is_safe_matrix(int **board, int k, int row, int col) {
    // Я проверяю столбец выше текущей строки
    for (int i = 0; i < row; i++) {
        if (board[i][col] == 1) return 0;
    }
    // Я проверяю левую верхнюю диагональ
    for (int i = row - 1, j = col - 1; i >= 0 && j >= 0; i--, j--) {
        if (board[i][j] == 1) return 0;
    }
    // Я проверяю правую верхнюю диагональ
    for (int i = row - 1, j = col + 1; i >= 0 && j < k; i--, j++) {
        if (board[i][j] == 1) return 0;
    }
    return 1; // Место свободно
}

// Я рекурсивно перебираю столбцы для каждой строки и вывожу все решения
static void backtrack_matrix(int **board, int k, int row, int *count) {
    if (row == k) {
        // Я дошёл до последней строки значит, нашёл полную расстановку
        (*count)++;
        printf("  [Матрица] Решение %d: ", *count);
        for (int i = 0; i < k; i++) {
            for (int j = 0; j < k; j++) {
                if (board[i][j] == 1) {
                    printf("%d ", j + 1); // Вывожу номер столбца (с 1)
                    break;
                }
            }
        }
        printf("\n");
        return;
    }

    for (int col = 0; col < k; col++) {
        if (is_safe_matrix(board, k, row, col)) {
            board[row][col] = 1;// Я ставлю ферзя
            backtrack_matrix(board, k, row + 1, count);
            board[row][col] = 0;// Я убираю ферзя (шаг назад)
        }
    }
}

// Обёртка для первого способа: я выделяю память под матрицу KxK и запускаю поиск
void solve_with_matrix(int k) {
    int **board = (int **)malloc(k * sizeof(int *));
    for (int i = 0; i < k; i++) {
        board[i] = (int *)calloc(k, sizeof(int)); // Я заполняю нулями
    }

    int count = 0;
    backtrack_matrix(board, k, 0, &count);

    printf(">> Способ 1 (матрица): всего решений для K=%d: %d\n\n", k, count);

    // Я освобождаю память
    for (int i = 0; i < k; i++) free(board[i]);
    free(board);
}