# Timbre Lab — Visão geral

## Objetivo

Apresentar o que o Timbre Lab é hoje, sua stack e os domínios do código em um
único arquivo, suficiente para alguém novo (humano ou agente IA) entender o
escopo antes de aprofundar em `architecture/`, `guides/` e `specs/`.

## Audiência

- **Devs do projeto** — manutenção e evolução do núcleo e do plugin.
- **Assistentes/agentes IA** — esta documentação foi estruturada para consumo
  automatizado: cada arquivo tem **Objetivo** + **Audiência** no topo e
  **Referências** para caminhos de código no fim.

## O que é o Timbre Lab

Instrumento virtual cujo núcleo gera timbres a partir de características
sonoras e seeds determinísticas. O usuário ajusta **características** de alto
nível (Brightness, Metallic…), que alteram uma representação interna da
identidade sonora (**Timbre DNA**); o DNA determina os parâmetros de um
**grafo** de síntese.

Estado atual do código: o núcleo tem o **contrato de dados** (macros, DNA,
Influence Map, PRNG, grafo com validação, overrides, preset em JSON) e o
**motor de áudio** polifônico que executa o grafo. O plugin compila como
**Standalone** e **VST3** (Linux), toca por MIDI do host ou pelo teclado na
tela, expõe as 9 macros ao host, salva/restaura o estado completo e tem um
painel técnico para editar os parâmetros dos nodes. As 8 características
mudam o som ao vivo: movem o DNA pelo Influence Map e o **Architect** traduz o
DNA em parâmetros do template; edições manuais (overrides) prevalecem. O
**gerador** sorteia o DNA base a partir de uma seed, em modo Free ou Guided
(pelas características, opcionalmente dentro de uma família: Pad, Lead, Bass
ou Textures), respeitando os locks por dimensão.

## Stack resumido

- **Linguagem**: C++20, CMake ≥ 3.22 com presets (Ninja).
- **Plugin**: JUCE 9.0.7, licença AGPLv3 (submódulo `external/JUCE`).
- **Núcleo**: C++ puro + nlohmann/json 3.12.0 (submódulo `external/json`).
- **Testes**: Catch2 v3.16.1 (submódulo `external/Catch2`) + `pluginval`.
- **Plataforma**: desenvolvimento e testes no Ubuntu; build Windows ainda não
  configurado.

## Padrão arquitetural vigente

Regra de negócio, estruturas de dados e DSP ficam no **núcleo**
(`src/core`), que não depende de JUCE e é testado sem host. O **plugin**
(`src/plugin`) liga o núcleo ao JUCE: MIDI, buffers, parâmetros do host,
estado e interface. Ver [`architecture/overview.md`](./architecture/overview.md).

## Domínios principais

| Domínio          | Foco                                                     | Doc |
| ---------------- | -------------------------------------------------------- | --- |
| Parâmetros e DNA | Macros do host, Timbre DNA, Influence Map, overrides     | [`specs/parametros-e-dna.md`](./specs/parametros-e-dna.md) |
| Determinismo     | PRNG e sequências por subsistema                         | [`specs/determinismo.md`](./specs/determinismo.md) |
| Grafo            | Formato, catálogo de nodes, template do MVP, validação   | [`specs/grafo.md`](./specs/grafo.md) |
| Geração          | Seed → DNA (Free/Guided, famílias), locks, estado gerado  | [`specs/geracao.md`](./specs/geracao.md) |
| Architect        | DNA → parâmetros do template, características ao vivo     | [`specs/architect.md`](./specs/architect.md) |
| Preset e estado  | JSON do preset, carga, erros, estado salvo pelo DAW      | [`specs/preset-e-estado.md`](./specs/preset-e-estado.md) |
| Motor de áudio   | Vozes, nodes, modulação, troca de instrumento, tempo real | [`specs/motor-de-audio.md`](./specs/motor-de-audio.md) |
| Espectro         | Análise FFT da saída, curva ao vivo, espectrograma, paleta | [`specs/espectro.md`](./specs/espectro.md) |
| Interface        | Editor preto e dourado, painel técnico, teclado na tela  | [`specs/interface.md`](./specs/interface.md) |

## Restrições de produto que valem para código novo

- A interface é **minimalista, em preto e dourado**; a visualização espectral
  é a exceção e usa sua própria paleta (definida na visão).
- A thread de áudio não aloca memória nem bloqueia (ver
  [`specs/motor-de-audio.md`](./specs/motor-de-audio.md)).
- Só as macros são parâmetros do host; parâmetros internos do grafo nunca são
  expostos ao DAW.
- Carregar um preset nunca regenera a partir da seed.

## Glossário

| Termo | Significado |
| ----- | ----------- |
| Característica | Controle de alto nível (8 no MVP), valor 0–1; cada uma é uma macro do host |
| Macro | Parâmetro exposto ao host: as 8 características + `master` (dB) |
| Timbre DNA | 18 campos em [0, 1], agrupados em 8 dimensões |
| DNA base / efetivo | Base = gerado e salvo; efetivo = base + influências das macros |
| `macrosAtGeneration` (c0) | Valores das macros no momento da geração; referência das influências |
| Influence Map | Lista (característica, campo do DNA, peso) |
| Lock | Dimensão do DNA preservada em regenerações |
| Free / Guided | Modos de geração: DNA sorteado livre, ou em torno do alvo das características |
| Família | Pad, Lead, Bass ou Textures: faixa por campo do DNA dentro da qual o Guided sorteia |
| Architect | Função que traduz o DNA efetivo em valores de parâmetro do template |
| Override | Valor de parâmetro de node definido manualmente; prevalece sobre as macros |
| Template do MVP | Grafo de topologia fixa (subtrativa + FM simples) |
| Subsistema | Nome estável (ex.: `dna.harmonic`) que identifica uma sequência do PRNG |
| Voz | Instância de uma nota tocando o grafo; até 32 |
| VCA | Envelope ligado a `amp.gain`: multiplica o ganho e define o fim da voz |
| Grafo tocado | Grafo do estado com os overrides aplicados (`playedGraph()`) |

## Referências

- Visão e roadmap: [`Timbre_Lab_Development.md`](../../Timbre_Lab_Development.md)
- Instruções de build: [`README.md`](../../README.md)
- Núcleo: [`src/core/`](../../src/core/)
- Plugin: [`src/plugin/`](../../src/plugin/)
- Testes: [`tests/`](../../tests/)
