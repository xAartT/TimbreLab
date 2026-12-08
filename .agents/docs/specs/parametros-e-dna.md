# Parâmetros e Timbre DNA

## Objetivo

Descrever as macros expostas ao host, o Timbre DNA, como as macros alteram o
DNA (Influence Map) e como os overrides manuais se sobrepõem aos valores
calculados.

## Audiência

- **Devs do núcleo e do plugin** — contrato entre UI, host, DNA e grafo.
- **Assistentes/agentes IA** — regras exatas para implementar Generator,
  Architect e UI sobre este contrato.

---

## Fluxo

Característica → (Influence Map) → DNA efetivo → (Architect) → parâmetros do
grafo → (overrides) → grafo final. O DNA base vem da geração por seed
([`geracao.md`](./geracao.md)); o Architect e a aplicação ao vivo estão em
[`architect.md`](./architect.md).

## Macros (`macroCatalog()`)

Ordem fixa — é a ordem dos parâmetros vistos pelo host.

| # | ID | Nome | Faixa | Default |
|---|----|------|-------|---------|
| 1 | `brightness` | Brightness | 0–1 | 0.5 |
| 2 | `metallic` | Metallic | 0–1 | 0.5 |
| 3 | `attack` | Attack | 0–1 | 0.5 |
| 4 | `movement` | Movement | 0–1 | 0.5 |
| 5 | `warmth` | Warmth | 0–1 | 0.5 |
| 6 | `noise` | Noise / Air | 0–1 | 0.5 |
| 7 | `width` | Width / Detune | 0–1 | 0.5 |
| 8 | `decay` | Decay / Length | 0–1 | 0.5 |
| 9 | `master` | Master | −60 a +6 dB | 0 dB |

- As 8 primeiras são as **características** (`enum Characteristic`, mesma
  ordem); valor maior = mais da característica (`attack` alto = ataque mais
  percussivo, `decay` alto = som mais longo).
- `master` não tem Influence Map; atua só no ganho de saída.
- Os IDs são estáveis: nunca renomear nem reutilizar um ID com outro
  significado (quebra automação salva em projetos de DAW).

## Timbre DNA

18 campos `float` em [0, 1], agrupados em 8 dimensões. O lock opera por
dimensão (todos os campos dela).

| Dimensão | Campos |
|----------|--------|
| `harmonic` | `tilt`, `inharmonicity`, `oddEven` |
| `spectralEvolution` | `amount`, `time` |
| `transient` | `sharpness`, `attackNoise` |
| `amplitudeShape` | `decay`, `sustain`, `release` |
| `resonance` | `amount`, `position` |
| `noise` | `level`, `color` |
| `modulation` | `depth`, `rate` |
| `ensemble` | `detune`, `width` |

Os IDs de dimensão e campo acima são os usados na serialização
(`dnaFieldCatalog()`, `dimensionId()`, `dimensionFromId()`).

## Influence Map e DNA efetivo

Entrada: `(característica, campo do DNA, peso em [−1, 1])`. O DNA salvo é o
**base**; o **efetivo** é calculado e nunca salvo:

```
efetivo[f] = clamp01( base[f] + Σ peso(m, f) · (atual[m] − macrosAtGeneration[m]) )
```

- Com todas as macros iguais a `macrosAtGeneration`, efetivo = base.
- Várias características no mesmo campo se somam; o resultado é limitado a
  [0, 1] por campo.
- Mover uma macro não consome a seed nem troca a topologia.
- Os pesos iniciais (`defaultInfluenceMap()`) são dados ajustáveis; toda
  característica tem ao menos uma entrada. O contrato é a fórmula, não os
  números.

## Overrides

Override = `(node, param) → valor`, criado pela edição manual (`OverrideSet`).

- `applyOverrides(computado, overrides)` substitui no grafo calculado os
  parâmetros com override; mudar macros não altera esses parâmetros.
- `reset` remove o override; o parâmetro volta ao valor calculado.
- O valor do override não é limitado à faixa do parâmetro.

## Referências

- Macros: [`src/core/include/timbrelab/core/Macros.h`](../../../src/core/include/timbrelab/core/Macros.h), [`src/core/Macros.cpp`](../../../src/core/Macros.cpp)
- DNA: [`src/core/include/timbrelab/core/TimbreDna.h`](../../../src/core/include/timbrelab/core/TimbreDna.h), [`src/core/TimbreDna.cpp`](../../../src/core/TimbreDna.cpp)
- Influence Map: [`src/core/include/timbrelab/core/InfluenceMap.h`](../../../src/core/include/timbrelab/core/InfluenceMap.h), [`src/core/InfluenceMap.cpp`](../../../src/core/InfluenceMap.cpp)
- Overrides: [`src/core/include/timbrelab/core/Overrides.h`](../../../src/core/include/timbrelab/core/Overrides.h), [`src/core/Overrides.cpp`](../../../src/core/Overrides.cpp)
- Testes: [`tests/core/InfluenceMapTests.cpp`](../../../tests/core/InfluenceMapTests.cpp), [`tests/core/OverrideTests.cpp`](../../../tests/core/OverrideTests.cpp), [`tests/core/MacroTests.cpp`](../../../tests/core/MacroTests.cpp)
