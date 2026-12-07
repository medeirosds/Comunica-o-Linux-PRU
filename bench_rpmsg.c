/* Mede latencia (RTT) e vazao do RPMsg usando o eco da PRU.
 * Uso: ./bench_rpmsg [num_mensagens]     (padrao 10000)
 * Requer o firmware rpmsg_pru carregado. */
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define DEV "/dev/rpmsg_pru30"

static double agora_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}

static int eco(int fd, const char *msg, int tam, char *buf)
{
    if (write(fd, msg, tam) != tam) return -1;
    return read(fd, buf, 512);
}

int main(int argc, char **argv)
{
    int n = (argc > 1) ? atoi(argv[1]) : 10000;
    int tamanhos[] = {16, 64, 128, 256, 496};
    char msg[512], buf[512];
    memset(msg, 'A', sizeof(msg));

    int fd = open(DEV, O_RDWR);
    if (fd < 0) { perror("open " DEV); return 1; }

    /* aquecimento: descarta as primeiras 100 mensagens */
    for (int i = 0; i < 100; i++)
        if (eco(fd, msg, 16, buf) < 0) { perror("aquecimento"); return 1; }

    printf("%-8s %10s %10s %10s %10s %14s %12s\n",
           "bytes", "RTT med", "RTT min", "RTT max", "desv.pad", "tempo tot(ms)", "vazao KB/s");

    for (int k = 0; k < 5; k++) {
        int tam = tamanhos[k];
        double soma = 0, soma2 = 0, mn = 1e12, mx = 0;
        double t_ini = agora_us();

        for (int i = 0; i < n; i++) {
            double t0 = agora_us();
            if (eco(fd, msg, tam, buf) != tam) { fprintf(stderr, "erro/eco incompleto\n"); return 1; }
            double rtt = agora_us() - t0;
            soma += rtt; soma2 += rtt * rtt;
            if (rtt < mn) mn = rtt;
            if (rtt > mx) mx = rtt;
        }

        double total_us = agora_us() - t_ini;
        double med = soma / n;
        double dp = sqrt(soma2 / n - med * med);
        double vazao = ((double)n * tam / 1024.0) / (total_us / 1e6);

        printf("%-8d %10.1f %10.1f %10.1f %10.1f %14.1f %12.1f\n",
               tam, med, mn, mx, dp, total_us / 1000.0, vazao);
    }
    close(fd);
    return 0;
}
