# Visualização espectral

## Objetivo

Descrever como o som produzido é medido e exibido: o caminho das amostras da
thread de áudio até a interface, o analisador, a suavização, o espectrograma
e a paleta espectral.

## Audiência

- **Devs do núcleo e do plugin** — quem mexer na análise ou na vista do
  espectro.
- **Assistentes/agentes IA** — regras de tempo real e de leitura do espectro.

---

## Caminho das amostras

1. `processBlock`, depois do `master`, envia o meio `(L + R) / 2` (na saída
   mono, o canal único) para `analysisSamples()`, uma `dsp::SampleFifo` de
   32768 amostras com um produtor e um consumidor. O push não aloca nem
   bloqueia; o que não cabe é descartado (editor fechado = FIFO cheia, sem
   efeito no áudio).
2. O editor, a 30 Hz (`refreshSpectrum()`, thread de mensagens), retira tudo o
   que há na FIFO, guarda as últimas 4096 amostras e analisa com a taxa de
   `analysisSampleRate()` (a de `prepareToPlay`, ou 48 kHz antes dele).
3. A curva analisada passa pela suavização (`dt` fixo de 1/30 s) e vira uma
   coluna do espectrograma. Se nenhuma amostra chegou desde a chamada
   anterior, o valor novo é o piso em todos os bins: a curva cai em vez de
   congelar.

Conteúdo só lateral (L = −R) não aparece na análise.

## Analisador (`dsp::SpectrumAnalyzer`)

- FFT própria de 4096 pontos, janela de Hann, sobre as últimas 4096 amostras
  (zeros à esquerda enquanto não houver 4096).
- **Bins de exibição** (`displayFrequencies()`): 256, geométricos, de 20 Hz a
  20 kHz. Cada bin vale o maior bin da FFT na sua faixa (entre as médias
  geométricas com os vizinhos); faixa sem bin da FFT (graves) → interpolação
  linear entre os dois bins mais próximos.
- **Escala:** dBFS com correção do ganho da janela (senoide de amplitude A lê
  `20·log10(A)`), limitada a [−90, +6] dB. Um tom entre dois bins da FFT lê
  até 1,42 dB a menos (perda da janela de Hann).

## Suavização e espectrograma

- `SpectrumSmoother`: subida imediata; queda de no máximo 60 dB/s. Começa no
  piso.
- `SpectrogramHistory`: as últimas 120 colunas (4 s a 30 Hz), da mais antiga à
  mais nova.

## Paleta (`dsp::spectralColour`)

Cor RGB por frequência, interpolada em RGB sobre o log da frequência; fora de
[20 Hz, 20 kHz], a cor da ponta.

| Frequência | Cor |
|---|---|
| 20 Hz | `#7C3AED` violeta |
| 150 Hz | `#2563EB` azul |
| 500 Hz | `#06B6D4` ciano |
| 2 kHz | `#22C55E` verde |
| 6 kHz | `#EAB308` amarelo |
| 12 kHz | `#F97316` laranja |
| 20 kHz | `#EF4444` vermelho |

É a única exceção à paleta preto e dourado da interface.

## Vista (`componentID` `spectrum`)

- 55% de cima: curva com X logarítmico de 20 Hz a 20 kHz, Y de −90 a 0 dB,
  preenchimento translúcido e traço na cor de cada frequência.
- 45% de baixo: espectrograma, tempo da esquerda (antigo) para a direita
  (agora), frequência de baixo para cima, cor da frequência com brilho
  proporcional ao nível (−90 dB = preto).
- Fundo preto; grade e rótulos (100, 1k, 10k Hz; −30 e −60 dB) em dourado
  discreto.

## Referências

- [`src/core/include/timbrelab/dsp/Spectrum.h`](../../../src/core/include/timbrelab/dsp/Spectrum.h), [`src/core/dsp/Spectrum.cpp`](../../../src/core/dsp/Spectrum.cpp)
- [`src/plugin/PluginProcessor.cpp`](../../../src/plugin/PluginProcessor.cpp) (envio para a FIFO), [`src/plugin/PluginEditor.cpp`](../../../src/plugin/PluginEditor.cpp) (`SpectrumView`, `refreshSpectrum`)
- Testes: [`tests/core/dsp/SpectrumTests.cpp`](../../../tests/core/dsp/SpectrumTests.cpp), [`tests/plugin/SpectrumTests.cpp`](../../../tests/plugin/SpectrumTests.cpp)
