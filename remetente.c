/* Aplicativo Linux (remetente): envia um comando para a PRU e imprime a resposta.
 * Uso: ./remetente ligar | ./remetente desligar | ./remetente "qualquer texto" */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define DEV "/dev/rpmsg_pru30"

int main(int argc, char **argv)
{
    char buf[512];

    if (argc < 2) {
        fprintf(stderr, "Uso: %s <comando>\n", argv[0]);
        return 1;
    }

    int fd = open(DEV, O_RDWR);
    if (fd < 0) { perror("open " DEV); return 1; }

    /* o primeiro write() informa o endereco do Linux para a PRU */
    if (write(fd, argv[1], strlen(argv[1])) < 0) { perror("write"); return 1; }

    int n = read(fd, buf, sizeof(buf) - 1);   /* bloqueia ate a PRU responder */
    if (n < 0) { perror("read"); return 1; }
    buf[n] = '\0';
    printf("PRU: %s\n", buf);

    close(fd);
    return 0;
}
