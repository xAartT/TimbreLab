# Spec — Visualização espectral (espectro medido)

**Status:** Fase 3 — implementação verde, aguardando verificação manual.

## Objetivo

Mostrar o som produzido de verdade, medido por FFT: uma curva ao vivo colorida pela paleta espectral e, abaixo dela, um espectrograma com cerca de 4 s de histórico. O espectro ocupa o centro do editor e o painel técnico passa para trás de um botão **Técnico**. A análise não bloqueia nem atrasa a thread de áudio.

## Escopo

**Entra:**
- No núcleo (`timbrelab::dsp`, sem JUCE):
  - uma FIFO de amostras lock-free com um produtor e um consumidor;
  - o analisador (janela de Hann, FFT própria, bins de exibição em escala logarítmica);
  - a suavização de exibição;
  - o histórico do espectrograma;
  - a paleta espectral.
- Processor: envia a saída para a FIFO.
- Editor: vista do espectro, com a curva e o espectrograma, e o botão Técnico.

**Fica de fora:**
- Destaque da influência das características: é o próximo trabalho.
- Interação direta com o espectro.
- Análise estéreo separada.
- Congelar a vista e outras escalas ou faixas configuráveis.
- Medição de loudness.

## Regras

### Caminho dos dados

- `processBlock` envia, depois do `master`, o meio `(L + R) / 2` para a FIFO; na saída mono, o único canal. Se a FIFO estiver cheia, as amostras que não cabem são descartadas: o push nunca bloqueia nem aloca.
- A FIFO comporta 32768 amostras e é criada no construtor do processor.
- O editor, a 30 Hz e na thread de mensagens, retira tudo o que está disponível, guarda as últimas 4096 amostras, analisa essa janela, aplica a suavização e acrescenta uma coluna ao espectrograma. A suavização usa `dt` = 1/30 s por chamada (o período nominal do timer). Se nenhuma amostra chegou desde a chamada anterior (áudio parado), o valor novo é o piso (−90 dB) em todos os bins, e a curva cai pela suavização em vez de congelar no último espectro.

### Analisador (`SpectrumAnalyzer`)

- FFT de 4096 pontos com janela de Hann, sobre as últimas 4096 amostras, na taxa de amostragem de `prepareToPlay`.
- **Bins de exibição:** 256 frequências em progressão geométrica, de 20 Hz a 20 kHz, incluindo as duas pontas. O valor de cada bin é o maior entre as magnitudes da FFT na faixa dele, que vai da média geométrica com o vizinho de baixo até a média geométrica com o vizinho de cima. Quando a faixa não contém nenhum bin da FFT, o valor é interpolado linearmente entre os dois bins da FFT mais próximos.
- **Escala:** dBFS com correção do ganho da janela, de modo que uma senoide de amplitude A lê `20·log10(A)` (amplitude 1 = 0 dB). O valor é limitado a [−90, +6] dB, e −90 dB é o piso.
- Com menos de 4096 amostras acumuladas, a janela é completada com zeros à esquerda.

### Suavização (`SpectrumSmoother`)

- Subida imediata: se o valor novo é maior, ele é exibido na hora (transientes preservados).
- Queda limitada a 60 dB/s: `exibido = max(novo, anterior − 60 · dt)`, com `dt` = tempo desde a última atualização.

### Espectrograma (`SpectrogramHistory`)

- Guarda as últimas 120 colunas (4 s a 30 Hz), cada uma com os 256 valores suavizados. Quando chega uma coluna além disso, a mais antiga sai.

### Paleta (`spectralColour(frequência)`)

Cor RGB por frequência, com interpolação linear em RGB sobre o log da frequência entre as âncoras:

| Frequência | Cor | Região |
|---|---|---|
| 20 Hz | `#7C3AED` violeta | graves |
| 150 Hz | `#2563EB` azul | grave-médios |
| 500 Hz | `#06B6D4` ciano | médios |
| 2 kHz | `#22C55E` verde | médio-agudos |
| 6 kHz | `#EAB308` amarelo | agudos |
| 12 kHz | `#F97316` laranja | agudos superiores |
| 20 kHz | `#EF4444` vermelho | agudos superiores |

Frequências abaixo de 20 Hz e acima de 20 kHz usam a cor da ponta mais próxima.

