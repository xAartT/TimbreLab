# Spec — Famílias (Pad, Lead, Bass, Textures)

**Status:** Fase 4 — consolidação (Fase 3 verde, verificação manual ok).

## Objetivo

Dar ao modo Guided quatro famílias: Pad, Lead, Bass e Textures. Cada família define uma faixa `[lo, hi]` para cada campo do DNA. As características escolhem a posição dentro da faixa e a seed sorteia em torno dela. O som gerado nunca sai da família.

## Escopo

**Entra:**
- Tabela de faixas por família no núcleo (`familyRanges`).
- `generateDna` e `applyGeneration` com família.
- Processor e editor com família: seletor de família ao lado do seletor de modo.

**Fica de fora:**
- Mudar o Architect, o motor, a polifonia ou a oitava por família (decisão do dev: só faixas do DNA).
- Modo mono/legato.
- Free com família: o preset já proíbe essa combinação.
- Famílias novas ou definidas pelo usuário.

## Regras

### Faixas e sorteio

Para cada campo `f`, com a faixa `[lo, hi]` da família (sem família, `[0, 1]` em todos os campos):

- `alvo` = o mesmo do Guided atual: `clamp01(0,5 + Σ peso(c, f) · (macros[c] − 0,5))`;
- `centro = lo + (hi − lo) · alvo`;
- `campo = clamp(centro + (u − 0,5) · 0,3 · (hi − lo), lo, hi)`, com o mesmo `u` (um `uniform01()` por campo, na mesma sequência `dna.<dimensão>`).

Sem família, a fórmula é idêntica à do Guided atual, então os valores de referência existentes continuam valendo. O Free não muda e ignora a família.

**Dimensão travada:** copia o DNA anterior, mesmo que ele esteja fora da faixa da família. O lock prevalece.

### Tabela de faixas `[lo, hi]`

| Campo | Pad | Lead | Bass | Textures |
|---|---|---|---|---|
| `harmonic.tilt` | 0,30–0,70 | 0,55–0,95 | 0,15–0,50 | 0,20–0,90 |
| `harmonic.inharmonicity` | 0,00–0,35 | 0,00–0,40 | 0,00–0,30 | 0,20–0,90 |
| `harmonic.oddEven` | 0,00–1,00 | 0,00–1,00 | 0,00–1,00 | 0,00–1,00 |
| `spectralEvolution.amount` | 0,10–0,50 | 0,20–0,70 | 0,30–0,80 | 0,20–0,90 |
| `spectralEvolution.time` | 0,60–1,00 | 0,30–0,70 | 0,20–0,55 | 0,50–1,00 |
| `transient.sharpness` | 0,00–0,35 | 0,65–0,95 | 0,75–1,00 | 0,00–0,60 |
| `transient.attackNoise` | 0,00–0,20 | 0,10–0,50 | 0,20–0,60 | 0,00–0,50 |
| `amplitudeShape.decay` | 0,60–1,00 | 0,40–0,80 | 0,30–0,60 | 0,50–1,00 |
| `amplitudeShape.sustain` | 0,60–1,00 | 0,60–1,00 | 0,40–0,90 | 0,30–1,00 |
| `amplitudeShape.release` | 0,70–0,95 | 0,25–0,55 | 0,10–0,40 | 0,60–1,00 |
| `resonance.amount` | 0,00–0,40 | 0,10–0,60 | 0,10–0,60 | 0,00–0,80 |
| `resonance.position` | 0,30–0,70 | 0,30–0,70 | 0,20–0,50 | 0,30–0,70 |
| `noise.level` | 0,00–0,40 | 0,00–0,30 | 0,00–0,25 | 0,40–1,00 |
| `noise.color` | 0,20–0,80 | 0,30–0,90 | 0,00–0,50 | 0,00–1,00 |
| `modulation.depth` | 0,30–0,80 | 0,10–0,50 | 0,00–0,30 | 0,50–1,00 |
| `modulation.rate` | 0,10–0,50 | 0,40–0,75 | 0,20–0,60 | 0,00–0,80 |
| `ensemble.detune` | 0,40–1,00 | 0,10–0,60 | 0,00–0,40 | 0,20–1,00 |
| `ensemble.width` | 0,60–1,00 | 0,10–0,50 | 0,00–0,25 | 0,50–1,00 |

