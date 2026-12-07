# Spec — Instrumento básico (motor DSP, MIDI, polifonia, edição e teclado)

**Status:** Fase 4 — consolidação (Fase 3 aprovada pelo dev, verificação manual ok)
**Base:** `Timbre_Lab_Development.md` (Fase 1 do roadmap; seções 6.4, 7.4,
8.1), `.agents/docs/` (contrato de dados implementado)

## Objetivo

Fazer o Timbre Lab produzir som: executar o grafo do instrumento (template do
MVP) com polifonia a partir de MIDI, permitir editar os parâmetros dos nodes
por um painel técnico simples e tocar pelo teclado na tela, em uma interface
minimalista preta e dourada.

## Escopo

**Entra:**

1. Motor DSP em C++ puro (sem JUCE), testável sem host: os 9 tipos de node do
   catálogo do MVP, modulação, vozes, polifonia e roubo de voz.
2. Eventos MIDI com precisão de amostra: note on, note off.
3. Velocity → volume; `master` → ganho de saída.
4. Troca de instrumento (estado restaurado) com fade-out das vozes ativas;
   edição de parâmetros aplicada às notas que estão soando.
5. Processor: ligação do motor ao JUCE, MIDI do host + teclado na tela,
   overrides editados pelo painel técnico.
6. Editor: painel técnico (parâmetros dos nodes), teclado na tela, `master`;
   estilo preto e dourado.

**Fica de fora:**

- Architect (macros e DNA → parâmetros) — as 8 características continuam
  parâmetros do host, mas ainda não alteram o som.
- Pitch bend, mod wheel, sustain (CC64), aftertouch, MPE, modo mono/legato/
  glide, CCs de "all notes off".
- Efeitos, visualização espectral, adicionar/remover/reconectar nodes.
- Limitador ou soft clip na saída; oversampling.
- Limite de custo de CPU; medição de desempenho automatizada.

## Permissões

Não se aplica: plugin local, usuário único.

## Definições

### D1. Onde mora

Motor no núcleo (`timbrelab_core`), namespace `timbrelab::dsp`, headers em
`src/core/include/timbrelab/dsp/`. O plugin só converte MIDI/buffers do JUCE
para o motor.

### D2. Afinação e vozes

- Afinação igual de 12 notas, nota MIDI 69 = 440 Hz.
- Polifonia = `performance.polyphony` do estado, limitada a [1, 32]
  (32 vozes pré-alocadas).
- Nota nova com todas as vozes ocupadas: rouba a voz **mais antiga**, dando
  preferência a vozes em release (a mais antiga entre elas). A voz roubada faz
  fade-out de 5 ms antes de iniciar a nota nova.
- Note on de uma nota que já está soando reutiliza a mesma voz (retrigger).
- Velocity: ganho da voz = (velocity / 127)².
- Mix das vozes com headroom fixo de −12 dB; `master` (dB) aplicado em
  seguida, com suavização de 20 ms.

### D3. Nodes (por voz)

| Tipo | Comportamento |
|------|---------------|
| `oscillator` | Forma = `wave` arredondado (0 saw, 1 square, 2 triangle, 3 sine); frequência = nota · 2^`octave` · 2^(`detune`/1200); saída = `level` · forma; saw e square com polyBLEP; fase 0 no note on |
| `fmOperator` | Senoide; frequência = nota · `ratio`; saída = `level` · sin(2πφ + `index` · entrada `phase`); fase 0 no note on |
| `noise` | Ruído branco · `level`, colorido por passa-baixa de 1 polo: `color` 1 = branco (sem filtro), 0 = corte em 200 Hz, exponencial entre os dois |
| `mixer` | Soma das entradas |
| `filter` | SVF (TPT) 12 dB/oitava; `mode` arredondado: 0 LP, 1 BP, 2 HP; `cutoff` limitado a [20 Hz, 0,45 · taxa]; `resonance` 0–1 → Q 0,5–20 (exponencial) |
| `amp` | Saída = entrada · `gain` (ver D4) · ganho de velocity; panorama estéreo de potência constante na posição ±`spread`, alternando o sinal a cada nota nova |
| `envelope` | ADSR unipolar (0–1): ataque linear em `attack` s; decay e release exponenciais que completam 99,9 % (−60 dB) do trecho em `decay`/`release` s |
| `lfo` | Bipolar (−1 a 1); `shape` arredondado: 0 sine, 1 triangle, 2 square, 3 saw; `rate` Hz; fase reiniciada no note on |
| `output` | Soma das vozes em estéreo |

Parâmetros fora da faixa do catálogo (ex.: override) são limitados à faixa ao
entrar no motor.

### D4. Modulação

