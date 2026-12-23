#include <stdio.h>
#include <math.h>

#define WIDTH 8
#define HEIGHT 16
#define PIXELS (WIDTH * HEIGHT)
#define DIGITS 10
#define SAMPLES 100
#define MAX_EPOCHS 1000
#define BMP_HEADER 54
#define BMP_ROW 24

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

static double sigmoid(double sum)
{
    return 1.0 / (1.0 + exp(-sum));
}

static void calculate_outputs(const double input[PIXELS],
                              const double weights[DIGITS][PIXELS],
                              const double bias[DIGITS],
                              double output[DIGITS])
{
    int digit, pixel;

    for (digit = 0; digit < DIGITS; digit++) {
        double sum = bias[digit];
        for (pixel = 0; pixel < PIXELS; pixel++) {
            sum += input[pixel] * weights[digit][pixel];
        }
        output[digit] = sigmoid(sum);
    }
}

static int choose_digit(const double output[DIGITS])
{
    int best = 0;
    int digit;

    for (digit = 1; digit < DIGITS; digit++) {
        if (output[digit] > output[best]) best = digit;
    }
    return best;
}

int main(void)
{
    double input[SAMPLES][PIXELS];
    double weights[DIGITS][PIXELS] = { 0 };
    double bias[DIGITS] = { 0 };
    const double rate = 0.01;
    int sample, epoch;

    for (sample = 0; sample < SAMPLES; sample++) {
        char name[32];
        snprintf(name, sizeof(name), "data/%02d.bmp", sample);
        if (!load_bmp(name, input[sample])) return 1;
    }

    for (epoch = 1; epoch <= MAX_EPOCHS; epoch++) {
        double output[DIGITS];
        int correct = 0;

        for (sample = 0; sample < SAMPLES; sample++) {
            int target_digit = sample / 10;
            int digit, pixel;

            calculate_outputs(input[sample], weights, bias, output);
            for (digit = 0; digit < DIGITS; digit++) {
                double target = digit == target_digit ? 1.0 : 0.0;
                double delta = target - output[digit];

                for (pixel = 0; pixel < PIXELS; pixel++) {
                    weights[digit][pixel] += rate * delta * input[sample][pixel];
                }
                bias[digit] += rate * delta;
            }
        }

        for (sample = 0; sample < SAMPLES; sample++) {
            calculate_outputs(input[sample], weights, bias, output);
            if (choose_digit(output) == sample / 10) correct++;
        }

        printf("Эпоха %d | верно: %d из %d\n", epoch, correct, SAMPLES);
        if (correct == SAMPLES) break;
    }

    printf("\nИтоговая классификация:\n");
    {
        double output[DIGITS];
        int correct = 0;

        for (sample = 0; sample < SAMPLES; sample++) {
            calculate_outputs(input[sample], weights, bias, output);
            int prediction = choose_digit(output);
            printf("%02d: ожидалось %d, получено %d\n",
                   sample, sample / 10, prediction);
            if (prediction == sample / 10) correct++;
        }
        printf("Верно распознано: %d из %d\n", correct, SAMPLES);
    }

    return 0;
}
