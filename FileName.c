/*
 * Автор: Измалков И.А.
 * Файл содержит программу анализа функций Y(x) и V(x):
 * вычисление значений, табулирование, построение графиков
 * и обработку динамических массивов.
 */

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <locale.h>

/* Размеры и параметры программы */
#define ARGS_COUNT 10
#define PLOT_COLS 60
#define PLOT_ROWS 40
#define ITEMS_PER_LINE 5
#define ODZ_EPS 1e-14
#define STEP_EPS 1e-15

/* Границы области определения функции V(x) */
#define V_BOUND_1 10.0
#define V_BOUND_2 15.0

/* Форматы вывода таблиц и массивов */
#define ARRAY_VALUE_FORMAT "%14.6f"
#define TABLE_X_FORMAT "%16.10f | "
#define TABLE_VALUE_FORMAT "%20.10f\n"

/* Команды главного меню */
#define CMD_EXIT 0
#define CMD_FUNC_Y 1
#define CMD_FUNC_V 2
#define CMD_ARRAY 3

/* Пункты меню режимов */
#define MENU_BACK 0
#define MODE_POINT 1
#define MODE_TABLE 2
#define MODE_PLOT 3
#define MODE_ARGS 4

/* Пункты меню обработки массива */
#define ARRAY_KEEP 1
#define ARRAY_FILTER 2

/* Способы получения массива */
#define SOURCE_MANUAL 1
#define SOURCE_RANDOM 2

/* Способы задания набора аргументов */
#define ARG_MANUAL 1
#define ARG_STEPS 2
#define ARG_RANDOM 3

/* Типы промежутков табулирования */
#define INTERVAL_OPEN 1
#define INTERVAL_LEFT_CLOSED 2
#define INTERVAL_RIGHT_CLOSED 3
#define INTERVAL_CLOSED 4

/* Прототипы функций */
double calc_y(double x);
double calc_v(double x);
int is_odz_y(double x);
double calc_point(double a, double h, int i);
int fill_interval(double *ptr_xs, double a, double b, double h, int kind);
double *fill_steps(double *ptr_xs, double xmin, double dx, int count);
double *fill_random(double *ptr_xs, double xmin, double xmax, int count);
char *build_plot(double (*ptr_func)(double), double a, double b);
int select_negative(const double *ptr_values, int count, double *ptr_negatives);
double *shell_sort(double *ptr_values, int count);

