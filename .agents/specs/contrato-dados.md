# Spec — Contrato de dados do núcleo (MVP)

**Status:** Fase 3 — suíte verde (22/22), aguardando gate do dev
**Base:** `Timbre_Lab_Development.md` v0.2, seções 5, 6, 7 e 14

## Objetivo

Fixar as estruturas de dados e as regras puras (sem DSP, sem UI) que ligam
características, Timbre DNA, grafo do instrumento e preset, para que
Generator, Architect, DSP, UI e Preset possam ser desenvolvidos sobre um
contrato comum e testável sem host.

## Escopo

**Entra:**

1. Macros (características) expostas ao host: IDs, faixa, default, ordem.
2. Timbre DNA: dimensões e campos do MVP.
3. Influence Map: formato e regra de aplicação (característica → DNA).
4. PRNG determinístico: algoritmo, derivação de sequências por subsistema,
   distribuições.
5. Instrument Graph: formato serializado, template do MVP e validação
   estrutural.
6. User Overrides e precedência sobre macros.
7. Preset / estado do plugin: formato, campos, versionamento e erros.

**Fica de fora:**

- Regras do Architect (como cada campo do DNA vira valor de parâmetro de
  node) — spec própria, Fase 2.
- Regras do Generator (como família e características viram faixas de
  sorteio do DNA) — spec própria, Fase 2.
- Catálogo de parâmetros de cada tipo de node (nomes, faixas, defaults) —
  definido com o DSP na Fase 1 do roadmap; aqui só as regras do catálogo.
- Contrato do analisador espectral e projeção da influência prevista no
  espectro — spec própria, Fase 4 do roadmap.
- Undo/redo, A/B, regeneração localizada, Hybrid Generation.
- Migração entre versões de formato (só existe a versão 1).

**Dependência:** a Fase 2 (testes) desta spec exige a Fase 0 do roadmap
(repositório, CMake/JUCE e framework de testes) concluída.

## Permissões

Não se aplica: plugin local, usuário único, sem contas nem recursos
compartilhados.

## Definições

### D1. Macros

| Ordem | ID (estável) | Nome           | Faixa | Default |
|-------|--------------|----------------|-------|---------|
| 1     | `brightness` | Brightness     | 0–1   | 0.5     |
| 2     | `metallic`   | Metallic       | 0–1   | 0.5     |
| 3     | `attack`     | Attack         | 0–1   | 0.5     |
| 4     | `movement`   | Movement       | 0–1   | 0.5     |
| 5     | `warmth`     | Warmth         | 0–1   | 0.5     |
| 6     | `noise`      | Noise / Air    | 0–1   | 0.5     |
| 7     | `width`      | Width / Detune | 0–1   | 0.5     |
| 8     | `decay`      | Decay / Length | 0–1   | 0.5     |
| 9     | `master`     | Master         | −60 a +6 dB | 0 dB |

Convenção de sentido: valor maior = mais da característica (`attack` alto =
ataque mais percussivo; `decay` alto = som mais longo).

### D2. Timbre DNA

Cada campo é um `float` em [0, 1]. O DNA tem dois conjuntos de valores:
**base** (gerado) e **efetivo** (base + influências das macros, D3).

| Dimensão (ID)         | Campos                                  |
|-----------------------|-----------------------------------------|
| `harmonic`            | `tilt`, `inharmonicity`, `oddEven`      |
| `spectralEvolution`   | `amount`, `time`                        |
| `transient`           | `sharpness`, `attackNoise`              |
| `amplitudeShape`      | `decay`, `sustain`, `release`           |
| `resonance`           | `amount`, `position`                    |
| `noise`               | `level`, `color`                        |
| `modulation`          | `depth`, `rate`                         |
| `ensemble`            | `detune`, `width`                       |

Lock opera por dimensão (todos os campos dela).

### D3. Influence Map e aplicação

Uma entrada do Influence Map é `(macroId, dimensão.campo, peso)`, com peso
em [−1, 1].