Para uma conexão `mod` com `amount` a e fonte s (envelope 0–1, LFO −1 a 1):

- Regra geral, aditiva no valor normalizado do parâmetro:
  `v = desnorm( clamp01( norm(base) + a · s ) )`.
  `norm` é linear na faixa do catálogo, exceto `filter.cutoff` e `lfo.rate`,
  que são logarítmicos.
- Exceção (VCA): envelope em `amp.gain` é multiplicativo:
  `gain_ef = gain · Π (1 − a + a · env)`.

Várias modulações no mesmo parâmetro somam (regra geral) ou multiplicam (VCA).

### D5. Troca de instrumento e edição

- **Carregar instrumento** (estado restaurado pelo DAW / preset): as vozes
  ativas fazem fade-out linear de 30 ms; notas novas usam o novo grafo.
- **Atualizar parâmetros** (override editado/removido): aplica às vozes que
  estão soando, com suavização de 20 ms, sem cortar nem reiniciar vozes.
- A thread de áudio não aloca memória nem bloqueia: o grafo novo é preparado
  fora dela e entregue sem lock.

### D6. Processor

- MIDI do host e do teclado na tela entram no mesmo caminho.
- Grafo tocado = `applyOverrides(state.graph, overrides)`.
- `setParameterOverride(node, param, value)` grava o override no estado e
  atualiza o motor; `resetParameterOverride(node, param)` remove. Node ou
  parâmetro inexistente no grafo: ignorado, retorna `false`.

### D7. Editor

- Paleta: fundo preto, elementos e texto em dourado; minimalista.
- Teclado na tela: mouse (velocity pela altura do clique) e teclado do
  computador (mapeamento padrão do JUCE a partir de `A`; `Z`/`X` descem/sobem
  a oitava; velocity 100). Presente no Standalone e no VST3.
- Painel técnico: um controle por parâmetro de cada node do grafo atual, na
  faixa do catálogo, agrupado por node; mover = override; duplo clique =
  remove o override (volta ao valor calculado). Parâmetro com override tem
  indicação visual.
- Janela de 900×600, redimensionável.
- `master` visível; as 8 características **não** aparecem no editor enquanto
  não tiverem efeito (continuam parâmetros do host).

## Critérios de aceite

Salvo indicação, medidos no motor (sem host) a 48 kHz, com grafos derivados do
template.

- **CA-1** Oscilador sine na nota 69 produz fundamental de 440 Hz (±0,5 %) a
  44,1, 48 e 96 kHz; `octave` +1 → 880 Hz; `detune` +100 cents → 466,16 Hz.
- **CA-2** Formas de onda: sine só fundamental (harmônicos < −60 dB); square
  sem harmônicos pares (2f < −40 dB) e com 3f ≈ 1/3; saw com 2f ≈ 1/2 e
  3f ≈ 1/3 (±1 dB); triangle sem pares e com 3f ≈ 1/9 (±1 dB).
- **CA-3** Saw na nota 100 (2637 Hz) tem a componente aliasada em 21,63 kHz
  ≤ −30 dB relativa à fundamental.
- **CA-4** FM: com `index` 0 o carrier é senoide pura; com `index` > 0 e
  `ratio` do modulador 1,41 há energia em fc + fm ≥ −30 dB relativa à
  fundamental, ausente (< −80 dB) com `index` 0.
- **CA-5** Noise com `color` 0 tem menos energia acima de 5 kHz que com
  `color` 1 (≥ 20 dB de diferença).
- **CA-6** Filtro, cutoff 1000 Hz: com `resonance` 0, LP atenua 4 kHz ≥ 20 dB
  e passa 250 Hz (±3 dB), e HP atenua 250 Hz ≥ 20 dB e passa 4 kHz (±3 dB);
  com `resonance` 0,5, BP atenua 250 Hz e 4 kHz ≥ 10 dB em relação a 1 kHz.
- **CA-7** Envelope: pico do ataque em `attack` (±5 ms); nível de sustain
  atingido (±1 dB) após `decay`; após note off, sinal ≤ −60 dB do nível de
  sustain ao fim de `release`.
- **CA-8** Modulação segue D4: regra aditiva normalizada (linear e
  logarítmica), limite em [0, 1] e regra multiplicativa de `amp.gain`.
- **CA-9** Velocity: amplitude da nota com velocity 64 = (64/127)² da nota com
  127 (±1 %).
- **CA-10** `master` −6 dB reduz a amplitude para 0,501 (±1 %) após 20 ms.
- **CA-11** `spread` 0: canais L e R idênticos; `spread` 1: canais diferem, e
  duas notas seguidas ficam em lados opostos.