int main(void) {
    double (*ptr_func)(double) = NULL;  /* указатель на выбранную функцию */
    double *ptr_xs = NULL;              /* массив аргументов */
    double *ptr_values = NULL;          /* исходный массив */
    double *ptr_negatives = NULL;       /* массив отрицательных чисел */
    char *ptr_grid = NULL;              /* текстовая матрица графика */
    double a = 0.0;                     /* левая граница */
    double b = 0.0;                     /* правая граница */
    double h = 0.0;                     /* шаг табулирования */
    double x = 0.0;                     /* аргумент функции */
    double xmin = 0.0;                  /* начальное значение аргумента */
    double dx = 0.0;                    /* шаг изменения аргумента */
    int cmd = 0;                        /* команда главного меню */
    int mode = 0;                       /* режим работы с функцией */
    int submode = 0;                    /* способ задания аргументов */
    int kind = 0;                       /* тип промежутка */
    int source = 0;                     /* способ получения массива */
    int count = 0;                      /* количество элементов */
    int neg_count = 0;                  /* количество отрицательных чисел */
    int i = 0;                          /* счетчик цикла */
    size_t capacity = 0;                /* размер выделяемой памяти */
    char name = 'Y';                    /* имя выбранной функции */

    if (setlocale(LC_ALL, "ru_RU.UTF-8") == NULL) {
        setlocale(LC_ALL, "Russian");
    }
    srand((unsigned)time(NULL));

    printf("============================================================\n");
    printf("Добро пожаловать!\n");
    printf("Программа предназначена для анализа функций Y(x) и V(x):\n");
    printf("вычисления значений, табулирования и построения графиков,\n");
    printf("а также для обработки динамических массивов.\n");
    printf("============================================================\n");
    printf("Формулы функций:\n");
    printf("Y(x) = x^3 + x / sin(x), ОДЗ: sin(x) != 0\n");
    printf("V(x) = 0.5 * x^2 - sin(x), при x < 10\n");
    printf("     = exp(x + 1),          при 10 <= x <= 15\n");
    printf("     = sin(x^2 + 1),        при x > 15\n");
    printf("Дробные числа вводите через запятую.\n\n");

    while (1) {
        printf("\n==================== МЕНЮ ====================\n");
        printf("1. Функция Y(x)\n");
        printf("2. Функция V(x)\n");
        printf("3. Обработка массива\n");
        printf("0. Выход из программы\n");
        printf("Ваш выбор: ");
        scanf("%d", &cmd);

        if (cmd == CMD_EXIT) {
            break;
        }

        if (cmd == CMD_ARRAY) {
            printf("Введите количество элементов массива: ");
            scanf("%d", &count);
            if (count <= 0) {
                printf("Количество элементов должно быть положительным.\n");
                continue;
            }
            ptr_values = (double *)malloc((size_t)count * sizeof(double));
            if (ptr_values == NULL) {
                printf("Ошибка выделения памяти.\n");
                continue;
            }
            printf("Способ получения массива (1 - вручную, 2 - случайно): ");
            scanf("%d", &source);
            if (source == SOURCE_MANUAL) {
                printf("Введите элементы массива:\n");
                for (i = 0; i < count; i++) {
                    printf("Элемент [%d] = ", i + 1);
                    scanf("%lf", &ptr_values[i]);
                }
            } else if (source == SOURCE_RANDOM) {
                printf("Введите левую и правую границы (a и b): ");
                scanf("%lf%lf", &a, &b);
                ptr_values = fill_random(ptr_values, a, b, count);
            } else {
                printf("Неверный способ ввода.\n");
                free(ptr_values);
                ptr_values = NULL;
                continue;
            }

            printf("\nИсходный массив:\n");
            for (i = 0; i < count; i++) {
                printf(ARRAY_VALUE_FORMAT, ptr_values[i]);
                if ((i + 1) % ITEMS_PER_LINE == 0 || i == count - 1) {
                    printf("\n");
                }
            }

            printf("\n1. Оставить массив без изменений\n");
            printf("2. Выделить отрицательные и отсортировать\n");
            printf("0. Назад\n");
            printf("Ваш выбор: ");
            mode = MENU_BACK;
            scanf("%d", &mode);

            if (mode == ARRAY_FILTER) {
                ptr_negatives = (double *)malloc((size_t)count * sizeof(double));
                if (ptr_negatives == NULL) {
                    printf("Ошибка выделения памяти.\n");
                    free(ptr_values);
                    ptr_values = NULL;
                    continue;
                }
                neg_count = select_negative(ptr_values, count, ptr_negatives);
                if (neg_count == 0) {
                    printf("Отрицательных чисел в массиве нет.\n");
                } else {
                    ptr_negatives = shell_sort(ptr_negatives, neg_count);
                    printf("Отрицательные числа по возрастанию:\n");
                    for (i = 0; i < neg_count; i++) {
                        printf(ARRAY_VALUE_FORMAT, ptr_negatives[i]);
                        if ((i + 1) % ITEMS_PER_LINE == 0 || i == neg_count - 1) {
                            printf("\n");
                        }
                    }
                }
                free(ptr_negatives);
                ptr_negatives = NULL;
            } else if (mode == ARRAY_KEEP) {
                printf("Массив оставлен без изменений.\n");
            } else if (mode != MENU_BACK) {
                printf("Неверный пункт меню.\n");
            }
            free(ptr_values);
            ptr_values = NULL;
            continue;
        }

        if (cmd == CMD_FUNC_Y) {
            ptr_func = calc_y;
            name = 'Y';
        } else if (cmd == CMD_FUNC_V) {
            ptr_func = calc_v;
            name = 'V';
        } else {
            printf("Неверный пункт меню.\n");
            continue;
        }

        printf("\n1. Значение %c(x) в точке\n", name);
        printf("2. Таблица значений %c(x)\n", name);
        printf("3. График %c(x)\n", name);
        printf("4. Набор аргументов\n");
        printf("0. Назад\n");
        printf("Режим: ");
        mode = MENU_BACK;
        scanf("%d", &mode);

        count = 0;
        if (mode == MODE_POINT) {
            printf("Введите x: ");
            scanf("%lf", &x);
            ptr_xs = (double *)malloc(sizeof(double));
            if (ptr_xs == NULL) {
                printf("Ошибка выделения памяти.\n");
                continue;
            }
            ptr_xs[0] = x;
            count = 1;
        } else if (mode == MODE_TABLE) {
            a = 0.0;
            b = 0.0;
            h = 0.0;
            kind = 0;
            printf("Введите левую границу (a) и правую границу (b): ");
            scanf("%lf%lf", &a, &b);
            printf("Введите шаг (h > 0): ");
            scanf("%lf", &h);
            printf("Тип промежутка (1 - (a,b), 2 - [a,b), 3 - (a,b], 4 - [a,b]): ");
            scanf("%d", &kind);
            if (h <= 0.0 || b < a || kind < INTERVAL_OPEN || kind > INTERVAL_CLOSED) {
                printf("Некорректные параметры табулирования.\n");
                continue;
            }
            capacity = (size_t)((b - a) / h) + 2;
            ptr_xs = (double *)malloc(capacity * sizeof(double));
            if (ptr_xs == NULL) {
                printf("Ошибка выделения памяти.\n");
                continue;
            }
            count = fill_interval(ptr_xs, a, b, h, kind);
        } else if (mode == MODE_PLOT) {
            a = 0.0;
            b = 0.0;
            printf("Границы графика a и b: ");
            scanf("%lf%lf", &a, &b);
            if (a >= b) {
                printf("Левая граница должна быть меньше правой.\n");
                continue;
            }
            printf("\nГРАФИК ФУНКЦИИ %c(x)\n", name);
            ptr_grid = build_plot(ptr_func, a, b);
            if (ptr_grid == NULL) {
                printf("Ошибка выделения памяти.\n");
                continue;
            }
            printf("%s", ptr_grid);
            free(ptr_grid);
            ptr_grid = NULL;
            continue;
        } else if (mode == MODE_ARGS) {
            submode = 0;
            a = 0.0;
            b = 0.0;
            h = 0.0;
            count = 0;
            printf("1. Ввести значения вручную\n");
            printf("2. Десять точек с шагом dx\n");
            printf("3. Случайные значения из интервала\n");
            printf("0. Назад\n");
            printf("Способ: ");
            scanf("%d", &submode);

            if (submode == MENU_BACK) {
                continue;
            } else if (submode == ARG_MANUAL) {
                printf("Введите количество аргументов: ");
                scanf("%d", &count);
                if (count <= 0) {
                    printf("Количество аргументов должно быть положительным.\n");
                    continue;
                }
                ptr_xs = (double *)malloc((size_t)count * sizeof(double));
                if (ptr_xs == NULL) {
                    printf("Ошибка выделения памяти.\n");
                    continue;
                }
                printf("Введите аргументы:\n");
                for (i = 0; i < count; i++) {
                    printf("x[%d] = ", i + 1);
                    scanf("%lf", &ptr_xs[i]);
                }
            } else if (submode == ARG_STEPS) {
                printf("Начальный x (xmin) и шаг (dx): ");
                scanf("%lf%lf", &xmin, &dx);
                ptr_xs = (double *)malloc(ARGS_COUNT * sizeof(double));
                if (ptr_xs == NULL) {
                    printf("Ошибка выделения памяти.\n");
                    continue;
                }
                ptr_xs = fill_steps(ptr_xs, xmin, dx, ARGS_COUNT);
                count = ARGS_COUNT;
            } else if (submode == ARG_RANDOM) {
                printf("Введите количество аргументов: ");
                scanf("%d", &count);
                if (count <= 0) {
                    printf("Количество аргументов должно быть положительным.\n");
                    continue;
                }
                printf("Границы a и b (a < b): ");
                scanf("%lf%lf", &a, &b);
                if (a >= b) {
                    printf("Левая граница должна быть меньше правой.\n");
                    continue;
                }
                ptr_xs = (double *)malloc((size_t)count * sizeof(double));
                if (ptr_xs == NULL) {
                    printf("Ошибка выделения памяти.\n");
                    continue;
                }
                ptr_xs = fill_random(ptr_xs, a, b, count);
            } else {
                printf("Неверный способ задания аргументов.\n");
                continue;
            }
        } else if (mode == MENU_BACK) {
            continue;
        } else {
            printf("Неверный пункт меню.\n");
            continue;
        }

        printf("\n-----------------------------------------------\n");
        printf("             ТАБЛИЦА ЗНАЧЕНИЙ %c(x)\n", name);
        printf("-----------------------------------------------\n");
        printf("             X |                %c(X)\n", name);
        printf("-----------------------------------------------\n");
        for (i = 0; i < count; i++) {
            printf(TABLE_X_FORMAT, ptr_xs[i]);
            if (ptr_func == calc_y && !is_odz_y(ptr_xs[i])) {
                printf("значение вне ОДЗ\n");
            } else {
                printf(TABLE_VALUE_FORMAT, ptr_func(ptr_xs[i]));
            }
        }
        printf("-----------------------------------------------\n");
        free(ptr_xs);
        ptr_xs = NULL;
    }

    printf("\nПрограмма завершена.\n");
    return 0;
}

