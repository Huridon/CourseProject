#define _CRT_SECURE_NO_DEPRECATE
#include <locale.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define EPS 1e-9
#define FIXED_COUNT 10
#define GRAPH_WIDTH 40

double CalcY(double x, int* bad);
double CalcV(double x, int* bad);
int InSet(double x, double a, double b, double h, int kind);
void ClearInput(void);
int ParseDoubleToken(const char* buf, double* out);
int CountIntervalPoints(double a, double b, double h);
void FillSteps(double* xs, double xmin, double dx, int count);
void FillRandom(double* xs, double xmin, double xmax, int count);
int FillInterval(double* xs, double a, double b, double h, int kind);
void CalcValues(const double* xs, int count, double (*func)(double, int*), double* values, int* badFlags);
int FindRange(const double* values, const int* badFlags, int count, double* lo, double* hi);
int CalcPosition(double val, double lo, double hi, int width);
int SelectNegative(const double* values, int count, double* negatives);
void ShellSort(double* array, int count);

int main(void)
{
    int cmd, mode, kind, bad, count, negCount, i, j, pos, validCount, source, rc;
    char decSep;
    double x, a, b, h, val, xmin, xmax, dx, lo, hi, curX;
    char numBuf[128];
    double* xs = NULL;
    double* values = NULL;
    double* negatives = NULL;
    int* badFlags = NULL;
    double (*func)(double, int*) = NULL;
    char name = 'Y';

    setlocale(LC_ALL, "ru_RU.UTF-8");
    decSep = localeconv()->decimal_point[0];
    if (decSep != '.' && decSep != ',')
    {
        decSep = '.';
    }
    srand((unsigned int)time(NULL));

    printf("============================================================\n");
    printf("   ПРОГРАММА АНАЛИЗА ФУНКЦИЙ Y(x), V(x) И ОБРАБОТКИ МАССИВОВ\n");
    printf("============================================================\n");
    printf("Формулы функций:\n");
    printf("  Y(x) = x^3 + x / sin(x),  ОДЗ: sin(x) != 0\n");
    printf("  V(x) = 0.5 * x^2 - sin(x),   при x < 10\n");
    printf("       = exp(x + 1),           при 10 <= x <= 15\n");
    printf("       = sin(x^2 + 1),         при x > 15\n");
    printf("Примечание: при вводе дробных чисел допустимы '.' и ','\n");
    printf("            (активный разделитель локали: '%c').\n\n", decSep);

    while (1)
    {
        printf("==================== МЕНЮ ====================\n");
        printf("[Вычисление в точке]\n");
        printf("  1. Значение Y(x) = x^3 + x / sin(x) в точке\n");
        printf("  2. Значение кусочной функции V(x) в точке\n");
        printf("[Таблицы и график]\n");
        printf("  3. Таблица значений Y(x)\n");
        printf("  4. Таблица значений V(x)\n");
        printf("  5. График функции (Y(x) или V(x))\n");
        printf("[Наборы точек, промежутки и массивы]\n");
        printf("  6. Значения функции для набора значений x\n");
        printf("  7. Значения функции от xmin с шагом dx (%d точек)\n", FIXED_COUNT);
        printf("  8. Значения функции для N случайных x из (xmin, xmax)\n");
        printf("  9. Индивидуальное задание: отрицательные элементы массива\n");
        printf("[Управление]\n");
        printf(" 10. Выход из программы\n");
        printf("Ваш выбор: ");

        rc = scanf("%d", &cmd);
        if (rc != 1)
        {
            ClearInput();
            printf("Ошибка: некорректный ввод!\n\n");
            continue;
        }

        if (cmd == 10)
        {
            break;
        }

        if (cmd < 1 || cmd > 9)
        {
            printf("Неверный выбор! Попробуйте снова.\n\n");
            continue;
        }

        if (cmd == 9)
        {
            printf("Введите количество элементов массива: ");
            rc = scanf("%d", &count);
            if (rc != 1)
            {
                ClearInput();
                printf("Ошибка: введено не целое число!\n\n");
                continue;
            }
            if (count < 1)
            {
                printf("Ошибка: количество элементов должно быть больше нуля!\n\n");
                continue;
            }

            printf("Способ получения массива (1 - вручную, 2 - случайно): ");
            rc = scanf("%d", &source);
            if (rc != 1)
            {
                ClearInput();
                printf("Ошибка: введено не целое число!\n\n");
                continue;
            }

            values = (double*)malloc((size_t)count * sizeof(double));
            if (values == NULL)
            {
                printf("Ошибка: не удалось выделить память под массив!\n\n");
                continue;
            }

            if (source == 1)
            {
                int inputOk = 1;
                for (i = 0; i < count; i++)
                {
                    printf("x[%d] = ", i + 1);
                    rc = scanf("%127s", numBuf);
                    if (rc != 1 || !ParseDoubleToken(numBuf, &values[i]))
                    {
                        ClearInput();
                        printf("Ошибка: некорректное вещественное число!\n\n");
                        inputOk = 0;
                        break;
                    }
                }
                if (!inputOk)
                {
                    free(values);
                    values = NULL;
                    continue;
                }
            }
            else if (source == 2)
            {
                printf("Введите левую границу (xmin): ");
                rc = scanf("%127s", numBuf);
                if (rc != 1 || !ParseDoubleToken(numBuf, &xmin))
                {
                    ClearInput();
                    printf("Ошибка: некорректное число xmin!\n\n");
                    free(values);
                    values = NULL;
                    continue;
                }

                printf("Введите правую границу (xmax): ");
                rc = scanf("%127s", numBuf);
                if (rc != 1 || !ParseDoubleToken(numBuf, &xmax))
                {
                    ClearInput();
                    printf("Ошибка: некорректное число xmax!\n\n");
                    free(values);
                    values = NULL;
                    continue;
                }

                if (xmin >= xmax)
                {
                    printf("Ошибка: левая граница должна быть меньше правой!\n\n");
                    free(values);
                    values = NULL;
                    continue;
                }
                FillRandom(values, xmin, xmax, count);
            }
            else
            {
                printf("Ошибка: неверный способ получения массива!\n\n");
                free(values);
                values = NULL;
                continue;
            }

            printf("\nИсходный массив (элементов: %d):\n", count);
            for (i = 0; i < count; i++)
            {
                printf("%12.4f", values[i]);
                if ((i + 1) % 5 == 0 || i == count - 1)
                {
                    printf("\n");
                }
            }

            negatives = (double*)malloc((size_t)count * sizeof(double));
            if (negatives == NULL)
            {
                printf("\nОшибка: не удалось выделить память!\n\n");
                free(values);
                values = NULL;
                continue;
            }

            negCount = SelectNegative(values, count, negatives);
            if (negCount == 0)
            {
                printf("\nОтрицательных чисел в массиве нет.\n\n");
            }
            else
            {
                ShellSort(negatives, negCount);
                printf("\nОтрицательные числа по возрастанию (элементов: %d):\n", negCount);
                for (i = 0; i < negCount; i++)
                {
                    printf("%12.4f", negatives[i]);
                    if ((i + 1) % 5 == 0 || i == negCount - 1)
                    {
                        printf("\n");
                    }
                }
                printf("\n");
            }

            free(negatives);
            negatives = NULL;
            free(values);
            values = NULL;
            continue;
        }

        if (cmd <= 2)
        {
            mode = cmd;
        }
        else if (cmd <= 4)
        {
            mode = cmd - 2;
        }
        else
        {
            printf("Выберите функцию (1 - Y(x), 2 - V(x)): ");
            rc = scanf("%d", &mode);
            if (rc != 1)
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }
            if (mode != 1 && mode != 2)
            {
                printf("Неверный выбор функции!\n\n");
                continue;
            }
        }

        if (mode == 1)
        {
            func = CalcY;
            name = 'Y';
        }
        else
        {
            func = CalcV;
            name = 'V';
        }

        if (cmd <= 2)
        {
            printf("Введите x: ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &x))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            val = func(x, &bad);
            if (bad)
            {
                printf("Ошибка: x вне ОДЗ (sin(x) = 0)\n\n");
            }
            else
            {
                printf("%c(%.6f) = %.10f\n\n", name, x, val);
            }
            continue;
        }

        if (cmd == 3 || cmd == 4)
        {
            printf("Введите левую границу (a): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &a))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            printf("Введите правую границу (b): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &b))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            printf("Введите шаг (h > 0): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &h))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            printf("Тип промежутка: 1 - (a,b), 2 - [a,b), 3 - (a,b], 4 - [a,b]: ");
            rc = scanf("%d", &kind);
            if (rc != 1)
            {
                ClearInput();
                printf("Ошибка: введено не целое число!\n\n");
                continue;
            }

            if (h <= 0.0)
            {
                printf("Ошибка: шаг должен быть строго больше нуля!\n\n");
                continue;
            }
            if (a >= b)
            {
                printf("Ошибка: левая граница должна быть меньше правой!\n\n");
                continue;
            }
            if (kind < 1 || kind > 4)
            {
                printf("Ошибка: неверный тип промежутка!\n\n");
                continue;
            }

            count = CountIntervalPoints(a, b, h);
            printf("\n---------------------------------------\n");
            printf("    ТАБЛИЦА ЗНАЧЕНИЙ ФУНКЦИИ %c(x)\n", name);
            printf("---------------------------------------\n");
            printf("      X       |         %c(X)\n", name);
            printf("---------------------------------------\n");

            validCount = 0;
            for (i = 0; i < count; i++)
            {
                curX = a + i * h;
                if (InSet(curX, a, b, h, kind))
                {
                    val = func(curX, &bad);
                    validCount++;
                    if (bad)
                    {
                        printf(" %12.4f | точка вне ОДЗ (sin x = 0)\n", curX);
                    }
                    else
                    {
                        printf(" %12.4f | %20.10f\n", curX, val);
                    }
                }
            }
            if (validCount == 0)
            {
                printf(" В заданном промежутке нет точек.\n");
            }
            printf("---------------------------------------\n\n");
            continue;
        }

        if (cmd == 6)
        {
            int inputOk = 1;
            printf("Введите количество значений x: ");
            rc = scanf("%d", &count);
            if (rc != 1)
            {
                ClearInput();
                printf("Ошибка: введено не целое число!\n\n");
                continue;
            }
            if (count < 1)
            {
                printf("Ошибка: количество значений должно быть больше нуля!\n\n");
                continue;
            }

            xs = (double*)malloc((size_t)count * sizeof(double));
            if (xs == NULL)
            {
                printf("Ошибка: не удалось выделить память!\n\n");
                continue;
            }
            for (i = 0; i < count; i++)
            {
                printf("x[%d] = ", i + 1);
                rc = scanf("%127s", numBuf);
                if (rc != 1 || !ParseDoubleToken(numBuf, &xs[i]))
                {
                    ClearInput();
                    printf("Ошибка: некорректное вещественное число!\n\n");
                    inputOk = 0;
                    break;
                }
            }
            if (!inputOk)
            {
                free(xs);
                xs = NULL;
                continue;
            }
        }
        else if (cmd == 7)
        {
            printf("Введите начальное значение (xmin): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &xmin))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            printf("Введите шаг (dx > 0): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &dx))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            if (dx <= 0.0)
            {
                printf("Ошибка: шаг должен быть строго больше нуля!\n\n");
                continue;
            }

            count = FIXED_COUNT;
            xs = (double*)malloc((size_t)count * sizeof(double));
            if (xs == NULL)
            {
                printf("Ошибка: не удалось выделить память!\n\n");
                continue;
            }
            FillSteps(xs, xmin, dx, count);
        }
        else if (cmd == 8)
        {
            printf("Введите количество значений (N): ");
            rc = scanf("%d", &count);
            if (rc != 1)
            {
                ClearInput();
                printf("Ошибка: введено не целое число!\n\n");
                continue;
            }

            printf("Введите левую границу (xmin): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &xmin))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            printf("Введите правую границу (xmax): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &xmax))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            if (count < 1)
            {
                printf("Ошибка: количество значений должно быть больше нуля!\n\n");
                continue;
            }
            if (xmin >= xmax)
            {
                printf("Ошибка: левая граница должна быть меньше правой!\n\n");
                continue;
            }

            xs = (double*)malloc((size_t)count * sizeof(double));
            if (xs == NULL)
            {
                printf("Ошибка: не удалось выделить память!\n\n");
                continue;
            }
            FillRandom(xs, xmin, xmax, count);
        }
        else
        {
            int rawCount;
            double* rawXs;

            printf("Введите левую границу (a): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &a))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            printf("Введите правую границу (b): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &b))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            printf("Введите шаг (h > 0): ");
            rc = scanf("%127s", numBuf);
            if (rc != 1 || !ParseDoubleToken(numBuf, &h))
            {
                ClearInput();
                printf("Ошибка: введено не число!\n\n");
                continue;
            }

            printf("Тип промежутка: 1 - (a,b), 2 - [a,b), 3 - (a,b], 4 - [a,b]: ");
            rc = scanf("%d", &kind);
            if (rc != 1)
            {
                ClearInput();
                printf("Ошибка: введено не целое число!\n\n");
                continue;
            }

            if (h <= 0.0)
            {
                printf("Ошибка: шаг должен быть строго больше нуля!\n\n");
                continue;
            }
            if (a >= b)
            {
                printf("Ошибка: левая граница должна быть меньше правой!\n\n");
                continue;
            }
            if (kind < 1 || kind > 4)
            {
                printf("Ошибка: неверный тип промежутка!\n\n");
                continue;
            }

            rawCount = CountIntervalPoints(a, b, h);
            rawXs = (double*)malloc((size_t)rawCount * sizeof(double));
            if (rawXs == NULL)
            {
                printf("Ошибка: не удалось выделить память!\n\n");
                continue;
            }
            count = FillInterval(rawXs, a, b, h, kind);
            if (count == 0)
            {
                printf("Ошибка: в заданном промежутке нет ни одной точки!\n\n");
                free(rawXs);
                continue;
            }
            xs = (double*)malloc((size_t)count * sizeof(double));
            if (xs == NULL)
            {
                printf("Ошибка: не удалось выделить память!\n\n");
                free(rawXs);
                continue;
            }
            memcpy(xs, rawXs, (size_t)count * sizeof(double));
            free(rawXs);
        }

        values = (double*)malloc((size_t)count * sizeof(double));
        badFlags = (int*)malloc((size_t)count * sizeof(int));
        if (values == NULL || badFlags == NULL)
        {
            printf("Ошибка: не удалось выделить память для расчётов!\n\n");
            free(xs);
            free(values);
            free(badFlags);
            xs = NULL;
            values = NULL;
            badFlags = NULL;
            continue;
        }

        CalcValues(xs, count, func, values, badFlags);

        if (cmd == 5)
        {
            printf("\n--- ГРАФИК ФУНКЦИИ ---\n\n");
            validCount = FindRange(values, badFlags, count, &lo, &hi);
            if (validCount == 0)
            {
                printf("Невозможно построить график (нет корректных значений ОДЗ).\n\n");
            }
            else
            {
                printf("Ось значений %c(x) направлена вправо: от %.4f до %.4f\n", name, lo, hi);
                printf("%8s | %-*.4f%*.4f\n", "x", GRAPH_WIDTH / 2, lo, GRAPH_WIDTH - GRAPH_WIDTH / 2, hi);
                printf("%8s | ", "");
                for (j = 0; j < GRAPH_WIDTH; j++)
                {
                    printf("-");
                }
                printf("> %c(x)\n", name);

                for (i = 0; i < count; i++)
                {
                    printf("%8.3f | ", xs[i]);
                    if (badFlags[i])
                    {
                        printf("Вне ОДЗ\n");
                    }
                    else
                    {
                        pos = CalcPosition(values[i], lo, hi, GRAPH_WIDTH);
                        for (j = 0; j < pos; j++)
                        {
                            printf(" ");
                        }
                        printf("*\n");
                    }
                }
                printf("\n");
            }
        }
        else
        {
            printf("\n---------------------------------------\n");
            printf("    ТАБЛИЦА ЗНАЧЕНИЙ ФУНКЦИИ %c(x)\n", name);
            printf("---------------------------------------\n");
            printf("      X       |         %c(X)\n", name);
            printf("---------------------------------------\n");
            for (i = 0; i < count; i++)
            {
                if (badFlags[i])
                {
                    printf(" %12.4f | точка вне ОДЗ (sin x = 0)\n", xs[i]);
                }
                else
                {
                    printf(" %12.4f | %20.10f\n", xs[i], values[i]);
                }
            }
            printf("---------------------------------------\n\n");
        }

        free(xs);
        free(values);
        free(badFlags);
        xs = NULL;
        values = NULL;
        badFlags = NULL;
    }

    printf("\nПрограмма завершена.\n");
    return 0;
}