### Editor

- **Centro:** a vista do espectro (`componentID` `spectrum`). Os 55% de cima mostram a curva: o eixo X é log de 20 Hz a 20 kHz, o eixo Y vai de −90 a 0 dB, e o preenchimento sob a curva usa a cor da frequência. Os 45% de baixo mostram o espectrograma: tempo da esquerda (mais antigo) para a direita (agora), frequência de baixo para cima, cada célula com a cor da frequência e o brilho proporcional ao nível (−90 dB = preto). Fundo preto, com grade e rótulos (100, 1k e 10k Hz; −30 e −60 dB) em dourado discreto.
- **Botão Técnico** (`componentID` `technical`), alternando, à direita da fileira de locks: ligado mostra o painel técnico no lugar do espectro; desligado volta ao espectro. Começa desligado.
- `refreshSpectrum()` faz o passo de 30 Hz da seção "Caminho dos dados", chamado pelo timer do editor. O espectro continua sendo atualizado mesmo com o painel técnico à vista.

## Critérios de aceite

### Núcleo

- **CA-1** — Os bins de exibição são 256, o primeiro em 20 Hz e o último em 20 kHz, com razão constante entre vizinhos (tolerância relativa 1e-9).
- **CA-2** — Calibração: uma senoide de 1 kHz com amplitude 0,5, a 48 kHz e a 44,1 kHz, tem o maior valor no bin de exibição mais próximo de 1 kHz, valendo −6,02 dB ± 1,5 dB. A tolerância cobre a perda máxima da janela de Hann quando o tom cai entre dois bins da FFT (1,42 dB).
- **CA-3** — Seletividade: com essa mesma senoide, todo bin de exibição a mais de uma oitava de 1 kHz fica em −60 dB ou menos.
- **CA-4** — Dois tons, 200 Hz com amplitude 0,25 e 5 kHz com amplitude 0,125, aparecem como máximos locais nos bins mais próximos de cada um, com −12,04 e −18,06 dB ± 1,5 dB.
- **CA-5** — Silêncio, ou menos de 4096 amostras de silêncio, dá −90 dB em todos os bins. Nenhum valor sai de [−90, +6] dB, nem com amplitude 4.
- **CA-6** — Suavização: um valor mais alto aparece na hora. Depois de cair para o piso, o valor exibido desce no máximo 60 dB por segundo: de 0 dB, após 0,5 s em passos de 1/30 s, mostra −30 dB ± 0,1.
- **CA-7** — FIFO: o que é empurrado por uma thread sai na mesma ordem em outra (1 milhão de amostras em blocos de tamanhos variados). Com a FIFO cheia, o push devolve quantas amostras coube e descarta o resto. Push e pop não alocam memória.
- **CA-8** — Espectrograma: guarda no máximo 120 colunas, na ordem de chegada; a 121ª descarta a mais antiga.
- **CA-9** — Paleta: nas âncoras, a cor é exatamente a da tabela. No ponto médio em log entre duas âncoras, cada canal é a média dos canais das âncoras (± 1). Fora de [20 Hz, 20 kHz], vale a cor da ponta.

### Processor

- **CA-10** — `processBlock` envia para a FIFO exatamente o meio `(L + R) / 2` do buffer de saída. Na saída mono, envia o canal único.
- **CA-11** — Sem ninguém retirando amostras, a FIFO enche e `processBlock` continua sem alocar e com a mesma saída de áudio de um processor sem análise (10 s de áudio com nota).

### Editor

- **CA-12** — Ao abrir, a vista `spectrum` está visível e o painel técnico não. Ligar o botão `technical` mostra o painel e esconde o espectro; desligar faz o contrário. O estado do instrumento não muda.
- **CA-13** — Ao vivo: com uma nota 57 (220 Hz) tocando um timbre senoidal (overrides com `oscA` em senoide e os outros geradores em nível 0), depois de processar 0,2 s e chamar `refreshSpectrum()`, o maior valor da curva fica no bin de exibição mais próximo de 220 Hz ou num vizinho dele.
- **CA-14** — Cada `refreshSpectrum()` acrescenta uma coluna igual à curva exibida naquele momento, até o limite de 120.
- **CA-15** — Sem áudio, chamadas sucessivas de `refreshSpectrum()` levam a curva ao piso de −90 dB, respeitando a queda de 60 dB/s.