/*
 * Проверяет, входит ли значение x в область допустимых значений функции Y(x).
 * x - проверяемый аргумент.
 * Возвращает 1, если значение допустимо, и 0 в противном случае.
 */
int is_odz_y(double x) {
    return fabs(sin(x)) > ODZ_EPS;
}

/*
 * Вычисляет значение функции Y(x) = x^3 + x / sin(x).
 * x - аргумент функции.
 * Возвращает значение функции или NAN, если аргумент вне ОДЗ.
 */
double calc_y(double x) {
    if (!is_odz_y(x)) {
        return NAN;
    }
    return x * x * x + x / sin(x);
}

/*
 * Вычисляет значение кусочно-заданной функции V(x).
 * x - аргумент функции.
 * Возвращает вычисленное значение функции.
 */
double calc_v(double x) {
    if (x < V_BOUND_1) {
        return 0.5 * x * x - sin(x);
    }
    if (x <= V_BOUND_2) {
        return exp(x + 1.0);
    }
    return sin(x * x + 1.0);
}

/*
 * Вычисляет очередное значение аргумента.
 * a - начальное значение, h - шаг, i - номер точки.
 * Возвращает значение a + i * h.
 */
double calc_point(double a, double h, int i) {
    return a + i * h;
}

/*
 * Заполняет динамический массив значениями аргумента на промежутке.
 * ptr_xs - указатель на массив, a и b - границы промежутка, h - шаг,
 * kind - тип промежутка.
 * Возвращает количество записанных элементов.
 */
