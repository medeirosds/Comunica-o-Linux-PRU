CFLAGS = -O2 -Wall
all: remetente bench_rpmsg jitter_linux
remetente: remetente.c
	$(CC) $(CFLAGS) -o $@ $<
bench_rpmsg: bench_rpmsg.c
	$(CC) $(CFLAGS) -o $@ $< -lm
jitter_linux: jitter_linux.c
	$(CC) $(CFLAGS) -o $@ $< -lm
clean:
	rm -f remetente bench_rpmsg jitter_linux