double CalcY(double x, int* bad)
{
    double s = sin(x);

    *bad = 0;
    if (fabs(s) < EPS)
    {
        *bad = 1;
        return 0.0;
    }
    return pow(x, 3.0) + x / s;
}

double CalcV(double x, int* bad)
{
    *bad = 0;
    if (x < 10.0 - EPS)
    {
        return 0.5 * pow(x, 2.0) - sin(x);
    }
    else if (x <= 15.0 + EPS)
    {
        return exp(x + 1.0);
    }
    else
    {
        return sin(pow(x, 2.0) + 1.0);
    }
}

int InSet(double x, double a, double b, double h, int kind)
{
    double scale = fmax(1.0, fmax(fabs(x), fmax(fabs(a), fabs(b))));
    double tol = EPS * scale;
    int atLeft = fabs(x - a) <= tol;
    int atRight = fabs(x - b) <= tol;

    (void)h;
    if (x < a - tol || x > b + tol)
    {
        return 0;
    }
    if (atLeft && (kind == 1 || kind == 3))
    {
        return 0;
    }
    if (atRight && (kind == 1 || kind == 2))
    {
        return 0;
    }
    return 1;
}

void ClearInput(void)
{
    int ch = getchar();
    while (ch != '\n' && ch != EOF)
    {
        ch = getchar();
    }
}