int fill_interval(double *ptr_xs, double a, double b, double h, int kind) {
    double steps;
    int i;
    int count = 0;

    steps = (b - a) / h;
    if (fabs(steps - round(steps)) <= STEP_EPS * steps) {
        steps = round(steps);
    }
    i = (kind == INTERVAL_OPEN || kind == INTERVAL_RIGHT_CLOSED);
    for (; i <= steps; i++) {
        if (i == steps && (kind == INTERVAL_OPEN || kind == INTERVAL_LEFT_CLOSED)) {
            break;
        }
        if (i == steps) {
            ptr_xs[count] = b;
        } else {
            ptr_xs[count] = calc_point(a, h, i);
        }
        count++;
    }
    return count;
}

/*
 * Заполняет динамический массив count значениями с шагом dx.
 * ptr_xs - указатель на массив, xmin - начальное значение,
 * dx - шаг, count - количество элементов.
 * Возвращает указатель на заполненный массив.
 */
double *fill_steps(double *ptr_xs, double xmin, double dx, int count) {
    int i;

    for (i = 0; i < count; i++) {
        ptr_xs[i] = calc_point(xmin, dx, i);
    }
    return ptr_xs;
}

/*
 * Заполняет динамический массив случайными числами из интервала [xmin, xmax].
 * ptr_xs - указатель на массив, xmin и xmax - границы интервала,
 * count - количество элементов.
 * Возвращает указатель на заполненный массив.
 */
double *fill_random(double *ptr_xs, double xmin, double xmax, int count) {
    int i;

    for (i = 0; i < count; i++) {
        ptr_xs[i] = xmin + (xmax - xmin) * (double)rand() / RAND_MAX;
    }
    return ptr_xs;
}

/*
 * Строит текстовую матрицу графика функции на отрезке [a, b].
 * ptr_func - указатель на выбранную функцию, a и b - границы графика.
 * Возвращает указатель на динамическую строку с графиком или NULL
 * при ошибке выделения памяти.
 */