- **CA-12** Com polifonia N, a nota N+1 rouba a voz mais antiga (silencia em
  ≤ 10 ms) e as demais continuam; havendo voz em release, ela é roubada
  primeiro.
- **CA-13** Note on de nota que já soa não ocupa uma segunda voz.
- **CA-14** Sem notas, a saída é exatamente zero; após note off e `release`,
  nenhuma voz fica ativa e a saída volta a zero.
- **CA-15** Note on no offset k de um bloco: saída zero antes de k e não nula
  até k + 5 amostras.
- **CA-16** Carregar instrumento com vozes ativas: elas chegam a zero em
  ≤ 30 ms; nota nova soa com o grafo novo.
- **CA-17** Atualizar parâmetro com nota soando muda o som dessa nota sem
  silenciá-la nem reiniciar o envelope.
- **CA-18** O processamento de áudio (render com eventos de nota) não aloca
  memória.
- **CA-19** Parâmetros extremos (cutoff máximo e mínimo, `resonance` 1, `index`
  10, 32 vozes) nunca produzem NaN/Inf nem amostras com módulo > 16.
- **CA-20** Processor: nota do teclado na tela ou do MIDI do host gera áudio
  não nulo no `processBlock`.
- **CA-21** Processor: `setParameterOverride` grava o override no estado e
  altera o som; `resetParameterOverride` remove; o override sobrevive a
  salvar/restaurar o estado; node/parâmetro inexistente retorna `false` sem
  alterar o estado.
- **CA-22** Editor: contém o teclado na tela e um controle por parâmetro de
  cada node do grafo; mover um controle grava o override correspondente; não
  há controle das 8 características.
- **CA-23** Editor: cor de fundo preta e cor de destaque/texto dourada.

## Casos-limite

- Polifonia 1: toda nota nova rouba a anterior (CA-12).
- Note off de nota que não está soando: ignorado.
- Note on com velocity 0: tratado como note off (convenção MIDI).
- Taxa de amostragem muda (`prepareToPlay`): vozes param, motor reconfigurado.
- Bloco de tamanho 0 ou maior que o preparado: o processor divide em blocos
  suportados.
- Override fora da faixa: limitado no motor (D3), estado guarda o valor bruto.

## Comportamento de erro

| Situação | Resultado |
|----------|-----------|
| Override de node/parâmetro inexistente | Ignorado, retorna `false` (CA-21) |
| Valor fora da faixa no grafo | Limitado à faixa no motor |
| Mais notas que vozes | Roubo de voz (CA-12) |
| Parâmetros extremos | Saída finita e limitada (CA-19) |

## Decisões

| # | Decisão | Origem |
|---|---------|--------|
| 1 | Painel técnico simples nesta fase; edições viram overrides | dev |
| 2 | Roubo de voz: mais antiga, preferindo vozes em release | dev |
| 3 | Velocity afeta só o volume | dev |
| 4 | Teclado na tela no editor, Standalone e VST3 | dev |
| 5 | Interface minimalista preta e dourada | dev |
| 6 | Motor no núcleo, namespace `timbrelab::dsp` (D1) | dev |
| 7 | Máximo de 32 vozes; polifonia limitada a [1, 32] | dev |
| 8 | Fade de 5 ms na voz roubada; retrigger reutiliza a voz | dev |
| 9 | Curva de velocity (v/127)² | dev |
| 10 | Headroom fixo de −12 dB no mix; sem limitador | dev |
| 11 | Suavização de 20 ms para `master` e edição de parâmetros | dev |
| 12 | Comportamento de cada node (D3): polyBLEP, SVF, Q 0,5–20, ADSR com ataque linear e decay/release exponenciais, cor do ruído, fases em 0 | dev |
| 13 | Regra de modulação aditiva normalizada; cutoff e rate logarítmicos; VCA multiplicativo em `amp.gain` (D4) | dev |
| 14 | `spread` alterna ±posição a cada nota, panorama de potência constante | dev |
| 15 | Fade de 30 ms ao carregar instrumento (item ⚠ da visão, seção 7.4) | dev |
| 16 | Velocity 0 = note off; teclas do computador com velocity 100; `Z`/`X` mudam a oitava | dev |
| 17 | Características ocultas no editor até terem efeito | dev |
| 18 | Pitch bend, mod wheel, sustain e afins fora desta fase | dev |
| 19 | Janela do editor 900×600, redimensionável | dev |
| 20 | CA-6: passa-banda medido com `resonance` 0,5 (com Q 0,5 a atenuação teórica a 250 Hz é ~6,5 dB) — correção descoberta na Fase 2 | dev |
| 21 | Fim da voz: quando os envelopes ligados a `amp.gain` (VCA) terminam o release; os demais envelopes não seguram a voz. Sem envelope VCA, a voz faz fade de 5 ms no note off — divergência da Fase 3 | dev |
| 22 | Retrigger reinicia os envelopes a partir do nível atual e mantém a fase dos osciladores (sem clique) — divergência da Fase 3 | dev |
| 23 | Note off da nota que aguarda uma voz roubada cancela a nota pendente; com todas as vozes já em roubo, a nota nova substitui a pendente da mais antiga — divergência da Fase 3 | dev |
| 24 | Saída `BP` do filtro normalizada (pico em 0 dB); LP e HP com pico Q na ressonância — divergência da Fase 3 | dev |
| 25 | Ruído: gerador por voz (semente pela voz e nota), corte = 200 Hz · (Nyquist/200)^`color` — divergência da Fase 3 | dev |
| 26 | Editor: `wave`, `octave`, `mode` e `shape` em passos inteiros com nomes (Saw/Square/Tri/Sine, LP/BP/HP); knobs de cutoff e rate com escala não linear; override marcado com "•" e arco dourado pleno — divergência da Fase 3 | dev |
| 27 | Saída mono: o motor renderiza em estéreo e só o canal esquerdo é usado; bloco maior que o preparado é dividido — divergência da Fase 3 | dev |