Na geração, os valores das macros naquele momento ficam registrados como
`c0`. O DNA efetivo é:

```
efetivo[f] = clamp01( base[f] + Σ_m peso(m, f) · (c_m − c0_m) )
```

Consequências: com todas as macros em `c0`, efetivo = base; sobreposição de
macros no mesmo campo é soma ponderada, limitada a [0, 1].

Pesos iniciais (dados ajustáveis; o contrato fixa o formato e a fórmula,
não os números):

| Macro        | Campo → peso |
|--------------|--------------|
| `brightness` | harmonic.tilt +0.8; spectralEvolution.amount +0.3 |
| `metallic`   | harmonic.inharmonicity +0.8; resonance.amount +0.6; noise.level +0.15 |
| `attack`     | transient.sharpness +0.8; transient.attackNoise +0.4 |
| `movement`   | modulation.depth +0.8; modulation.rate +0.3; spectralEvolution.amount +0.4 |
| `warmth`     | harmonic.tilt −0.4; resonance.position −0.2 |
| `noise`      | noise.level +0.8; noise.color +0.2 |
| `width`      | ensemble.detune +0.7; ensemble.width +0.8; modulation.depth +0.1 |
| `decay`      | amplitudeShape.decay +0.8; amplitudeShape.sustain +0.4; amplitudeShape.release +0.5; spectralEvolution.time +0.3 |

`master` não tem Influence Map: atua só no ganho de saída.

### D4. PRNG

- Gerador: **SplitMix64** para derivar sementes; **xoshiro256\*\*** para as
  sequências.
- Seed do usuário: inteiro sem sinal de 64 bits.
- Sequência de um subsistema: `xoshiro256**` cujo estado (4 × 64 bits)
  são as **4 primeiras saídas** de um `SplitMix64` iniciado com
  `seed XOR FNV-1a-64(subsystemId)`. `subsystemId` é uma string estável
  (ex.: `"dna.harmonic"`), em UTF-8; FNV-1a-64 padrão (offset
  `0xcbf29ce484222325`, primo `0x100000001b3`).
- Distribuições próprias: `uniform01` = `(next() >> 11) · 2⁻⁵³` (double em
  [0, 1)); `uniformRange(a, b)` = `a + (b − a) · uniform01`. Nenhuma
  `std::*_distribution`.

### D5. Instrument Graph

Formato serializado:

```json
{
  "nodes": [ { "id": "oscA", "type": "oscillator", "params": { "wave": 0, "level": 0.8 } } ],
  "connections": [
    { "kind": "audio", "from": "oscA", "to": "mixer", "toPort": "in1" },
    { "kind": "mod", "from": "envFilter", "to": "filter", "toParam": "cutoff", "amount": 0.5 }
  ]
}
```

Template do MVP (IDs de node fixos):
`oscA`, `oscB` (oscillator); `fmMod`, `fmCarrier` (fmOperator); `noise`
(noise); `mixer` (mixer); `filter` (filter); `amp` (amp); `envAmp`,
`envFilter`, `envFm` (envelope); `lfo1`, `lfo2` (lfo); `output` (output).
Roteamento de áudio: `oscA`, `oscB`, `fmCarrier`, `noise` → `mixer` →
`filter` → `amp` → `output`; `fmMod` → `fmCarrier` (modulação de fase).

Regras do catálogo de tipos de node: cada tipo declara suas portas de
entrada/saída de áudio e seus parâmetros (nome, faixa, default, se aceita
modulação).

Grafo válido: IDs de node únicos; todo `type` existe no catálogo; toda
conexão referencia nodes, portas e parâmetros existentes; parâmetros dentro
da faixa; conexões de áudio sem ciclo; exatamente um node `output`.

### D6. User Overrides

Override = `(nodeId, param) → valor`, gravado pela edição técnica manual.
Parâmetro com override ignora as macros até o override ser removido
("reset"); removido, volta ao valor calculado pelo Architect a partir do DNA
efetivo.

### D7. Preset / estado do plugin

