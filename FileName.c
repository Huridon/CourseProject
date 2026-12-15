#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <locale.h>

double CalcY(double x);
double CalcV(double x);
int odz_y(double x);
double point(double a, double h, int i);
int FillInterval(double xs[], double a, double b, double h, int kind);
int FillSteps(double xs[], double xmin, double dx, int count);
int FillRandom(double xs[], double xmin, double xmax, int count);
void tabl_func(double f(double), double xs[], int count);
int plot(double f(double), double a, double b);
int SelectNegative(double values[], int count, double negatives[]);
void ShellSort(double negatives[], int count);

int main() {
	double (*func)(double) = NULL;
	double *xs = NULL, *values = NULL, *negatives = NULL;
	double a = 0, b = 0, h = 0, x = 0;
	int cmd, mode, submode, kind, count, source, i, negCount;
	char name = 'Y';

	if (setlocale(LC_ALL, "ru_RU.UTF-8") == NULL)
		setlocale(LC_ALL, "Russian");
	srand((unsigned)time(NULL));

	xs = (double *)malloc(1000 * sizeof(double));
	if (xs == NULL) {
		printf("Ошибка выделения памяти.\n");
		return 1;
	}

	printf("============================================================\n");
	printf("   ПРОГРАММА АНАЛИЗА ФУНКЦИЙ Y(x), V(x) И ОБРАБОТКИ МАССИВОВ\n");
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

		if (cmd == 0) break;
		if (cmd < 1 || cmd > 3) {
			printf("Неверный выбор. Попробуйте снова.\n");
			continue;
		}

		if (cmd == 3) {
			printf("Введите количество элементов массива (от 1 до 1000): ");
			scanf("%d", &count);
			if (count < 1 || count > 1000) {
				printf("Ошибка: количество должно быть от 1 до 1000.\n");
				continue;
			}
			values = (double *)malloc(count * sizeof(double));
			if (values == NULL) {
				printf("Ошибка выделения памяти.\n");
				continue;
			}
			printf("Способ получения массива (1 - вручную, 2 - случайно): ");
			scanf("%d", &source);
			if (source == 1) {
				printf("Введите элементы массива:\n");
				for (i = 0; i < count; i++) {
					printf("Элемент [%d] = ", i + 1);
					scanf("%lf", &values[i]);
				}
			}
			else if (source == 2) {
				printf("Введите левую и правую границы (a и b): ");
				scanf("%lf%lf", &a, &b);
				if (FillRandom(values, a, b, count) == 0) {
					printf("Ошибка: левая граница должна быть меньше правой.\n");
					free(values);
					values = NULL;
					continue;
				}
			}
			else {
				printf("Ошибка: выберите способ 1 или 2.\n");
				free(values);
				values = NULL;
				continue;
			}

			printf("\nИсходный массив:\n");
			for (i = 0; i < count; i++) {
				printf("%14.6f", values[i]);
				if ((i + 1) % 5 == 0 || i == count - 1) printf("\n");
			}

			printf("\n1. Оставить массив без изменений\n");
			printf("2. Выделить отрицательные и отсортировать\n");
			printf("0. Назад\n");
			printf("Ваш выбор: ");
			mode = 0;
			scanf("%d", &mode);

			if (mode == 2) {
				negatives = (double *)malloc(count * sizeof(double));
				if (negatives == NULL) {
					printf("Ошибка выделения памяти.\n");
					free(values);
					values = NULL;
					continue;
				}
				negCount = SelectNegative(values, count, negatives);
				if (negCount == 0) {
					printf("Отрицательных чисел в массиве нет.\n");
				}
				else {
					ShellSort(negatives, negCount);
					printf("Отрицательные числа по возрастанию:\n");
					for (i = 0; i < negCount; i++) {
						printf("%14.6f", negatives[i]);
						if ((i + 1) % 5 == 0 || i == negCount - 1) printf("\n");
					}
				}
				free(negatives);
				negatives = NULL;
			}
			else if (mode == 1) {
				printf("Массив оставлен без изменений.\n");
			}
			free(values);
			values = NULL;
			continue;
		}

		if (cmd == 1) {
			func = CalcY;
			name = 'Y';
		}
		else {
			func = CalcV;
			name = 'V';
		}
		printf("\n1. Значение %c(x) в точке\n", name);
		printf("2. Таблица значений %c(x)\n", name);
		printf("3. График %c(x)\n", name);
		printf("4. Набор аргументов\n");
		printf("0. Назад\n");
		printf("Режим: ");
		mode = 0;
		scanf("%d", &mode);

		count = 0;
		switch (mode) {
		case 1:
			printf("Введите x: ");
			scanf("%lf", &x);
			xs[0] = x;
			count = 1;
			break;
		case 2:
			a = 0; b = 0; h = 0; kind = 0;
			printf("Введите левую границу (a) и правую границу (b): ");
			scanf("%lf%lf", &a, &b);
			printf("Введите шаг (h > 0): ");
			scanf("%lf", &h);
			printf("Тип промежутка (1 - (a,b), 2 - [a,b), 3 - (a,b], 4 - [a,b]): ");
			scanf("%d", &kind);
			count = FillInterval(xs, a, b, h, kind);
			break;
		case 3:
			a = 0; b = 0;
			printf("Границы графика a и b: ");
			scanf("%lf%lf", &a, &b);
			printf("\nГРАФИК ФУНКЦИИ %c(x)\n", name);
			count = plot(func, a, b);
			printf("Точек на графике: %d\n", count);
			continue;
		case 4:
			submode = 0;
			a = 0; b = 0; h = 0; count = 0;
			printf("1. Ввести значения вручную\n");
			printf("2. Десять точек с шагом dx\n");
			printf("3. Случайные значения из интервала\n");
			printf("0. Назад\n");
			printf("Способ: ");
			scanf("%d", &submode);
			if (submode == 2) {
				printf("Начальный x (xmin) и шаг (dx > 0): ");
				scanf("%lf%lf", &a, &h);
				count = FillSteps(xs, a, h, 10);
				if (count == 0) printf("Ошибка: шаг должен быть больше нуля.\n");
			}
			else if (submode == 1) {
				printf("Количество от 1 до 1000: ");
				scanf("%d", &count);
				if (count >= 1 && count <= 1000) {
					printf("Введите аргументы: ");
					for (i = 0; i < count; i++)
						scanf("%lf", &xs[i]);
				}
				else {
					count = 0;
				}
			}
			else if (submode == 3) {
				printf("Количество от 1 до 1000: ");
				scanf("%d", &count);
				if (count >= 1 && count <= 1000) {
					printf("Границы a и b (a < b): ");
					scanf("%lf%lf", &a, &b);
					count = FillRandom(xs, a, b, count);
					if (count == 0) printf("Ошибка: левая граница должна быть меньше правой.\n");
				}
				else {
					count = 0;
				}
			}
			break;
		default:
			continue;
		}
		if (count == 0) continue;
		tabl_func(func, xs, count);
	}
	free(xs);
	printf("\nПрограмма завершена.\n");
	return 0;
}

