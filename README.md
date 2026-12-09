# Comunicação Linux ↔ PRU na BeagleBone Black (remoteproc/RPMsg)

Artigo (SBC) e códigos do trabalho. O artigo está em `docs/`.

## Estrutura
- `pru/` – firmwares da PRU0 (C, compilados com `clpru`)
  - `led_piscando.c` – entrega parcial (LED piscando)
  - `rpmsg_pru.c` + `resource_table_0.h` – entrega final (RPMsg bidirecional)
  - `sinal_1khz.c` – onda de 1 kHz para o teste de jitter
- `linux/` – programas em espaço de usuário (ARM)
  - `remetente.c` – envia comando e lê resposta
  - `bench_rpmsg.c` – latência (RTT) e vazão do RPMsg
  - `jitter_linux.c` – onda de 1 kHz gerada pelo Linux (comparação)
- `scripts/` – carregar firmware, gerar carga de CPU, analisar medições

## Preparação (uma vez, na BeagleBone)
```bash
sudo apt install ti-pru-cgt-v2.3 ti-pru-software-support-package   # ou instale o pacote da TI
cp $(find /usr/lib/ti/pru-software-support-package -name AM335x_PRU.cmd | head -1) pru/
```

## Entrega parcial (LED)
```bash
cd pru && make TARGET=led_piscando && cd ..
./scripts/carregar_pru.sh pru/gen/led_piscando.out
```

## Entrega final (RPMsg)
```bash
cd pru && make TARGET=rpmsg_pru && cd ..
./scripts/carregar_pru.sh pru/gen/rpmsg_pru.out
cd linux && make && ./remetente ligar && ./remetente desligar
```

## Avaliação de desempenho
- Jitter da PRU: `make TARGET=sinal_1khz`, carregue e meça P9_27 com analisador lógico.
- Jitter do Linux: `sudo ./jitter_linux` (mede por software) e meça P9_12 com o analisador.
  Para o teste sob carga, rode `./scripts/carga_cpu.sh` em outro terminal.
- Analisar tempos exportados do analisador: `python3 scripts/analisar_periodos.py tempos.txt`
- Latência e vazão: com `rpmsg_pru` carregado, `./linux/bench_rpmsg 10000`
