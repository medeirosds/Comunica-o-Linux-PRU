/* Gera onda quadrada de 1 kHz em espaco de usuario no Linux (pino P9_12 = GPIO1_28)
 * para comparar com o sinal da PRU. Precisa de root (usa /dev/mem).
 * Tambem mede o periodo por software (tempo entre transicoes de subida).
 * Uso: sudo ./jitter_linux [num_periodos]    (padrao 10000) */
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#define GPIO1_BASE   0x4804C000u
#define GPIO_OE      0x134
#define GPIO_CLEAR   0x190
#define GPIO_SET     0x194
#define PINO         (1u << 28)          /* GPIO1_28 = P9_12 */
#define MEIO_PERIODO_NS 500000L          /* 500 us -> 1 kHz */

int main(int argc, char **argv)
{
    int n = (argc > 1) ? atoi(argv[1]) : 10000;

    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd < 0) { perror("open /dev/mem (use sudo)"); return 1; }
    volatile uint8_t *g = mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, GPIO1_BASE);
    if (g == MAP_FAILED) { perror("mmap"); return 1; }

    *(volatile uint32_t *)(g + GPIO_OE) &= ~PINO;          /* pino como saida */

    double *subidas = malloc(sizeof(double) * n);
    struct timespec prox, t;
    clock_gettime(CLOCK_MONOTONIC, &prox);

    for (int i = 0; i < n; i++) {
        /* nivel alto */
        prox.tv_nsec += MEIO_PERIODO_NS;
        if (prox.tv_nsec >= 1000000000L) { prox.tv_nsec -= 1000000000L; prox.tv_sec++; }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &prox, NULL);
        *(volatile uint32_t *)(g + GPIO_SET) = PINO;
        clock_gettime(CLOCK_MONOTONIC, &t);
        subidas[i] = t.tv_sec * 1e6 + t.tv_nsec / 1e3;

        /* nivel baixo */
        prox.tv_nsec += MEIO_PERIODO_NS;
        if (prox.tv_nsec >= 1000000000L) { prox.tv_nsec -= 1000000000L; prox.tv_sec++; }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &prox, NULL);
        *(volatile uint32_t *)(g + GPIO_CLEAR) = PINO;
    }

    double soma = 0, soma2 = 0, mn = 1e12, mx = 0;
    for (int i = 1; i < n; i++) {
        double p = subidas[i] - subidas[i - 1];
        soma += p; soma2 += p * p;
        if (p < mn) mn = p;
        if (p > mx) mx = p;
    }
    int m = n - 1;
    double med = soma / m;
    printf("periodos medidos: %d\n", m);
    printf("periodo medio    : %.2f us\n", med);
    printf("erro             : %.2f us\n", med - 1000.0);
    printf("desvio padrao    : %.2f us\n", sqrt(soma2 / m - med * med));
    printf("jitter pico-pico : %.2f us\n", mx - mn);

    free(subidas);
    munmap((void *)g, 0x1000);
    close(fd);
    return 0;
}