Formato **JSON**, o mesmo conteúdo para arquivo de preset e para
`getStateInformation`/`setStateInformation`.

```json
{
  "format": "timbrelab.preset",
  "formatVersion": 1,
  "generatorVersion": 1,
  "seed": "0x00000000000004d2",
  "mode": "guided",
  "family": "pad",
  "macrosAtGeneration": { "brightness": 0.5, "...": 0.5 },
  "macros": { "brightness": 0.62, "...": 0.5, "master": 0.0 },
  "locks": ["transient"],
  "dnaBase": { "harmonic": { "tilt": 0.41, "inharmonicity": 0.1, "oddEven": 0.5 }, "...": {} },
  "graph": { "nodes": [], "connections": [] },
  "overrides": [ { "node": "filter", "param": "cutoff", "value": 1800.0 } ],
  "performance": { "polyphony": 16 },
  "effects": {}
}
```

- `seed` em string hexadecimal (JSON perde precisão acima de 2⁵³).
- `mode` ∈ {`free`, `guided`}; `family` ∈ {`pad`, `lead`, `bass`,
  `textures`} ou `null` quando `mode` = `free`.
- `float` serializado com dígitos suficientes para ida e volta exata.
- O DNA efetivo não é salvo: é recalculado por D3.
- Carregar nunca regenera a partir da seed: o grafo salvo é usado.

Estado inicial (plugin recém-instanciado): `mode` = `free`, seed 0, macros
(e `macrosAtGeneration`) no default, `dnaBase` todo 0.5, sem locks nem
overrides, grafo = template do MVP com os defaults do catálogo de nodes.

## Critérios de aceite

- **CA-1** O host vê exatamente as 9 macros de D1, nessa ordem, com esses
  IDs, faixas e defaults; a lista é idêntica antes e depois de gerar um
  instrumento ou carregar um preset.
- **CA-2** Para seed e `subsystemId` fixos, os primeiros 8 valores de
  `next()` e de `uniform01` batem com valores de referência gravados no
  teste (golden).
- **CA-3** A sequência de um subsistema não muda quando outro subsistema é
  consumido antes, depois ou não é consumido.
- **CA-4** Seeds diferentes, ou `subsystemId` diferentes, produzem
  sequências diferentes (primeiros 8 valores).
- **CA-5** `uniform01` está sempre em [0, 1) e `uniformRange(a, b)` em
  [a, b) para 10⁵ amostras de uma seed fixa.
- **CA-6** Com todas as macros iguais a `c0`, o DNA efetivo é igual ao base,
  campo a campo.
- **CA-7** O DNA efetivo segue a fórmula de D3, inclusive com duas macros
  influenciando o mesmo campo (ex.: `brightness` e `warmth` em
  `harmonic.tilt`).
- **CA-8** Todo campo do DNA efetivo fica em [0, 1] para quaisquer valores
  de macro e de base em [0, 1].
- **CA-9** Aumentar uma macro aumenta os campos com peso positivo e diminui
  os com peso negativo, quando não estão no limite.
- **CA-10** O template do MVP é um grafo válido segundo D5.
- **CA-11** A validação rejeita, apontando o motivo: ID de node duplicado,
  tipo inexistente, conexão para node/porta/parâmetro inexistente,
  parâmetro fora de faixa, ciclo de áudio, zero ou mais de um `output`.
- **CA-12** Parâmetro com override mantém o valor do override quando uma
  macro muda; após o reset do override, assume o valor calculado do DNA
  efetivo.
- **CA-13** Salvar e carregar um preset reproduz o estado idêntico (todos os
  campos de D7, inclusive `seed` acima de 2⁵³ e `float` exatos).
- **CA-14** Carregar preset com `formatVersion` maior que o suportado falha
  com erro "versão de preset mais nova que o plugin" e o estado atual fica
  inalterado.
- **CA-15** Carregar JSON malformado, sem campo obrigatório, ou com grafo
  inválido (D5) falha com erro que identifica o problema, e o estado atual
  fica inalterado.
