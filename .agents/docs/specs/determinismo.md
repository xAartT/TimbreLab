# Determinismo e PRNG

## Objetivo

Descrever o gerador pseudoaleatório do núcleo e as regras que garantem que a
mesma seed e as mesmas entradas produzam os mesmos dados gerados.

## Audiência

- **Devs do núcleo** — quem escrever Generator/Architect ou qualquer código
  que sorteie valores.
- **Assistentes/agentes IA** — regras que não podem ser violadas.

---

## Algoritmo (`RandomStream`)

- Seed do usuário: inteiro sem sinal de 64 bits.
- Cada **subsistema** tem um ID estável em UTF-8 (ex.: `"dna.harmonic"`) e
  sua própria sequência.
- Estado: xoshiro256\*\* com as 4 palavras de estado iguais às 4 primeiras
  saídas de um SplitMix64 iniciado com `seed XOR fnv1a64(subsystemId)`.
- FNV-1a de 64 bits padrão: offset `0xcbf29ce484222325`, primo
  `0x100000001b3`.
- `uniform01()` = `(next() >> 11) · 2⁻⁵³` — double em [0, 1).
- `uniformRange(a, b)` = `a + (b − a) · uniform01()`, garantido em [a, b).

## Regras

- **Não usar `std::*_distribution`** nem outro gerador: o resultado delas
  depende da implementação da biblioteca padrão.
- **Uma `RandomStream` por subsistema**, criada a partir da seed. Consumir uma
  sequência não altera as outras; mudar o código de uma etapa não muda os
  sorteios das demais.
- Sem `-ffast-math`; não depender da ordem de iteração de containers não
  ordenados.
- Determinismo significa **dados gerados iguais** (DNA, grafo, parâmetros),
  não áudio bit a bit entre plataformas.
- O algoritmo é contrato: os valores de referência em
  `tests/core/RandomTests.cpp` (seeds 0, 1234 e 2⁶⁴−1, subsistema
  `dna.harmonic`) só podem mudar junto com uma mudança deliberada do gerador,
  que deve incrementar a versão do gerador (`generatorVersion`, ver
  [`preset-e-estado.md`](./preset-e-estado.md)).
- Subsistemas em uso: `dna.<dimensionId>`, um por dimensão do DNA (ver
  [`geracao.md`](./geracao.md)).

## Referências

- [`src/core/include/timbrelab/core/Random.h`](../../../src/core/include/timbrelab/core/Random.h)
- [`src/core/Random.cpp`](../../../src/core/Random.cpp)
- Testes: [`tests/core/RandomTests.cpp`](../../../tests/core/RandomTests.cpp)
