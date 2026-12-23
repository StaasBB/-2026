#include <stdio.h>

#define WIDTH 8
#define HEIGHT 16
#define PIXELS (WIDTH * HEIGHT)
#define LETTERS 5
#define BMP_HEADER 54
#define BMP_ROW 24
#define MAX_SWEEPS 1000

static int load_bmp(const char *name, int image[PIXELS])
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
            image[y * WIDTH + x] = brightness < 128 ? 1 : -1;
        }
    }
    return 1;
}

static void print_grid(const int image[PIXELS])
{
    int y, x;

    puts("+--------+");
    for (y = 0; y < HEIGHT; y++) {
        putchar('|');
        for (x = 0; x < WIDTH; x++) {
            putchar(image[y * WIDTH + x] == 1 ? '#' : '.');
        }
        puts("|");
    }
    puts("+--------+");
}

static void copy_image(int destination[PIXELS], const int source[PIXELS])
{
    int i;
    for (i = 0; i < PIXELS; i++) destination[i] = source[i];
}

static int hamming_distance(const int first[PIXELS], const int second[PIXELS])
{
    int different = 0;
    int i;

    for (i = 0; i < PIXELS; i++) {
        if (first[i] != second[i]) different++;
    }
    return different;
}

static int recall(int state[PIXELS], const int weights[PIXELS][PIXELS])
{
    int sweep;

    for (sweep = 1; sweep <= MAX_SWEEPS; sweep++) {
        int changed = 0;
        int i;

        for (i = 0; i < PIXELS; i++) {
            int sum = 0;
            int j;

            for (j = 0; j < PIXELS; j++) {
                sum += weights[i][j] * state[j];
            }

            if (sum != 0) {
                int next = sum > 0 ? 1 : -1;
                if (next != state[i]) {
                    state[i] = next;
                    changed = 1;
                }
            }
        }

        if (!changed) return sweep;
    }
    return MAX_SWEEPS;
}

int main(void)
{
    const char *letters[LETTERS] = { "К", "Л", "М", "Н", "О" };
    const char *templates[LETTERS] = {
        "data/к0.bmp", "data/л0.bmp", "data/м0.bmp", "data/н0.bmp", "data/о0.bmp"
    };
    const char *file_letters[LETTERS] = {
        "к", "л", "м", "н", "о"
    };
    int patterns[LETTERS][PIXELS];
    int weights[PIXELS][PIXELS] = { 0 };
    int p, i, j;

    for (p = 0; p < LETTERS; p++) {
        if (!load_bmp(templates[p], patterns[p])) return 1;
    }

    for (i = 0; i < PIXELS; i++) {
        for (j = 0; j < PIXELS; j++) {
            if (i != j) {
                for (p = 0; p < LETTERS; p++) {
                    weights[i][j] += patterns[p][i] * patterns[p][j];
                }
            }
        }
    }

    for (p = 0; p < LETTERS; p++) {
        int best_input[PIXELS], best_result[PIXELS];
        int worst_input[PIXELS], worst_result[PIXELS];
        int best_sample = 0, worst_sample = 0;
        int best_difference = PIXELS + 1, worst_difference = -1;
        int sample;

        printf("\nБуква %s: эталон\n", letters[p]);
        print_grid(patterns[p]);

        for (sample = 1; sample < 10; sample++) {
            char name[64];
            int input[PIXELS], original[PIXELS];
            int difference = 0;
            int sweeps;

            snprintf(name, sizeof(name), "data/%s%d.bmp", file_letters[p], sample);
            if (!load_bmp(name, input)) return 1;

            copy_image(original, input);
            sweeps = recall(input, weights);
            difference = hamming_distance(input, patterns[p]);

            printf("%s: %d отличий, %d проходов\n", name, difference, sweeps);
            if (difference < best_difference) {
                best_difference = difference;
                best_sample = sample;
                copy_image(best_input, original);
                copy_image(best_result, input);
            }
            if (difference > worst_difference) {
                worst_difference = difference;
                worst_sample = sample;
                copy_image(worst_input, original);
                copy_image(worst_result, input);
            }
        }

        printf("Лучший: %s%d.bmp, отличие %d пикселей\n",
               file_letters[p], best_sample, best_difference);
        printf("Вход:\n");
        print_grid(best_input);
        printf("После сети:\n");
        print_grid(best_result);

        printf("Худший: %s%d.bmp, отличие %d пикселей\n",
               file_letters[p], worst_sample, worst_difference);
        printf("Вход:\n");
        print_grid(worst_input);
        printf("После сети:\n");
        print_grid(worst_result);
    }

    return 0;
}