## CA → teste(s)

| CA | Teste(s) |
|----|----------|
| CA-1 | `tests/core/dsp/OscillatorTests.cpp` — oscilador soa na afinação da nota com octave e detune em qualquer taxa de amostragem |
| CA-2 | `tests/core/dsp/OscillatorTests.cpp` — formas de onda têm o conteúdo harmônico esperado |
| CA-3 | `tests/core/dsp/OscillatorTests.cpp` — saw em nota aguda tem aliasing atenuado |
| CA-4 | `tests/core/dsp/SourceTests.cpp` — operador FM gera bandas laterais inarmônicas só com índice maior que zero |
| CA-5 | `tests/core/dsp/SourceTests.cpp` — cor do ruído controla a energia em altas frequências |
| CA-6 | `tests/core/dsp/FilterEnvelopeTests.cpp` — filtro passa-baixa, passa-alta e passa-banda atenuam fora da banda |
| CA-7 | `tests/core/dsp/FilterEnvelopeTests.cpp` — envelope de amplitude segue ataque, decay, sustain e release |
| CA-8 | `tests/core/dsp/ModulationTests.cpp` — modulação aditiva desloca o valor normalizado, linear ou logarítmico, limitado à faixa; envelope em amp.gain modula de forma multiplicativa |
| CA-9 | `tests/core/dsp/VoiceTests.cpp` — velocity escala o volume pela curva quadrática |
| CA-10 | `tests/core/dsp/VoiceTests.cpp` — master em dB ajusta o ganho de saída |
| CA-11 | `tests/core/dsp/VoiceTests.cpp` — spread zero mantém o centro e spread máximo alterna os lados por nota |
| CA-12 | `tests/core/dsp/VoiceTests.cpp` — nota além da polifonia rouba a voz mais antiga, preferindo vozes em release |
| CA-13 | `tests/core/dsp/VoiceTests.cpp` — note on de nota que já soa não ocupa outra voz |
| CA-14 | `tests/core/dsp/VoiceTests.cpp` — sem notas a saída é zero e após o release nenhuma voz fica ativa |
| CA-15 | `tests/core/dsp/VoiceTests.cpp` — note on respeita o offset dentro do bloco |
| CA-16 | `tests/core/dsp/InstrumentChangeTests.cpp` — carregar instrumento silencia as vozes ativas em até 30 ms e notas novas usam o grafo novo |
| CA-17 | `tests/core/dsp/InstrumentChangeTests.cpp` — atualizar parâmetros muda a nota que está soando sem silenciá-la nem reiniciar o envelope |
| CA-18 | `tests/core/dsp/RealtimeTests.cpp` — processamento de áudio com eventos de nota não aloca memória |
| CA-19 | `tests/core/dsp/RealtimeTests.cpp` — parâmetros extremos nunca produzem NaN, infinito ou amostras fora de ±16 |
| CA-20 | `tests/plugin/ProcessorAudioTests.cpp` — nota do teclado na tela ou do MIDI do host gera áudio |
| CA-21 | `tests/plugin/ProcessorAudioTests.cpp` — override de parâmetro pelo processor altera o som, persiste no estado e pode ser removido |
| CA-22 | `tests/plugin/EditorTests.cpp` — editor tem teclado na tela e um controle por parâmetro de node, sem as características |
| CA-23 | `tests/plugin/EditorTests.cpp` — editor usa fundo preto e destaque dourado |