int ParseDoubleToken(const char* buf, double* out)
{
    char normalized[128];
    char* endPtr = NULL;
    char decSep = localeconv()->decimal_point[0];
    size_t i, len;

    if (decSep != '.' && decSep != ',')
    {
        decSep = '.';
    }

    len = strlen(buf);
    if (len == 0 || len >= sizeof(normalized))
    {
        return 0;
    }

    for (i = 0; i < len; i++)
    {
        char c = buf[i];
        if (c == '.' || c == ',')
        {
            normalized[i] = decSep;
        }
        else
        {
            normalized[i] = c;
        }
    }
    normalized[len] = '\0';

    *out = strtod(normalized, &endPtr);
    if (endPtr == normalized || *endPtr != '\0')
    {
        return 0;
    }
    return 1;
}

int CountIntervalPoints(double a, double b, double h)
{
    return (int)round((b - a) / h) + 1;
}

void FillSteps(double* xs, double xmin, double dx, int count)
{
    int i;
    for (i = 0; i < count; i++)
    {
        xs[i] = xmin + i * dx;
    }
}

void FillRandom(double* xs, double xmin, double xmax, int count)
{
    int i;
    for (i = 0; i < count; i++)
    {
        xs[i] = xmin + ((double)rand() + 1.0) / ((double)RAND_MAX + 2.0) * (xmax - xmin);
    }
}

