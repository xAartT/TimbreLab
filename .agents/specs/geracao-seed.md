# Spec — Geração por seed (Free, Guided e Locks)

**Status:** Fase 3 — implementação verde, aguardando verificação manual.

## Objetivo

Gerar instrumentos a partir de uma seed. A seed sorteia o DNA base, que vem livre (Free) ou guiado pelos valores atuais das características (Guided). Dimensões do DNA travadas (Lock) mantêm os valores ao gerar de novo. A mesma seed com as mesmas entradas gera sempre o mesmo DNA, grafo e parâmetros. O editor ganha o botão Gerar, o campo de seed editável, o seletor de modo e 8 locks.

## Escopo

**Entra:**
- `core::generateDna`: sorteio do DNA por dimensão, com uma `RandomStream` por dimensão.
- `core::applyGeneration`: monta o estado de um instrumento gerado.
- Processor: gerar com uma seed dada, gerar com uma seed nova e travar ou destravar dimensões.
- Editor: seletor Free/Guided, campo de seed, botão Gerar e 8 botões de lock.

**Fica de fora:**
- Famílias (Pad, Lead, Bass, Textures): `family` continua `null`.
- Hybrid, Mutate, Explore e Recombine.
- Undo/redo e comparação A/B.
- Mudar o Architect, o Influence Map ou o template.
- Gerar automaticamente ao abrir o plugin: o estado inicial continua com seed 0 e DNA 0,5, sem sorteio.

## Regras de geração

### Sorteio do DNA (`generateDna(seed, modo, macros, locks, dnaAnterior)`)

- Cada dimensão `d` tem a sua sequência: `RandomStream(seed, "dna." + dimensionId(d))`, por exemplo `dna.harmonic` e `dna.spectralEvolution`.
- Dentro da dimensão, os campos são sorteados na ordem de `dnaFieldCatalog()`, **um `uniform01()` por campo** (u), em qualquer modo.
- **Free:** `campo = u`.
- **Guided:** `alvo = clamp01(0,5 + Σ peso(c, campo) · (macros[c] − 0,5))`, usando o Influence Map padrão (é o DNA efetivo de um DNA base 0,5 com referência 0,5). Depois, `campo = clamp01(alvo + (u − 0,5) · 0,3)`, ou seja, uniforme em `[alvo − 0,15, alvo + 0,15)` limitado a [0, 1].
- **Dimensão travada:** os campos dela são copiados de `dnaAnterior` e a sequência dela não é consumida. As outras dimensões são sorteadas exatamente como sem lock.
- Free não usa `macros`.

### Estado gerado (`applyGeneration(estado, seed, modo)`)

O resultado é o estado de entrada com:
- `seed` e `mode` trocados; `generatorVersion = 1`;
- `dnaBase = generateDna(seed, modo, estado.macros, estado.locks, estado.dnaBase)`;
- `macrosAtGeneration = estado.macros`, de modo que logo após gerar o DNA efetivo é igual ao base;
- `graph = applyArchitect(mvpTemplate(), dnaBase)`;
- `overrides` vazio.

Ficam iguais: `macros`, `masterDb`, `locks`, `family` (`null`) e `polyphony`.

### Processor

- `generate(seed, modo)`: lê as características do host para `state.macros`, aplica `applyGeneration` e carrega o instrumento no motor com `loadInstrument` (as vozes ativas fazem fade-out de 30 ms). As características do host não mudam.
- `generateWithNewSeed(modo)`: sorteia uma seed de 64 bits de uma fonte não determinística (do sistema) e chama `generate`. Devolve a seed usada.
- `setLock(dimensão, travada)`: atualiza `state.locks`. Não muda o grafo nem o som.

### Editor

- Barra do topo: título, seletor de modo (Free/Guided), campo de seed, botão **Gerar** e `master`.
- **Campo de seed:** mostra `state.seed` com 16 dígitos hexadecimais maiúsculos, sem `0x`. Aceita de 1 a 16 dígitos hexadecimais, com ou sem `0x`, em maiúsculas ou minúsculas. Enter ou perda de foco com um valor válido diferente da seed atual chama `generate(seed, modo selecionado)`. Um valor inválido não gera e o campo volta a mostrar a seed atual.
- **Gerar:** chama `generateWithNewSeed(modo selecionado)`.
- **Locks:** fileira de 8 botões liga/desliga abaixo das características, um por dimensão, na ordem de `Dimension`. `componentID` = `lock.<dimensionId>`, com o nome curto da dimensão como texto. Botão ligado = dimensão travada, em dourado pleno.
- Ao abrir o editor, o seletor, o campo e os locks refletem o estado (por exemplo, depois de restaurar um preset).
- Depois de gerar, o painel técnico mostra os novos valores e os knobs das características não mudam.