Referência para ler a tabela (pelo Architect): `transient.sharpness` 0,35 ≈ ataque de 140 ms e 0,65 ≈ 14 ms; `amplitudeShape.release` 0,40 ≈ 240 ms e 0,70 ≈ 1,6 s.

### API

- `generateDna(seed, modo, família, macros, locks, dnaAnterior)` e `applyGeneration(estado, seed, modo, família)`, com `família` do tipo `std::optional<Family>`.
- `applyGeneration` grava `family` = a família em Guided e `null` em Free. O resto não muda em relação a hoje.
- Os overloads atuais de `generateDna` e `applyGeneration`, sem família, continuam e equivalem a `família = nullopt`.
- `familyRanges(família)` devolve as faixas da tabela, na ordem de `dnaFieldCatalog()`.
- Processor: `generate(seed, modo, família)` e `generateWithNewSeed(modo, família)`. Os overloads sem família continuam e equivalem a `família = nullopt`.

### Editor

- Seletor de família (`componentID` `family`) ao lado do seletor de modo, com os itens `—`, Pad, Lead, Bass e Textures.
- Escolher uma família põe o modo em Guided. Escolher Free no seletor de modo põe a família em `—`. Nenhum dos dois gera.
- Gerar, pelo botão ou pela seed digitada, usa o modo e a família selecionados.
- Ao abrir o editor e depois de cada geração, o seletor mostra a família do estado.

## Critérios de aceite

### Núcleo

- **CA-1** — A tabela é válida: as 4 famílias têm os 18 campos com `0 ≤ lo < hi ≤ 1`, iguais aos da tabela desta spec.
- **CA-2** — Guided com família fica na faixa: nas seeds 1 a 100, com as 4 famílias e 3 conjuntos de macros (todas 0, todas 0,5, todas 1), todo campo fica em `[lo, hi]` e a no máximo `0,15 · (hi − lo)` do `centro`.
- **CA-3** — Guided com família reproduz os valores de referência: seed 1234, Pad, macros `brightness` 0,9 e `decay` 0,2 com as demais 0,5, bate com valores calculados por uma implementação de referência independente (tolerância 1e-6).
- **CA-4** — Guided sem família continua igual: os valores de referência atuais do Guided passam sem alteração, e `generateDna` com `nullopt` dá o mesmo resultado que com uma família de faixa [0, 1] em todos os campos.
- **CA-5** — Free ignora a família: a mesma seed em Free gera o mesmo DNA com qualquer família, e `applyGeneration` em Free grava `family = null`.
- **CA-6** — Lock prevalece sobre a família: uma dimensão travada copia o DNA anterior mesmo fora da faixa, e as outras dimensões saem iguais às da geração sem lock.
- **CA-7** — `applyGeneration` em Guided com família grava a família e o resto do estado como hoje.

### Som (render offline)

Medição: 48 kHz, nota 57, velocity 100, macros todas em 0,5, seeds 1 a 20 por família, comparando **medianas**.

- **CA-8** — Pad tem ataque lento: a mediana do tempo até 90% do pico (janelas de 5 ms) de Pad é ao menos 4× a de Lead e a de Bass.
- **CA-9** — Pad tem release longo: a mediana do RMS de 0,3 a 0,5 s após o note off (nota segurada por 1 s), relativo ao RMS de 0,8 a 1,0 s, é maior em Pad que em Bass.
- **CA-10** — Bass é mais escuro que Lead: a mediana do centróide espectral (0,2 a 0,7 s) de Bass é no máximo 0,7× a de Lead.
- **CA-11** — Textures é mais ruidoso que Lead: a mediana da planicidade espectral de Textures é ao menos 2× a de Lead.
- **CA-12** — Pad é mais largo que Bass: a mediana da razão de energia lado/meio de Pad é ao menos 4× a de Bass.

### Processor

- **CA-13** — `generate(seed, Guided, família)` deixa o estado igual a `applyGeneration` com a família, e o estado salvo e restaurado mantém a família. `generate(seed, Free, família)` deixa `family = null`.
- **CA-14** — `generateWithNewSeed(Guided, família)` grava a família no estado.

### Editor