## Casos-limite e erros

- **Editor fechado:** a FIFO enche e descarta; o áudio não é afetado (CA-11).
- **Bloco de áudio maior que o espaço livre na FIFO:** cabe o que couber, sem bloquear.
- **Taxa de amostragem diferente** (44,1, 48 ou 96 kHz): os bins de exibição são os mesmos e o mapeamento usa a taxa preparada (CA-2). Antes de `prepareToPlay`, usa 48 kHz.
- **Saída acima de 0 dBFS** (sem limitador): limitada a +6 dB na exibição (CA-5).
- **Bin de exibição mais estreito que a resolução da FFT** (graves): valor interpolado.
- Não há erro a reportar.

## Permissões

Não se aplica: plugin local, sem usuários nem papéis.

## Decisões

| # | Decisão | Origem |
|---|---|---|
| 1 | Só o espectro medido; o destaque de influência fica para o próximo trabalho | dev |
| 2 | Curva ao vivo + espectrograma | dev |
| 3 | Espectro no centro, painel técnico atrás do botão Técnico | dev |
| 4 | Análise no núcleo, sem JUCE, com FFT própria de 4096 pontos e janela de Hann | dev |
| 5 | Analisa o meio `(L + R)/2` depois do `master` (conteúdo só lateral some da análise) | dev |
| 6 | 256 bins logarítmicos de 20 Hz a 20 kHz; escala de −90 a +6 dB | dev |
| 7 | Suavização: subida imediata, queda de 60 dB/s | dev |
| 8 | Atualização a 30 Hz; espectrograma com 120 colunas (4 s) | dev |
| 9 | Âncoras e cores da paleta como na tabela | dev |
| 10 | FIFO de 32768 amostras; com a FIFO cheia, descarta o que não cabe | dev |
| 11 | Botão Técnico à direita da fileira de locks; o espectro ocupa 55% curva e 45% espectrograma | dev |

## Tabela CA → teste(s)

| CA | Arquivo | Teste |
|---|---|---|
| CA-1 | `tests/core/dsp/SpectrumTests.cpp` | bins de exibição são 256 frequências geométricas de 20 Hz a 20 kHz |
| CA-2 | `tests/core/dsp/SpectrumTests.cpp` | senoide de 1 kHz lê o nível certo no bin de 1 kHz |
| CA-3 | `tests/core/dsp/SpectrumTests.cpp` | senoide de 1 kHz não vaza para bins a mais de uma oitava |
| CA-4 | `tests/core/dsp/SpectrumTests.cpp` | dois tons aparecem como máximos locais com o nível de cada um |
| CA-5 | `tests/core/dsp/SpectrumTests.cpp` | silêncio lê o piso e nenhum valor sai da faixa de exibição |
| CA-6 | `tests/core/dsp/SpectrumTests.cpp` | suavização sobe na hora e cai no máximo 60 dB por segundo |
| CA-7 | `tests/core/dsp/SpectrumTests.cpp` | FIFO de amostras preserva a ordem entre threads, descarta o excedente e não aloca |
| CA-8 | `tests/core/dsp/SpectrumTests.cpp` | espectrograma guarda as últimas 120 colunas em ordem |
| CA-9 | `tests/core/dsp/SpectrumTests.cpp` | paleta espectral usa as cores das âncoras e interpola entre elas |
| CA-10 | `tests/plugin/SpectrumTests.cpp` | processBlock envia o meio da saída estéreo, ou o canal mono, para a análise |
| CA-11 | `tests/plugin/SpectrumTests.cpp` | com a FIFO da análise cheia o processBlock não aloca e o áudio não muda |
| CA-12 | `tests/plugin/SpectrumTests.cpp` | editor mostra o espectro no centro e o botão Técnico alterna com o painel técnico |
| CA-13 | `tests/plugin/SpectrumTests.cpp` | espectro ao vivo mostra o pico na frequência da nota |
| CA-14 | `tests/plugin/SpectrumTests.cpp` | cada atualização do espectro acrescenta ao espectrograma a curva exibida, até 120 colunas |
| CA-15 | `tests/plugin/SpectrumTests.cpp` | sem áudio novo o espectro cai até o piso respeitando 60 dB por segundo |