char *build_plot(double (*ptr_func)(double), double a, double b) {
    double *ptr_z = NULL;   /* значения функции в точках графика */
    int *ptr_row = NULL;    /* номера строк для точек графика */
    char *ptr_grid = NULL;  /* текстовая матрица графика */
    double x;
    double y_min = 0.0;
    double y_max = 0.0;
    double x_step;
    double y_step;
    int i;
    int j;
    int axis_row;
    int axis_col = -1;
    int pos;
    int row_index;
    int has_odz;

    ptr_z = (double *)malloc(PLOT_COLS * sizeof(double));
    ptr_row = (int *)malloc(PLOT_COLS * sizeof(int));
    ptr_grid = (char *)malloc((PLOT_ROWS * (PLOT_COLS + 1) + 1) * sizeof(char));
    if (ptr_z == NULL || ptr_row == NULL || ptr_grid == NULL) {
        free(ptr_z);
        free(ptr_row);
        free(ptr_grid);
        return NULL;
    }

    has_odz = (ptr_func == calc_y);
    x_step = (b - a) / (PLOT_COLS - 1);
    for (i = 0; i < PLOT_COLS; i++) {
        x = calc_point(a, x_step, i);
        if (i == PLOT_COLS - 1) {
            x = b;
        }
        ptr_row[i] = -1;
        if (has_odz && !is_odz_y(x)) {
            continue;
        }
        ptr_z[i] = ptr_func(x);
        ptr_row[i] = 0;
        if (ptr_z[i] < y_min) {
            y_min = ptr_z[i];
        }
        if (ptr_z[i] > y_max) {
            y_max = ptr_z[i];
        }
    }

    if (y_min == y_max) {
        y_max = y_min + 1.0;
    }
    y_step = (y_max - y_min) / (PLOT_ROWS - 1);
    axis_row = (int)round(y_max / y_step);
    if (axis_row < 0) {
        axis_row = 0;
    }
    if (axis_row >= PLOT_ROWS) {
        axis_row = PLOT_ROWS - 1;
    }
    if (a <= 0.0 && b >= 0.0) {
        axis_col = (int)round(-a / x_step);
        if (axis_col < 0) {
            axis_col = 0;
        }
        if (axis_col >= PLOT_COLS) {
            axis_col = PLOT_COLS - 1;
        }
    }

    for (i = 0; i < PLOT_COLS; i++) {
        if (ptr_row[i] == 0) {
            row_index = (int)round(y_max / y_step - ptr_z[i] / y_step);
            if (row_index < 0) {
                row_index = 0;
            }
            if (row_index >= PLOT_ROWS) {
                row_index = PLOT_ROWS - 1;
            }
            ptr_row[i] = row_index;
        }
    }

    pos = 0;
    for (j = 0; j < PLOT_ROWS; j++) {
        for (i = 0; i < PLOT_COLS; i++) {
            if (ptr_row[i] == j) {
                ptr_grid[pos] = '*';
            } else if (i == axis_col && j == axis_row) {
                ptr_grid[pos] = '+';
            } else if (j == axis_row) {
                ptr_grid[pos] = '-';
            } else if (i == axis_col) {
                ptr_grid[pos] = '|';
            } else {
                ptr_grid[pos] = ' ';
            }
            pos++;
        }
        ptr_grid[pos] = '\n';
        pos++;
    }
    ptr_grid[pos] = '\0';

    free(ptr_z);
    free(ptr_row);
    return ptr_grid;
}

/*
 * Выбирает из массива отрицательные элементы.
 * ptr_values - исходный массив, count - его размер,
 * ptr_negatives - массив для отрицательных элементов.
 * Возвращает количество найденных отрицательных чисел.
 */
int select_negative(const double *ptr_values, int count, double *ptr_negatives) {
    int i;
    int neg_count = 0;

    for (i = 0; i < count; i++) {
        if (ptr_values[i] < 0.0) {
            ptr_negatives[neg_count] = ptr_values[i];
            neg_count++;
        }
    }
    return neg_count;
}

/*
 * Сортирует массив по возрастанию методом Шелла.
 * ptr_values - указатель на динамический массив, count - число элементов.
 * Возвращает указатель на отсортированный массив.
 */
double *shell_sort(double *ptr_values, int count) {
    int i;
    int j;
    int gap;
    double temp;

    for (gap = count / 2; gap > 0; gap /= 2) {
        for (i = gap; i < count; i++) {
            temp = ptr_values[i];
            for (j = i; j >= gap && ptr_values[j - gap] > temp; j -= gap) {
                ptr_values[j] = ptr_values[j - gap];
            }
            ptr_values[j] = temp;
        }
    }
    return ptr_values;
}