double CalcY(double x) { return x * x * x + x / sin(x); }

double CalcV(double x) {
	if (x < 10.0) return 0.5 * x * x - sin(x);
	else if (x <= 15.0) return exp(x + 1.0);
	else return sin(x * x + 1.0);
}

int odz_y(double x) { return fabs(sin(x)) > 1e-14; }

double point(double a, double h, int i) {
	double x = a + i * h;
	if (i > 0 && a != 10 && fabs(x - 10) < 1e-12) return 10;
	if (i > 0 && a != 15 && fabs(x - 15) < 1e-12) return 15;
	return x;
}

int FillInterval(double xs[], double a, double b, double h, int kind) {
	double steps;
	int i, count = 0;
	if (h <= 0 || a > b || kind < 1 || kind > 4) return 0;
	steps = (b - a) / h;
	if (fabs(steps - round(steps)) <= 1e-15 * steps) steps = round(steps);
	i = (kind == 1 || kind == 3);
	for (; i <= steps; i++) {
		if (i == steps && (kind == 1 || kind == 2)) break;
		if (count == 1000) return 0;
		if (i == steps) xs[count] = b;
		else xs[count] = point(a, h, i);
		count++;
	}
	return count;
}

int FillSteps(double xs[], double xmin, double dx, int count) {
	int i;
	if (dx <= 0) return 0;
	for (i = 0; i < count; i++)
		xs[i] = point(xmin, dx, i);
	return count;
}