- **CA-15** — O editor tem o seletor de família com os itens `—`, Pad, Lead, Bass e Textures. Escolher uma família põe o modo em Guided, escolher Free põe a família em `—`, e nenhum dos dois muda o estado.
- **CA-16** — Gerar com uma família selecionada grava essa família no estado. Um editor aberto depois de restaurar um estado com família mostra a família e o Guided.

## Casos-limite e erros

- **Macros nos extremos:** o alvo vai a 0 ou 1, o centro vai a `lo` ou `hi`, e o campo é limitado à faixa (CA-2).
- **Campo com faixa [0, 1]** (por exemplo `oddEven`): comporta-se como o Guided sem família.
- **Lock com DNA anterior fora da faixa:** o lock prevalece (CA-6).
- **Free com família:** a família é ignorada e o estado fica com `family = null`. Não é erro, porque o editor já evita essa combinação.
- **Preset com família:** a carga e a validação já existem (`family` só em Guided). Não muda nada.

## Permissões

Não se aplica: plugin local, sem usuários nem papéis.

## Decisões

| # | Decisão | Origem |
|---|---|---|
| 1 | As características escolhem a posição dentro da faixa da família, e o som nunca sai da família | dev |
| 2 | Seletor de família ao lado do modo: família põe em Guided, Free limpa a família | dev |
| 3 | A família muda só as faixas do DNA (sem Architect, motor, polifonia ou oitava) | dev |
| 4 | Tabela de faixas por família como acima | dev |
| 5 | Espalhamento proporcional à faixa: `±0,15 · (hi − lo)` em torno do centro | dev |
| 6 | Sem família = faixa [0, 1]; o Guided atual não muda e `generatorVersion` fica 1 | dev |
| 7 | Free com família no processor: família ignorada, `family = null`, sem erro | dev |
| 8 | Critérios de som por medianas de 20 seeds com as macros neutras (CA-8 a CA-12) | dev |
| 9 | Item "sem família" exibido como `—` | dev |
| 10 | Teste do CA-15: o item `—` esperado passa a ser montado com `juce::String::fromUTF8`. Divergência da Fase 3: o literal em UTF-8 virava `â` ao montar o `juce::String`. Critério e implementação sem mudança | dev |

## Tabela CA → teste(s)

| CA | Arquivo | Teste |
|---|---|---|
| CA-1 | `tests/core/FamilyTests.cpp` | tabela de faixas das famílias é válida e igual à da spec |
| CA-2 | `tests/core/FamilyTests.cpp` | Guided com família fica dentro da faixa e perto do centro dado pelas características |
| CA-3 | `tests/core/FamilyTests.cpp` | Guided com família reproduz os valores de referência do DNA |
| CA-4 | `tests/core/FamilyTests.cpp` | Guided sem família gera o mesmo DNA que antes das famílias (+ `tests/core/GenerationTests.cpp`: geração Guided reproduz os valores de referência do DNA) |
| CA-5 | `tests/core/FamilyTests.cpp` | Free ignora a família e o estado gerado fica sem família |
| CA-6 | `tests/core/FamilyTests.cpp` | lock prevalece sobre a faixa da família |
| CA-7 | `tests/core/FamilyTests.cpp` | applyGeneration em Guided com família grava a família e monta o resto do estado |
| CA-8 | `tests/core/dsp/FamilySoundTests.cpp` | Pad tem ataque mais lento que Lead e Bass |
| CA-9 | `tests/core/dsp/FamilySoundTests.cpp` | Pad tem release mais longo que Bass |
| CA-10 | `tests/core/dsp/FamilySoundTests.cpp` | Bass é mais escuro que Lead |
| CA-11 | `tests/core/dsp/FamilySoundTests.cpp` | Textures é mais ruidoso que Lead |
| CA-12 | `tests/core/dsp/FamilySoundTests.cpp` | Pad é mais largo que Bass |
| CA-13 | `tests/plugin/GenerationTests.cpp` | gerar em Guided com família grava a família, que sobrevive ao estado salvo; em Free fica sem família |
| CA-14 | `tests/plugin/GenerationTests.cpp` | gerar com seed nova em Guided com família grava a família |
| CA-15 | `tests/plugin/EditorTests.cpp` | seletor de família põe o modo em Guided e Free limpa a família, sem gerar |
| CA-16 | `tests/plugin/EditorTests.cpp` | gerar usa a família selecionada e o editor mostra a família do estado restaurado |