## Critérios de aceite

### Núcleo

- **CA-1** — Free reproduz os valores de referência: os 18 campos de `generateDna` para as seeds 0, 1234 e 2⁶⁴−1 batem com valores calculados por uma implementação de referência independente do algoritmo da seção "Sorteio do DNA" (tolerância 1e-6).
- **CA-2** — Guided com a seed 1234 e as macros `brightness` 0,9, `decay` 0,2 e as demais 0,5 reproduz os valores de referência calculados da mesma forma (tolerância 1e-6).
- **CA-3** — Guided fica na faixa: para as seeds 1 a 100 e 5 conjuntos fixos de macros, todo campo fica em `[max(0, alvo − 0,15), min(1, alvo + 0,15)]`.
- **CA-4** — Seeds diferentes geram DNAs diferentes: nas seeds 1 a 100 (Free), nenhum par de DNAs é igual.
- **CA-5** — Free ignora as macros: a mesma seed com macros diferentes gera o mesmo DNA.
- **CA-6** — Lock: com as dimensões `harmonic` e `amplitudeShape` travadas, os campos delas são iguais aos de `dnaAnterior`, e os campos das outras são iguais aos da geração sem lock (mesma seed e modo), em Free e em Guided.
- **CA-7** — `applyGeneration` produz o estado descrito em "Estado gerado": campos trocados, campos mantidos, `overrides` vazio e `graph == applyArchitect(mvpTemplate(), dnaBase)`, inclusive quando o grafo de entrada tem parâmetros diferentes.
- **CA-8** — Seeds diferentes soam diferentes: no render offline (48 kHz, nota 57, velocity 100, 1 s), nas seeds 1 a 5 em Free, cada par difere em pelo menos 10% no centróide espectral (0,2 a 0,7 s) ou no RMS (0,2 a 0,7 s).

### Processor

- **CA-9** — `generate(seed, modo)` deixa `currentState()` igual a `applyGeneration` do estado anterior, com as características lidas do host, e não muda os valores nem a lista de parâmetros do host.
- **CA-10** — `generate` com uma nota segurada troca o instrumento com fade: o RMS de 40 a 60 ms depois da troca fica abaixo de 1% do RMS dos 50 ms anteriores. A nota antiga não continua no instrumento novo.
- **CA-11** — `generateWithNewSeed` usa seeds diferentes em duas chamadas seguidas e devolve a seed que ficou em `currentState().seed`.
- **CA-12** — `setLock` atualiza `currentState().locks` sem mudar o grafo. Os locks sobrevivem a salvar e restaurar o estado, e o `generate` seguinte respeita esses locks.

### Editor

- **CA-13** — O editor tem o seletor de modo, o campo de seed e o botão Gerar. O campo mostra `currentState().seed` em 16 dígitos hexadecimais maiúsculos, e o seletor mostra o modo do estado. Clicar em Gerar troca a seed do estado, usa o modo selecionado e atualiza o campo.
- **CA-14** — Digitar uma seed válida (por exemplo `0x1f`, `1F` ou `00000000000004D2`) e confirmar gera com essa seed. Seed inválida (`xyz`, 17 dígitos, vazia) não gera e o campo volta à seed atual.
- **CA-15** — O editor tem 8 botões de lock com `componentID` `lock.<dimensionId>`, na ordem das dimensões. Clicar trava ou destrava a dimensão no estado, e um editor aberto depois de restaurar um estado com locks mostra esses locks ligados.
- **CA-16** — Depois de Gerar, os knobs do painel técnico mostram o grafo novo e os knobs das características ficam com os valores de antes.

## Casos-limite e erros

- **Seed 0 e 2⁶⁴−1:** são válidas (CA-1).
- **Guided com macros nos extremos:** o alvo e o campo são limitados a [0, 1] (CA-3).
- **Todas as dimensões travadas:** gerar mantém o DNA, troca a seed e o modo, recalcula o grafo pelo Architect e limpa os overrides.
- **Gerar com overrides:** os overrides são descartados, porque é um instrumento novo.
- **Gerar com notas soando:** fade-out de 30 ms das vozes antigas (CA-10).
- **Entrada de seed inválida:** é ignorada e o campo é restaurado (CA-14). Não há mensagem de erro.
- **Fonte não determinística indisponível:** não se aplica, porque `juce::Random::getSystemRandom()` sempre existe.