- **CA-16** Campos desconhecidos no preset são ignorados; o carregamento
  segue normalmente.
- **CA-17** Valor de macro ou de DNA fora de faixa no preset é limitado à
  faixa e gera aviso; o carregamento segue.
- **CA-18** Preset com `generatorVersion` diferente da atual carrega
  normalmente, usando o grafo salvo, sem regenerar.
- **CA-19** `setStateInformation` com estado inválido deixa o plugin no
  estado inicial de D7 e registra o erro, sem exibir diálogo bloqueante.
- **CA-20** Lock com ID de dimensão inexistente é ignorado no carregamento.

## Casos-limite

- Seed 0 e seed `0xFFFFFFFFFFFFFFFF` são válidas (CA-2/CA-13).
- Macro em 0 ou 1 com `c0` no extremo oposto: deslocamento máximo ±1 por
  macro, limitado por `clamp01` (CA-8).
- Soma de pesos opostos no mesmo campo pode se anular (CA-7).
- `family` não nula com `mode` = `free`: erro de campo inválido (CA-15).
- Preset sem `overrides`/`locks`/`effects`: tratados como vazios
  (obrigatórios: `format`, `formatVersion`, `generatorVersion`, `seed`,
  `mode`, `macros`, `macrosAtGeneration`, `dnaBase`, `graph`).
- Override de parâmetro inexistente no grafo: erro de grafo inválido
  (CA-15).

## Comportamento de erro

| Situação | Resultado |
|----------|-----------|
| JSON malformado / `format` diferente | Falha; estado mantido (CA-15) |
| `formatVersion` maior | Falha com mensagem específica; estado mantido (CA-14) |
| Campo obrigatório ausente ou tipo errado | Falha; estado mantido (CA-15) |
| Grafo inválido | Falha com motivo; estado mantido (CA-15) |
| Valor fora de faixa | Clamp + aviso; carrega (CA-17) |
| Campo desconhecido | Ignorado (CA-16) |
| Lock desconhecido | Ignorado (CA-20) |
| Estado do DAW inválido | Estado inicial + log, sem diálogo (CA-19) |

## Decisões

| # | Decisão | Origem |
|---|---------|--------|
| 1 | Só macros fixas expostas ao host | dev |
| 2 | Síntese do MVP subtrativa + FM simples, template fixo | dev |
| 3 | Lock por dimensão do DNA | dev |
| 4 | 8 características do MVP (D1, 1–8) | dev |
| 5 | Lead e Bass são famílias separadas | dev |
| 6 | Macro `master` (−60 a +6 dB) exposta ao host | dev |
| 7 | Dimensões e campos do DNA (D2) | dev |
| 8 | Fórmula de influência por deslocamento desde `c0`, soma ponderada + clamp (D3) | dev |
| 9 | Pesos iniciais do Influence Map (D3) | dev |
| 10 | PRNG SplitMix64 + xoshiro256\*\*, derivação por FNV-1a do `subsystemId` (D4) | dev |
| 11 | Template do grafo e IDs de node (D5) | dev |
| 12 | Override prevalece sobre macro até reset (D6) | dev |
| 13 | Preset em JSON, mesmo conteúdo do estado do DAW (D7) | dev |
| 14 | Seed salva como string hexadecimal | dev |
| 15 | Fora de faixa = clamp + aviso; campo desconhecido = ignorado | dev |
| 16 | Estado inicial do plugin (D7) | dev |
| 17 | Analisador espectral fora desta spec (spec da Fase 4) | dev |
| 18 | Free Generation: `c0` = valores atuais das macros (mesma regra da Guided) | dev |
| 19 | Estado do xoshiro = 4 saídas consecutivas do SplitMix64 (precisão de D4 descoberta na Fase 2) | dev |
| 20 | Grafo do estado inicial = template do MVP com os defaults do catálogo (até existir o Architect) | dev |
| 21 | Parâmetro de node que não existe no tipo também é `unknownParam` na validação (D5 só citava parâmetros de conexão) — divergência da Fase 3 | LLM ⚠ |
| 22 | `mode` = `guided` com `family` = `null` é aceito (geração orientada só por características, seção 2.1 da visão) — divergência da Fase 3 | LLM ⚠ |
| 23 | Lock desconhecido, além de ignorado, gera aviso — divergência da Fase 3 | LLM ⚠ |
| 24 | `formatVersion` = 0 e `performance.polyphony` < 1 são `invalidValue`; valor de override não é limitado à faixa — divergência da Fase 3 | LLM ⚠ |
| 25 | Catálogo provisório de nodes do MVP (parâmetros, faixas, defaults, portas `in1`–`in4` do mixer e `phase` do FM) e modulações do template (envAmp→amp.gain 1.0; envFilter→filter.cutoff, envFm→fmCarrier.index, lfo1→filter.cutoff, lfo2→oscA.detune com 0.0) — a refinar com o DSP | LLM ⚠ |