int FillRandom(double xs[], double xmin, double xmax, int count) {
	int i;
	if (xmin >= xmax) return 0;
	for (i = 0; i < count; i++)
		xs[i] = xmin + (xmax - xmin) * (rand() % 10001) / 10000.0;
	return count;
}

void tabl_func(double f(double), double xs[], int count) {
	int i, has_sin;
	double value;
	char name;
	has_sin = (f == CalcY);
	name = has_sin ? 'Y' : 'V';
	printf("\n-----------------------------------------------\n");
	printf("             ТАБЛИЦА ЗНАЧЕНИЙ %c(x)\n", name);
	printf("-----------------------------------------------\n");
	printf("             X |                %c(X)\n", name);
	printf("-----------------------------------------------\n");
	for (i = 0; i < count; i++) {
		printf("%16.10f | ", xs[i]);
		if (has_sin && !odz_y(xs[i])) printf("значение вне ОДЗ\n");
		else {
			value = f(xs[i]);
			printf("%20.10f\n", value);
		}
	}
	printf("-----------------------------------------------\n");
}

int plot(double f(double), double a, double b) {
	double x, z[60], low = 0, high = 0, hx, hy;
	int i, j, row[60], ox, oy = -1, count = 0, has_sin;
	if (a >= b) return 0;
	has_sin = (f == CalcY);
	hx = b / 59 - a / 59;
	for (i = 0; i < 60; i++) {
		x = point(a, hx, i);
		if (i == 59) x = b;
		row[i] = -1;
		if (has_sin && !odz_y(x)) continue;
		z[i] = f(x);
		count++;
		row[i] = 0;
		if (z[i] < low) low = z[i];
		if (z[i] > high) high = z[i];
	}
	if (low == high) high = 1;
	hy = high / 39 - low / 39;
	if (hx == 0 || hy == 0) return 0;
	ox = (int)round(high / hy);
	if (a <= 0 && b >= 0) oy = (int)round(-a / hx);
	for (i = 0; i < 60; i++)
		if (row[i] == 0) row[i] = (int)round(high / hy - z[i] / hy);
	printf("\n");
	for (j = 0; j < 40; j++) {
		for (i = 0; i < 60; i++) {
			if (row[i] == j) putchar('*');
			else if (i == oy && j == ox) putchar('+');
			else if (j == ox) putchar('-');
			else if (i == oy) putchar('|');
			else putchar(' ');
		}
		putchar('\n');
	}
	return count;
}

int SelectNegative(double values[], int count, double negatives[]) {
	int i, negCount = 0;
	for (i = 0; i < count; i++) {
		if (values[i] < 0) {
			negatives[negCount] = values[i];
			negCount++;
		}
	}
	return negCount;
}

void ShellSort(double negatives[], int count) {
	int i, j, gap;
	double temp;
	for (gap = count / 2; gap > 0; gap /= 2) {
		for (i = gap; i < count; i++) {
			temp = negatives[i];
			for (j = i; j >= gap && negatives[j - gap] > temp; j -= gap)
				negatives[j] = negatives[j - gap];
			negatives[j] = temp;
		}
	}
}
