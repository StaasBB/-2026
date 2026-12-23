#include <stdio.h>

#define WIDTH 8
#define HEIGHT 16
#define PIXELS (WIDTH * HEIGHT)
#define DIGITS 10
#define MAX_EPOCHS 100
#define BMP_HEADER 54
#define BMP_ROW 24

/* Reads our 24-bit, 8x16 BMP files. */
static int load_bmp(const char *name, double input[PIXELS])
{
    unsigned char bmp[BMP_HEADER + HEIGHT * BMP_ROW];
    FILE *file = fopen(name, "rb");
    int y, x;

    if (file == NULL) {
        printf("Не удалось открыть %s\n", name);
        return 0;
    }
    fread(bmp, 1, sizeof(bmp), file);
    fclose(file);

    for (y = 0; y < HEIGHT; y++) {
        for (x = 0; x < WIDTH; x++) {
            int p = BMP_HEADER + (HEIGHT - 1 - y) * BMP_ROW + x * 3;
            int brightness = (bmp[p] + bmp[p + 1] + bmp[p + 2]) / 3;
            input[y * WIDTH + x] = brightness < 128 ? 1.0 : 0.0;
        }
    }
    return 1;
}

static int predict(const double input[PIXELS], const double weights[PIXELS], double bias)
{
    double sum = bias;
    int i;

    for (i = 0; i < PIXELS; i++) sum += input[i] * weights[i];
    return sum >= 0.0 ? 1 : 0;
}

int main(void)
{
    double input[DIGITS][PIXELS];
    double weights[PIXELS] = { 0 };
    double bias = 0.0;
    const double rate = 1.0;
    int digit, epoch;
    int converged = 0;

    for (digit = 0; digit < DIGITS; digit++) {
        char name[32];
        snprintf(name, sizeof(name), "data/%d.bmp", digit);
        if (!load_bmp(name, input[digit])) return 1;
    }

    printf("Выходы указаны для цифр 0..9. Ожидается: 1 0 1 0 1 0 1 0 1 0\n");
    for (epoch = 1; epoch <= MAX_EPOCHS; epoch++) {
        int errors = 0;

        for (digit = 0; digit < DIGITS; digit++) {
            int target = digit % 2 == 0 ? 1 : 0;
            int delta = target - predict(input[digit], weights, bias);
            int i;

            for (i = 0; i < PIXELS; i++) {
                weights[i] += rate * delta * input[digit][i];
            }
            bias += rate * delta;
        }

        printf("Эпоха %d | выходы:", epoch);
        for (digit = 0; digit < DIGITS; digit++) {
            int target = digit % 2 == 0 ? 1 : 0;
            int output = predict(input[digit], weights, bias);
            printf(" %d", output);
            if (output != target) errors++;
        }
        printf(" | ошибок: %d\n", errors);

        if (errors == 0) {
            printf("Обучение завершено за %d эпох. Верно распознано: 10 из 10.\n", epoch);
            converged = 1;
            break;
        }
    }

    if (!converged) printf("Обучение не сошлось за %d эпох.\n", MAX_EPOCHS);

    printf("Смещение: %.2f\nВеса (16 строк по 8):\n", bias);
    for (digit = 0; digit < PIXELS; digit++) {
        printf("%7.2f", weights[digit]);
        if ((digit + 1) % WIDTH == 0) printf("\n");
    }

    return 0;
}
