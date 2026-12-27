#include <stdio.h>
#include <stdlib.h>

// СПОСОБ 1: Решение  с использованием матрицы доски

// Я проверяю, не бьёт ли новый ферзь в (stroka, stolbec) уже стоящих ферзей на доске.
// Так как ферзи расставляются построчно сверху вниз, проверяются только столбец и диагонали выше.
static int is_safe_matrix(int **board, int k, int stroka, int stolbec) {
    // Я проверяю столбец выше текущей строки
    for (int i = 0; i < stroka; i++) {
        if (board[i][stolbec] == 1) return 0;
    }
    // Я проверяю левую верхнюю диагональ
    for (int i = stroka - 1, j = stolbec - 1; i >= 0 && j >= 0; i--, j--) {
        if (board[i][j] == 1) return 0;
    }
    // Я проверяю правую верхнюю диагональ
    for (int i = stroka - 1, j = stolbec + 1; i >= 0 && j < k; i--, j++) {
        if (board[i][j] == 1) return 0;
    }
    return 1; // Место свободно
}

// Я рекурсивно перебираю столбцы для каждой строки и вывожу все решения
static void backtrack_matrix(int **board, int k, int stroka, int *count) {
    if (stroka == k) {
        // Я дошёл до последней строки, значит, нашёл полную расстановку
        (*count)++;//увелич значение на которое указывает count
        printf("  [matrix]solution %d: ", *count);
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

    for (int stolbec = 0; stolbec < k; stolbec++) {
        if (is_safe_matrix(board, k, stroka, stolbec)) {
            board[stroka][stolbec] = 1; // Я ставлю ферзя
            backtrack_matrix(board, k, stroka + 1, count);
            board[stroka][stolbec] = 0; // Я убираю ферзя (шаг назад)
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

    printf(">> Method 1(matrix) total solutions for k=%d: %d\n\n", k, count);

    // Я освобождаю память
    for (int i = 0; i < k; i++) free(board[i]);
    free(board);
}

// СПОСОБ 2: Алгоритм Костюка Ю.Л. 

// Я использую три массива флага (stolbcy, right, left) для проверки за O(1)
// и массив queen для сохранения ответа Нумерация строк и столбцов  с 1 по k.
static void backtrack_kostyuk(int stroka, int k,
                              int *stolbcy, int *right, int *left,
                              int *queen, int *count) {
    if (stroka > k) {
        // Я расставил всех K ферзей вывожу перестановку queen[1..k]
        (*count)++;
        printf("kostyuk method:  %d: ", *count);
        for (int i = 1; i <= k; i++) {//условие выхода если stroka>k значит ферзи расставлены
            printf("%d ", queen[i]);
        }
        printf("\n");
        return;
    }

    for (int stolbec = 1; stolbec <= k; stolbec++) {
        // Я вычисляю индексы диагоналей со сдвигом, чтобы не было отрицательных чисел:
        // right (stolbec - stroka): диапазон 1-k .. k-1 -> сдвигаю на (k - 1)
        // left  (stolbec + stroka): диапазон 2 .. 2k   -> сдвигаю на -2
//самое мин знач в лев ниж углу где столб1 строк к (1-к),самое больш числ
//в прав верх углу , где столб к строк 1 (к-1),чтобы мин знач стало 0 ,надо приб (к-1)

//самое мал знач в лев верх углу столб1 строк1=2,чтобы мн знач стало 0 надо -2,тогда макс тоже сдвин
//2к-2
        int idx_right = (stolbec - stroka) + (k - 1);
        int idx_left  = (stolbec + stroka) - 2;

        // Я проверяю, свободны ли столбец и обе диагонали
        if (stolbcy[stolbec] == 0 && right[idx_right] == 0 && left[idx_left] == 0) {
            stolbcy[stolbec] = 1;    // Занимаю столбец
            right[idx_right] = 1;    // Занимаю правую диагональ
            left[idx_left] = 1;      // Занимаю левую диагональ
            queen[stroka] = stolbec; // Запоминаю столбец ферзя в этой строке

            backtrack_kostyuk(stroka + 1, k, stolbcy, right, left, queen, count);

            // Я откатываю изменения (backtrack)
            stolbcy[stolbec] = 0;
            right[idx_right] = 0;
            left[idx_left] = 0;
        }
    }
}

// Обёртка для второго способа: я готовлю массивы и запускаю алгоритм Костюка
void solve_with_kostyuk(int k) {
    // Размеры массивов согласно слайдам:
    int *stolbcy = (int *)calloc(k + 1, sizeof(int));     // столбцы 1..k
    int *right   = (int *)calloc(2 * k - 1, sizeof(int)); // сдвинутые правые диагонали
    int *left    = (int *)calloc(2 * k - 1, sizeof(int)); // сдвинутые левые диагонали
    int *queen   = (int *)calloc(k + 1, sizeof(int));     // ответ queen[1..k]

    int count = 0;
    backtrack_kostyuk(1, k, stolbcy, right, left, queen, &count);

    printf(">> method 2 (algoritm kostyuk):total solutions for K=%d: %d\n\n", k, count);

    free(stolbcy);
    free(right);
    free(left);
    free(queen);
}

int main(void) {
    int k;
    printf("vvedite razm doski i kolichestvo ferzei K (4,6 8): ");
    if (scanf("%d", &k) != 1 || k < 1) {
        printf("input error!\n");
        return 1;
    }

    printf("launch for k  = %d:\n", k);

    solve_with_matrix(k);
    solve_with_kostyuk(k);

    return 0;
}