## Permissões

Não se aplica: plugin local, sem usuários nem papéis.

## Decisões

| # | Decisão | Origem |
|---|---|---|
| 1 | Modos Free e Guided por características; famílias ficam para depois | dev |
| 2 | Locks por dimensão entram neste trabalho, com 8 botões | dev |
| 3 | Interface: botão Gerar, campo de seed editável e seletor Free/Guided | dev |
| 4 | Free sorteia cada campo uniforme em [0, 1), sem restringir a faixa | dev |
| 5 | Guided: alvo = DNA efetivo de um DNA 0,5 com referência 0,5; faixa ±0,15 em torno do alvo, limitada a [0, 1] | dev |
| 6 | Um `uniform01()` por campo em qualquer modo, e dimensão travada não consome a sequência dela | dev |
| 7 | Gerar descarta os overrides e faz `macrosAtGeneration = macros` atuais | dev |
| 8 | Gerar troca o instrumento com `loadInstrument` (fade de 30 ms), não com rampa | dev |
| 9 | A seed aparece em 16 dígitos hexadecimais maiúsculos (mesma base do preset); a entrada aceita 1 a 16 dígitos, com ou sem `0x` | dev |
| 10 | Seed inválida é ignorada em silêncio e o campo volta à seed atual | dev |
| 11 | O estado inicial continua sem geração (seed 0, DNA 0,5) | dev |
| 12 | `generatorVersion` fica 1: este é o primeiro gerador, e os valores de referência do CA-1 e do CA-2 passam a fixá-lo | dev |
| 13 | Seed nova vem de `juce::Random::getSystemRandom()` (64 bits) | dev |
| 14 | Nomes curtos dos locks: Harmonic, Evolution, Transient, Amplitude, Resonance, Noise, Modulation, Ensemble | dev |

## Tabela CA → teste(s)

| CA | Arquivo | Teste |
|---|---|---|
| CA-1 | `tests/core/GenerationTests.cpp` | geração Free reproduz os valores de referência do DNA |
| CA-2 | `tests/core/GenerationTests.cpp` | geração Guided reproduz os valores de referência do DNA |
| CA-3 | `tests/core/GenerationTests.cpp` | geração Guided fica a até 0,15 do alvo das características, dentro de [0, 1] |
| CA-4 | `tests/core/GenerationTests.cpp` | seeds diferentes geram DNAs diferentes |
| CA-5 | `tests/core/GenerationTests.cpp` | geração Free ignora as características |
| CA-6 | `tests/core/GenerationTests.cpp` | dimensões travadas mantêm o DNA anterior sem alterar o sorteio das demais |
| CA-7 | `tests/core/GenerationTests.cpp` | applyGeneration monta o estado do instrumento gerado |
| CA-8 | `tests/core/GenerationTests.cpp` | seeds diferentes soam diferentes no render |
| CA-9 | `tests/plugin/GenerationTests.cpp` | gerar com seed e modo aplica a geração ao estado com as características do host |
| CA-10 | `tests/plugin/GenerationTests.cpp` | gerar com nota segurada troca o instrumento com fade |
| CA-11 | `tests/plugin/GenerationTests.cpp` | gerar com seed nova usa seeds diferentes e devolve a seed do estado |
| CA-12 | `tests/plugin/GenerationTests.cpp` | locks ficam no estado, não mudam o som, sobrevivem ao estado salvo e valem na próxima geração |
| CA-13 | `tests/plugin/EditorTests.cpp` | editor tem seletor de modo, campo de seed e botão Gerar ligados ao estado |
| CA-14 | `tests/plugin/EditorTests.cpp` | seed digitada válida gera com ela e inválida é ignorada |
| CA-15 | `tests/plugin/EditorTests.cpp` | editor tem um botão de lock por dimensão, em ordem, ligado ao estado |
| CA-16 | `tests/plugin/EditorTests.cpp` | depois de Gerar o painel técnico mostra o grafo novo e as características ficam iguais |

Valores de referência do CA-1 e do CA-2: implementação independente em Python (SplitMix64, xoshiro256**, FNV-1a e Influence Map padrão), conferida contra os valores de referência do PRNG em `tests/core/RandomTests.cpp`.