## CA → teste(s)

| CA | Teste(s) |
|----|----------|
| CA-1 | `tests/core/MacroTests.cpp` — catálogo de macros tem as 9 macros do host com IDs, nomes, faixas e defaults, em ordem; `tests/plugin/PluginStateTests.cpp` — host vê as 9 macros, e a lista não muda ao restaurar um estado |
| CA-2 | `tests/core/RandomTests.cpp` — sequência de seed e subsistema fixos reproduz os valores de referência (seeds 0, 1234, 2⁶⁴−1) |
| CA-3 | `tests/core/RandomTests.cpp` — sequência de um subsistema não depende do consumo de outros subsistemas |
| CA-4 | `tests/core/RandomTests.cpp` — seeds ou subsistemas diferentes produzem sequências diferentes |
| CA-5 | `tests/core/RandomTests.cpp` — distribuições uniformes ficam dentro do intervalo semiaberto |
| CA-6 | `tests/core/InfluenceMapTests.cpp` — com as macros nos valores da geração o DNA efetivo é igual ao base |
| CA-7 | `tests/core/InfluenceMapTests.cpp` — DNA efetivo soma as influências ponderadas pelo deslocamento de cada macro desde a geração |
| CA-8 | `tests/core/InfluenceMapTests.cpp` — DNA efetivo fica sempre em [0, 1] |
| CA-9 | `tests/core/InfluenceMapTests.cpp` — aumentar uma característica move os campos influenciados no sentido do peso |
| CA-10 | `tests/core/GraphTests.cpp` — template do MVP tem os nodes e o roteamento de áudio definidos e é um grafo válido |
| CA-11 | `tests/core/GraphTests.cpp` — validação rejeita grafos estruturalmente inválidos apontando o motivo (9 seções) |
| CA-12 | `tests/core/OverrideTests.cpp` — parâmetro com override ignora as macros até o reset e depois volta ao valor calculado |
| CA-13 | `tests/core/PresetTests.cpp` — salvar e carregar um preset reproduz o estado idêntico (seeds 0, 2⁵³+1, 2⁶⁴−1) |
| CA-14 | `tests/core/PresetTests.cpp` — preset de versão de formato mais nova é recusado sem alterar o estado |
| CA-15 | `tests/core/PresetTests.cpp` — preset malformado, incompleto ou com grafo inválido é recusado sem alterar o estado (7 seções; 9 campos obrigatórios) |
| CA-16 | `tests/core/PresetTests.cpp` — campos desconhecidos no preset são ignorados |
| CA-17 | `tests/core/PresetTests.cpp` — valores de macro e de DNA fora de faixa são limitados com aviso |
| CA-18 | `tests/core/PresetTests.cpp` — preset de outra versão do gerador carrega o grafo salvo sem regenerar |
| CA-19 | `tests/plugin/PluginStateTests.cpp` — estado inválido vindo do DAW deixa o plugin no estado inicial e registra o erro |
| CA-20 | `tests/core/PresetTests.cpp` — lock de dimensão inexistente é ignorado |