int FillInterval(double* xs, double a, double b, double h, int kind)
{
    int i;
    int n = CountIntervalPoints(a, b, h);
    int outCount = 0;

    for (i = 0; i < n; i++)
    {
        double curX = a + i * h;
        if (InSet(curX, a, b, h, kind))
        {
            xs[outCount] = curX;
            outCount++;
        }
    }
    return outCount;
}

void CalcValues(const double* xs, int count, double (*func)(double, int*), double* values, int* badFlags)
{
    int i;
    for (i = 0; i < count; i++)
    {
        values[i] = func(xs[i], &badFlags[i]);
    }
}

int FindRange(const double* values, const int* badFlags, int count, double* lo, double* hi)
{
    int i;
    int validCount = 0;

    *lo = 0.0;
    *hi = 0.0;
    for (i = 0; i < count; i++)
    {
        if (badFlags[i])
        {
            continue;
        }
        if (validCount == 0)
        {
            *lo = values[i];
            *hi = values[i];
        }
        else
        {
            if (values[i] < *lo)
            {
                *lo = values[i];
            }
            if (values[i] > *hi)
            {
                *hi = values[i];
            }
        }
        validCount++;
    }
    return validCount;
}

int CalcPosition(double val, double lo, double hi, int width)
{
    double span = hi - lo;
    int pos;

    if (span < EPS)
    {
        return 0;
    }
    pos = (int)((val - lo) / span * (width - 1) + 0.5);
    if (pos < 0)
    {
        pos = 0;
    }
    if (pos > width - 1)
    {
        pos = width - 1;
    }
    return pos;
}

int SelectNegative(const double* values, int count, double* negatives)
{
    int i;
    int negCount = 0;

    for (i = 0; i < count; i++)
    {
        if (values[i] < 0.0)
        {
            negatives[negCount] = values[i];
            negCount++;
        }
    }
    return negCount;
}

void ShellSort(double* array, int count)
{
    int i, j, gap;
    double temp;

    for (gap = count / 2; gap > 0; gap /= 2)
    {
        for (i = gap; i < count; i++)
        {
            temp = array[i];
            j = i;
            while (j >= gap && array[j - gap] > temp)
            {
                array[j] = array[j - gap];
                j -= gap;
            }
            array[j] = temp;
        }
    }
}
