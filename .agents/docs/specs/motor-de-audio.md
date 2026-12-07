# Motor de áudio

## Objetivo

Descrever como o motor (`dsp::Engine`) executa o grafo do instrumento: vozes,
comportamento de cada tipo de node, modulação, troca de instrumento e as
regras de tempo real.

## Audiência

- **Devs do núcleo** — quem mexer no DSP ou acrescentar tipos de node.
- **Assistentes/agentes IA** — contrato sonoro que os testes verificam.

---

## API e threads

| Método | Thread | Efeito |
|--------|--------|--------|
| `prepare(taxa, bloco)` | mensagens | Configura a taxa; para todas as vozes |
| `loadInstrument(grafo, polifonia)` | mensagens | Troca de instrumento: vozes ativas fazem fade-out de 30 ms |
| `updateParameters(grafo)` | mensagens | Novos valores de parâmetro aplicados às vozes ativas com rampa de 20 ms (os `amount` de modulação mudam sem rampa); topologia diferente é tratada como `loadInstrument` |
| `setMasterDb(dB)` | qualquer | Ganho de saída, rampa de 20 ms |
| `process(L, R, n, eventos)` | áudio | Renderiza n amostras (qualquer tamanho) aplicando `NoteEvent` no offset de cada um |
| `activeVoiceCount()` | qualquer | Vozes soando (inclui release e fade) |

O grafo é **compilado fora da thread de áudio** num programa imutável e
publicado por ponteiro atômico. O áudio só lê; programas antigos são liberados
pela thread de mensagens quando nenhuma voz os usa mais (ids crescentes).
`process` não aloca nem bloqueia.

## Vozes

- 12-TET, nota 69 = 440 Hz. Até 32 vozes pré-alocadas; polifonia efetiva em
  [1, 32].
- **Velocity**: ganho da voz = (velocity/127)²; velocity 0 = note off.
- **Roubo**: com a polifonia cheia, a nota nova rouba a voz mais antiga entre as
  que estão em release; se nenhuma está, a mais antiga. A voz roubada faz
  fade-out de 5 ms e então toca a nota nova. Note off da nota pendente cancela
  a nota.
- **Retrigger**: note on de uma nota que já soa reinicia os envelopes a partir
  do nível atual, sem nova voz e sem zerar fases.
- **Fim da voz**: quando todos os envelopes ligados a `amp.gain` (VCA) terminam
  o release. Sem envelope VCA, o note off faz fade-out de 5 ms.
- Na nota: fases de osciladores, FM e LFO em 0; estados de filtro zerados;
  ruído com semente pela voz e nota.
- **Saída**: soma das vozes × −12 dB de headroom × `master`. Sem limitador.

## Nodes

| Tipo | Comportamento |
|------|---------------|
| `oscillator` | `wave` arredondado: 0 saw, 1 square (ambos com polyBLEP), 2 triangle, 3 sine; frequência = nota · 2^`octave` · 2^(`detune`/1200); saída × `level` |
| `fmOperator` | Senoide em nota · `ratio`; saída = `level` · sin(2πφ + `index` · entrada) — a entrada `phase` é o sinal do modulador |
| `noise` | Branco por voz (xorshift), passa-baixa de 1 polo com corte 200 Hz · (Nyquist/200)^`color`; `color` 1 = sem filtro; × `level` |
| `mixer` | Soma das entradas |
| `filter` | SVF (TPT) 12 dB/oit; `mode` 0 LP, 1 BP (pico 0 dB), 2 HP; cutoff limitado a [20 Hz, 0,45 · taxa]; Q = 0,5 · 40^`resonance` |
| `amp` | Entrada × ganho (com VCA) × ganho de velocity; posição estéreo = `spread` × lado, lado alternando a cada nota; panorama de potência constante (centro idêntico em L e R) |
| `envelope` | ADSR 0–1: ataque linear em `attack` s; decay e release exponenciais que completam −60 dB do trecho em `decay`/`release` s |
| `lfo` | −1 a 1; `shape` 0 sine, 1 triangle, 2 square, 3 saw; `rate` Hz |
| `output` | Sinal da voz |

Valores fora da faixa do catálogo são limitados ao compilar o grafo.
Parâmetros inteiros (`wave`, `mode`, `shape`) são arredondados.

## Modulação

Conexão `mod` com `amount` a e fonte s (envelope 0–1, LFO −1 a 1; amount 0 é
ignorado):

- **Regra geral (aditiva)**: `v = desnorm( clamp01( norm(base) + Σ aᵢ·sᵢ ) )`;
  `norm` é linear na faixa do catálogo, exceto `filter.cutoff` e `lfo.rate`
  (logarítmicos). Funções públicas em `dsp/Modulation.h`.
- **VCA**: envelope em `amp.gain` multiplica: `gain · Π (1 − aᵢ + aᵢ·envᵢ)`.

Ordem de execução por voz: envelopes e LFOs primeiro, depois os nodes de áudio
em ordem topológica.

## Referências

- [`src/core/include/timbrelab/dsp/Engine.h`](../../../src/core/include/timbrelab/dsp/Engine.h), [`src/core/dsp/Engine.cpp`](../../../src/core/dsp/Engine.cpp)
- [`src/core/include/timbrelab/dsp/Modulation.h`](../../../src/core/include/timbrelab/dsp/Modulation.h), [`src/core/dsp/Modulation.cpp`](../../../src/core/dsp/Modulation.cpp)
- Testes: [`tests/core/dsp/`](../../../tests/core/dsp/)
