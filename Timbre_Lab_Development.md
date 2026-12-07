# Timbre Lab --- Documento de Desenvolvimento

**Nome provisório:** Timbre Lab\
**Conceito:** Generative Instrument Engine\
**Tipo:** Instrumento virtual / plugin VST3\
**Status:** Especificação conceitual e técnica inicial\
**Versão do documento:** 0.2\
**Data:** 07/12/2026

> Convenção: itens marcados com **⚠ proposta** foram sugeridos durante a
> revisão e ainda aguardam confirmação. Tudo o que não tem a marca é
> decisão confirmada ou texto original da visão.

------------------------------------------------------------------------

## 1. Visão do projeto

O Timbre Lab é um instrumento virtual cujo núcleo é um sistema
generativo capaz de construir timbres e instrumentos a partir de
características sonoras, parâmetros e seeds determinísticas.

O usuário não precisa construir um sintetizador do zero. Pode gerar
rapidamente um instrumento simples --- por exemplo, um pad --- e fazer
poucas alterações. Também pode investir bastante tempo refinando um som
complexo, como um synth angelical com tensão, até transformá-lo em um
instrumento muito particular.

A profundidade é opcional: o mesmo motor deve atender tanto à criação
rápida quanto ao sound design detalhado.

### Princípios fundamentais

1.  **Geração antes da edição:** o algoritmo cria uma primeira
    interpretação sonora; o usuário pode aceitá-la ou refiná-la.
2.  **Profundidade opcional:** gerar e usar um instrumento deve ser
    rápido; a edição avançada nunca deve ser obrigatória.
3.  **Controle manual completo:** o usuário pode acessar e modificar os
    parâmetros técnicos e a arquitetura do instrumento.
4.  **Identidade reproduzível:** seeds, versões do gerador e dados do
    instrumento devem permitir recuperar os resultados.
5.  **Edição não destrutiva:** preservar a geração original e registrar
    alterações feitas pelo usuário.
6.  **Representação visual significativa:** o espectro é uma parte
    central da interface e comunica tanto a identidade espectral quanto
    a influência dos controles.
7.  **Arquitetura extensível:** permitir diferentes técnicas de síntese
    e futuras combinações, sem exigir que todas estejam no primeiro
    protótipo.

------------------------------------------------------------------------

## 2. Experiência principal do usuário

O fluxo não é baseado em prompts ou em uma conversa com uma IA. A
criação acontece por meio de controles visuais, características sonoras,
seleção de famílias, geração e edição.

### 2.1 Criar um instrumento complexo

Exemplo: "Quero um synth angelical que gere um pouco de tensão".

1.  Abrir o Timbre Lab.
2.  Selecionar uma família ou iniciar uma geração orientada por
    características.
3.  Ajustar as características desejadas nos controles da interface.
4.  Gerar o instrumento.
5.  Tocar e avaliar o resultado.
6.  Refinar o timbre usando knobs, interação com o espectro e controles
    técnicos.
7.  Salvar o instrumento quando estiver satisfeito.

O usuário pode passar bastante tempo nessa experiência. O algoritmo deve
preservar as características que o usuário deseja manter (via **Lock**,
seção 6.5) enquanto permite explorar outras.

### 2.2 Criar um instrumento rapidamente

Exemplo: "Preciso de um pad qualquer".

1.  Selecionar Pad.
2.  Solicitar uma geração.
3.  Tocar o resultado.
4.  Fazer poucas alterações, se necessário.
5.  Salvar ou usar imediatamente.

O fluxo rápido não deve ser prejudicado pela existência de recursos
avançados.

### 2.3 Modos de geração

O motor deve suportar três possibilidades:

-   **Free Generation:** geração sem uma família ou intenção muito
    restritiva. O DNA é sorteado sem alvos.
-   **Guided Generation:** geração orientada por família e
    características escolhidas pelo usuário. Família e características
    definem alvos e faixas para o DNA; a seed sorteia dentro delas.
-   **Hybrid Generation:** combinação de características, identidades ou
    estruturas de instrumentos existentes. **Fora do MVP.**

Esses modos devem alimentar o mesmo núcleo de geração, com diferentes
restrições e entradas, em vez de serem implementações completamente
separadas.

------------------------------------------------------------------------

## 3. Interface e organização funcional

A interface deve apresentar o instrumento de maneira visual e direta,
sem obrigar o usuário a pensar inicialmente em osciladores, filtros ou
roteamentos.

### 3.0 Identidade visual

-   Estilo **minimalista**.
-   Paleta da interface: **preto e dourado**.
-   Exceção: a visualização espectral mantém sua própria paleta (seção
    4.1). As camadas de influência sobre o espectro seguem a regra de
    forma/textura da seção 4.1.

### 3.1 Áreas principais

#### A. Identidade e geração

Elementos previstos:

-   Seed.
-   Família ou categoria sonora.
-   Controles de características (lista do MVP na seção 5.1).
-   Randomize / Generate.
-   Lock por dimensão do Timbre DNA.
-   Preset.
-   Undo / Redo.
-   Comparação A/B.

#### B. Visualização espectral

É o centro visual da experiência. Deve mostrar o áudio real e também
comunicar a influência dos parâmetros.

#### C. Refinamento

Controles de caráter e ferramentas de edição para transformar o
instrumento gerado.

#### D. Arquitetura técnica

Uma visualização avançada do grafo de síntese, permitindo inspecionar e
editar nodes, conexões, modulações e parâmetros internos. No MVP, como a
topologia é fixa (seção 6.4), essa área edita parâmetros dos nodes, sem
adicionar, remover ou reconectar nodes.

O usuário pode permanecer na experiência simples ou abrir a edição
técnica quando desejar.

------------------------------------------------------------------------

## 4. Especificação da visualização espectral

### Decisões confirmadas

  Aspecto             Decisão
  ------------------- ----------------------------------------------
  Atualização         Live
  Interação           Combined: controles e espectro (pós-MVP)
  Evolução temporal   Dynamic
  Interação no MVP    Somente destaque de influência

### 4.1 Duas camadas de significado das cores

As cores terão dois papéis simultâneos.

**Spectral Identity**

As cores representam a distribuição de frequências no espectro. A
convenção visual deve facilitar a leitura de graves, médios e agudos.

Uma paleta inicial possível:

-   Violeta: graves.
-   Azul: grave-médios.
-   Ciano: médios.
-   Verde: médio-agudos.
-   Amarelo: agudos.
-   Laranja/vermelho: agudos superiores.

Essa paleta é uma convenção visual do produto, não uma propriedade
física universal do áudio. A frequência continua sendo determinada pelo
eixo horizontal.

**Parameter Influence**

As cores dos controles identificam quais propriedades ou regiões são
influenciadas por cada parâmetro. Ao selecionar ou manipular um
controle, sua influência deve ser destacada sobre a visualização.

As duas camadas precisam ser visualmente distinguíveis **sem depender só
de matiz**. **⚠ proposta:** a influência usa contorno, hachura ou
preenchimento translúcido (forma/textura), nunca apenas uma cor
diferente sobre o espectro já colorido --- o que também atende usuários
com daltonismo.

### 4.2 Atualização live

A visualização acompanha o áudio em execução e as mudanças produzidas
pelos controles.

Requisitos:

-   Atualizar continuamente enquanto há áudio.
-   Evitar flicker e movimentos visuais excessivamente nervosos.
-   Usar suavização visual sem esconder transientes importantes.
-   Não bloquear nem atrasar a thread de áudio.
-   Separar a análise de áudio da renderização gráfica.

### 4.3 Evolução temporal dinâmica

O espectro deve refletir como o som muda durante a nota.

A visualização inicial deve permitir observar:

-   Ataque.
-   Sustentação.
-   Decaimento.
-   Release.
-   Movimento de harmônicos e ressonâncias.
-   Modulações e mudanças espectrais.

A implementação poderá combinar uma visualização FFT em tempo real com
um espectrograma ou histórico temporal. A forma final de apresentação
será validada com protótipos de interface.

### 4.4 Interação combinada (pós-MVP)

O usuário poderá controlar o instrumento por knobs e também interagir
diretamente com o espectro.

**No MVP**, a interação com o espectro limita-se a **destacar a
influência** do controle selecionado ou em manipulação. A manipulação
direta do espectro fica para fase posterior; o contrato de dados do MVP
não deve impedi-la.

Exemplos futuros:

-   Selecionar uma região espectral.
-   Arrastar uma região para alterar sua intensidade.
-   Ajustar uma concentração de harmônicos.
-   Manipular uma região de ressonância.
-   Selecionar uma área temporal para explorar sua evolução.

A interação direta não deve ser apenas um desenho sobre o gráfico:
precisa traduzir a ação em objetivos ou parâmetros do instrumento e
atualizar o áudio. Isso é um problema inverso (resultado desejado →
parâmetros) e deve ter especificação própria.

### 4.5 Análise real versus influência prevista

O sistema deve distinguir claramente:

1.  **Influência prevista:** regiões e características que um parâmetro
    tende a modificar, conforme seu Influence Map.
2.  **Resultado medido:** o espectro efetivamente produzido e analisado
    pelo DSP.

A interface nunca deve apresentar uma previsão como se fosse uma medição
real.

------------------------------------------------------------------------

## 5. Parameter Influence System

Cada controle deve ter uma identidade visual e uma definição funcional
compartilhada entre interface e algoritmo.

### 5.1 Camadas de parâmetros

O sistema tem três camadas, com fronteiras fixas:

  -----------------------------------------------------------------------------
  Camada                    O que é                        Automatizável no DAW
  ------------------------- ------------------------------ --------------------
  **Características**       Controles de alto nível        Sim (macros fixas)
  (macros)                  (Brightness, Metallic...)

  **Timbre DNA**            Representação interna da       Não
                            identidade sonora (seção 6.2)

  **Parâmetros do grafo**   Valores concretos dos nodes    Não
                            (cutoff, ratio FM, ADSR...)
  -----------------------------------------------------------------------------

Fluxo: **Característica → (Influence Map) → DNA → (Architect) →
parâmetros do grafo**. A interface nunca escreve diretamente no DSP; a
edição técnica manual escreve em parâmetros do grafo como *User
Override* (seção 7.3).

**Características do MVP** --- cada uma é uma macro com ID estável,
exposta ao DAW:

1.  Brightness
2.  Metallic
3.  Attack / Transient
4.  Movement
5.  Warmth
6.  Noise / Air
7.  Width / Detune
8.  Decay / Length

### 5.2 Modelo de automação no DAW

Um plugin VST3 expõe ao host um conjunto **fixo** de parâmetros,
declarado no carregamento. Como cada geração produz parâmetros de grafo
diferentes, o Timbre Lab expõe **somente as macros fixas** (as
características do MVP e um volume master). O gerador
liga dinamicamente cada macro aos parâmetros internos do instrumento
atual; parâmetros internos do grafo não são automatizáveis diretamente.

Requisitos:

-   IDs das macros estáveis entre versões; nunca reutilizar um ID com
    outro significado.
-   Uma nova geração ou preset não altera a lista de parâmetros vista
    pelo host.
-   Valores das macros são salvos no estado do plugin e no preset.

### 5.3 Estrutura conceitual de uma característica

Uma característica deve descrever:

-   ID estável.
-   Nome apresentado.
-   Cor.
-   Valor atual (normalizado 0--1).
-   Curva de resposta.
-   Influence Map.
-   Regras de interação com outras características.
-   Comportamento durante automação (suavização para evitar zipper
    noise).

### 5.4 Influence Map

O Influence Map descreve quais **dimensões do Timbre DNA** são afetadas
por uma característica e com qual intensidade ou comportamento. O alvo é
sempre o DNA, nunca diretamente o grafo: é o Architect que traduz DNA em
parâmetros de nodes.

Influence Maps do MVP (dimensões na seção 6.2; pesos numéricos em
`.agents/specs/contrato-dados.md`):

  Característica       Influência alta                    Influência média/baixa
  -------------------- ---------------------------------- ----------------------------------
  Brightness           Harmonic Structure                 Spectral Evolution (média)
  Metallic             Harmonic Structure (inarmonia),    Noise Component (baixa)
                       Resonance Profile
  Attack / Transient   Transient Character                Noise Component (média)
  Movement             Modulation Behavior                Spectral Evolution (média)
  Warmth               Harmonic Structure (região baixa)  Resonance Profile (baixa)
  Noise / Air          Noise Component                    ---
  Width / Detune       Ensemble                           Modulation Behavior (baixa)
  Decay / Length       Amplitude Shape                    Spectral Evolution (média)

Essas relações não devem ser apenas associações fixas a uma faixa de
frequência. Uma característica pode influenciar diversas propriedades e
regiões ao mesmo tempo.

### 5.5 Geração versus ajuste ao vivo

-   **Na geração**, os valores das características viram alvos/faixas
    para o DNA, e a seed sorteia dentro delas.
-   **Depois da geração**, mover uma macro altera o DNA
    deterministicamente via Influence Map (sem novo sorteio), e o
    Architect recalcula os parâmetros do grafo afetados. Mover a macro
    não troca a topologia nem consome a seed.

### 5.6 Sobreposição de influências

Duas características podem influenciar parcialmente os mesmos alvos sem
serem equivalentes.

Exemplo:

-   Brightness pode aumentar a energia relativa dos harmônicos
    superiores.
-   Metallic pode introduzir ou enfatizar ressonâncias e inarmonicidade,
    também afetando frequências superiores.

O motor precisa preservar a intenção distinta de cada controle e definir
como conflitos ou sobreposições serão resolvidos. Regra do MVP: soma
ponderada dos deslocamentos das macros, limitada a [0, 1] por campo do
DNA.

### 5.7 Separação entre intenção e implementação

A interface não deve conhecer detalhes internos de cada algoritmo DSP.
Ela envia alterações ao sistema de parâmetros. O sistema de influência
traduz essas alterações para o estado do instrumento.

Isso permite trocar ou expandir técnicas de síntese sem reescrever toda
a interface.

------------------------------------------------------------------------

## 6. Arquitetura funcional do motor generativo

### 6.1 Pipeline proposto

1.  **Input Layer:** recebe seed, família, características, modo de
    geração, locks e restrições.
2.  **Timbre DNA Generator:** constrói uma representação estruturada da
    identidade sonora desejada.
3.  **Instrument Architect:** escolhe componentes, parâmetros e conexões
    para materializar essa identidade.
4.  **Instrument Graph:** representa a arquitetura de processamento e
    modulação.
5.  **DSP Engine:** executa o grafo e produz áudio.
6.  **Performance Engine:** trata MIDI, velocity, polifonia e
    articulações.
7.  **Spectral Analyzer:** analisa o áudio produzido.
8.  **Visualization Engine:** apresenta espectro, evolução temporal e
    mapas de influência.
9.  **Refinement Engine:** processa alterações do usuário e regeneração
    localizada.

### 6.2 Timbre DNA

O DNA é uma representação interna da identidade sonora, não o áudio
final nem um preset fechado. Cada dimensão é um pequeno conjunto de
valores escalares normalizados; o detalhamento vai para o contrato de
dados (seção 14).

Dimensões do MVP:

  Dimensão              Descreve
  --------------------- ------------------------------------------------------
  Harmonic Structure    Inclinação espectral, inarmonicidade, par/ímpar
  Spectral Evolution    Como o conteúdo espectral muda ao longo da nota
  Transient Character   Ataque: suave ↔ percussivo, ruído de ataque
  Amplitude Shape       Decaimento, sustentação e release
  Resonance Profile     Ressonâncias: quantidade, intensidade, posição
  Noise Component       Quantidade e coloração do ruído
  Modulation Behavior   Profundidade e velocidade de modulações (LFO, drift)
  Ensemble              Detune entre osciladores, largura estéreo

Fora do MVP: **Pitch Behavior** e **Dynamic Response** (no MVP, a
resposta à velocity é um mapeamento fixo do template).

O conjunto definitivo deve ser testado e refinado. Evitar criar dezenas
de dimensões sem comprovar sua utilidade.

O DNA deve permitir:

-   Gerar uma arquitetura.
-   Comparar instrumentos.
-   Fazer mutações.
-   Recombinar características.
-   Preservar características durante regenerações (Lock).

### 6.3 Instrument Architect

O Architect transforma o DNA em uma estrutura técnica.

Responsabilidades:

**Component Selection** - Escolher técnicas e componentes disponíveis. -
Respeitar família, características e restrições. - Permitir combinações
de técnicas.

**Parameter Generation** - Definir valores de osciladores, filtros,
envelopes, modulações, ressonadores e demais componentes.

**Connection Generation** - Criar conexões de áudio e modulação. -
Validar compatibilidade entre nodes. - Evitar ciclos inválidos ou
estruturas que não possam ser executadas.

**No MVP**, o Architect trabalha sobre um **template fixo** (seção 6.4):
faz Parameter Generation e decide quais nodes do template ficam ativos
(ex.: nível zero do FM ou do noise). Component Selection e Connection
Generation livres ficam para a Fase 6.

Não limitar o sistema a receitas fixas por família. "Brass" não deve
significar obrigatoriamente uma combinação única de saw e filtro.

### 6.4 Instrument Graph

O instrumento deve ser representado por um grafo de nodes e conexões.

Tipos de nodes possíveis:

-   Oscillator.
-   Wavetable.
-   Noise Generator.
-   FM Operator.
-   Filter.
-   Envelope.
-   LFO.
-   Resonator.
-   Waveshaper / Distortion.
-   Mixer.
-   Output.

O grafo é a estrutura real do instrumento e também a base da edição
técnica manual.

**Template do MVP** --- topologia fixa, subtrativa com FM simples. O
formato serializado do grafo já é genérico (lista de nodes + conexões),
para que grafos livres no futuro não exijam novo formato de preset.

Template:

    Osc A (saw/square/tri/sine) ──┐
    Osc B (saw/square/tri/sine) ──┼─► Mixer ─► Filter (LP/BP/HP + res) ─► Amp ─► Output
    FM: Op Mod ─► Op Carrier ─────┤
    Noise ────────────────────────┘

    Modulação: Env Amp, Env Filter, Env FM (índice), LFO 1, LFO 2
    Ensemble: detune entre Osc A/B e espalhamento estéreo

O par FM (ratio livre, inclusive não inteiro, e índice com envelope) é
o que permite timbres metálicos/inarmônicos no MVP.

### 6.5 Refinement Engine

O Refinement Engine permite:

-   Alterar parâmetros de caráter.
-   Editar diretamente parâmetros DSP.
-   Regenerar partes selecionadas.
-   Preservar partes bloqueadas.
-   Fazer mutações controladas.
-   Comparar versões.

**Lock:** a unidade de bloqueio é a **dimensão do Timbre DNA**. Ao
regenerar, dimensões travadas mantêm seus valores e só as destravadas
são sorteadas. Com sequências aleatórias separadas por dimensão (seção
7.1), travar uma dimensão não altera o sorteio das demais.

A regeneração localizada deve preservar componentes não selecionados
sempre que possível. O sistema deve considerar dependências do grafo:
alterar um node pode exigir ajustes em nodes conectados.

------------------------------------------------------------------------

## 7. Seeds, determinismo e presets

### 7.1 Determinismo

A mesma seed, a mesma versão do gerador, as mesmas entradas e as mesmas
restrições devem produzir a mesma estrutura gerada (DNA, grafo e valores
de parâmetros). O critério compara **dados gerados**, não o áudio bit a
bit: o áudio pode variar levemente entre plataformas e compiladores por
causa de ponto flutuante.

Requisitos de implementação:

-   PRNG próprio, com algoritmo fixado (ex.: PCG ou xoshiro), e
    **distribuições próprias**. Não usar `std::*_distribution`, cujo
    resultado depende da implementação da biblioteca padrão.
-   Sequências separadas por subsistema, cada uma derivada por hash de
    (seed, ID do subsistema), e não consumidas em ordem a partir de um
    único gerador. Assim, mudar uma etapa não altera as outras.
-   Geração não usa `-ffast-math` nem depende de ordem de iteração de
    containers não ordenados.

Exemplos de subsistemas:

-   Cada dimensão do DNA.
-   Estrutura.
-   Distribuição harmônica.
-   Envelopes.
-   Modulações.
-   Ressonâncias.

### 7.2 Seed não é o preset inteiro

A seed permite reproduzir a geração original, mas não substitui o estado
completo do instrumento.

Um preset deve armazenar:

-   Formato e versão do preset.
-   Versão do gerador.
-   Seed original.
-   Modo e entradas de geração.
-   Família.
-   Locks.
-   Timbre DNA.
-   Grafo completo.
-   Valores dos parâmetros e das macros.
-   Alterações manuais.
-   Configurações de performance.
-   Configurações de efeitos.

O mesmo conteúdo é usado no estado do plugin salvo pelo DAW
(`getStateInformation` / `setStateInformation`).

### 7.3 Identidade e histórico

Manter separados:

1.  **Original Generation:** DNA, seed e grafo produzidos originalmente.
2.  **Current Instrument State:** estado atual do instrumento.
3.  **User Overrides:** alterações manuais e refinamentos.

O usuário pode voltar à geração original, restaurar um estado anterior
ou transformar uma versão refinada em uma nova geração.

A quantidade de edições não deve ser tratada automaticamente como medida
de qualidade ou originalidade.

### 7.4 Troca de instrumento durante a execução

Ao aplicar uma nova geração ou carregar um preset com notas soando, as
vozes do instrumento antigo fazem **fade-out curto** (**⚠ proposta:**
\~30 ms) enquanto o novo instrumento assume as próximas notas. A troca é
preparada fora da thread de áudio e aplicada sem bloqueio (seção 8.1).

### 7.5 Evolução e recombinação

Operações futuras:

-   **Mutate:** alterações pequenas, preservando a maior parte da
    identidade.
-   **Explore:** alterações maiores e exploração de novas arquiteturas.
-   **Recombine:** combinação de características de dois instrumentos.

A primeira implementação de recombinação deve operar sobre o DNA.
Combinar grafos completos é mais complexo e exige compatibilidade de
nodes, conexões e tipos de sinal.

------------------------------------------------------------------------

## 8. Arquitetura de software proposta

O projeto será desenvolvido em C++ com JUCE e CMake, sujeito à
confirmação das versões e dependências do ambiente. Licença do JUCE:
**AGPLv3** por enquanto; a opção comercial será reavaliada antes de
qualquer distribuição fechada.

Estrutura lógica sugerida:

  Módulo            Responsabilidade
  ----------------- ---------------------------------------------------------
  `Core`            Tipos, IDs, estruturas e interfaces compartilhadas
  `Random`          Seeds e geração pseudoaleatória determinística
  `TimbreDNA`       Modelo de identidade sonora
  `Generator`       Geração de DNA e decisões generativas
  `Architect`       Construção e validação dos grafos
  `Graph`           Nodes, conexões e execução do grafo
  `DSP`             Osciladores, FM, filtros, envelopes, ressonadores e efeitos
  `Parameters`      Macros, mapeamentos e Influence Maps
  `Performance`     MIDI, velocity, polifonia e articulações
  `Analysis`        FFT, análise espectral e dados temporais
  `Visualization`   Espectro, espectrograma e camadas de influência
  `Preset`          Serialização, carregamento e versionamento
  `UI`              Interface e interação
  `Plugin`          Integração com JUCE e formato VST3

A estrutura de pastas real poderá mudar durante a implementação. A
separação de responsabilidades é mais importante que os nomes exatos.
Os módulos de `Core` a `Preset` não devem depender de UI nem do
`Plugin`, para poderem ser testados sem host.

### 8.1 Thread de áudio

O processamento de áudio deve ser seguro para tempo real.

Não executar na thread de áudio:

-   Geração complexa de instrumentos.
-   Alocação dinâmica de memória.
-   Leitura ou gravação de arquivos.
-   Operações de interface.
-   Bloqueios ou esperas.
-   Cálculos pesados de análise destinados à interface.

A geração e a validação da estrutura devem ocorrer fora da thread de
áudio. Alterações de grafo devem ser preparadas e transferidas de
maneira segura, com troca de estado sem bloquear o processamento (ver
seção 7.4 para as vozes ativas).

### 8.2 Atualização de parâmetros

Somente as macros (seção 5.2) são parâmetros do host, com IDs estáveis
e integração via `AudioProcessorValueTreeState` ou equivalente.

A interface, o gerador e o DSP devem compartilhar uma representação
consistente dos parâmetros, sem depender diretamente uns dos outros.

### 8.3 Análise espectral

A análise deve receber uma cópia ou fluxo apropriado do áudio, sem
interferir no processamento principal.

Considerar:

-   FFT com tamanho e janela configuráveis internamente.
-   Suavização visual.
-   Taxa de atualização limitada para a interface.
-   Histórico temporal para espectrograma.
-   Normalização e escala de amplitude.
-   Conversão frequência/pixel.
-   Separação entre dados medidos e dados previstos.

### 8.4 Plataformas, build e ambiente de teste

  Item                  Decisão
  --------------------- ------------------------------------------------------
  Desenvolvimento       Ubuntu (Linux)
  Formatos no Linux     **Standalone** (executável) e **VST3**
  DAW de teste Linux    REAPER
  Validação do plugin   `pluginval` no Linux
  Build Windows         Posterior, a partir do mesmo CMake (CI ou máquina
                        Windows --- a definir)
  Validação final       FL Studio no Windows

A maior parte dos testes ocorre no Ubuntu. O CMake não deve ter nada
específico de uma plataforma que impeça o build Windows; código
dependente de plataforma fica isolado.

### 8.5 Estratégia de testes

-   **Testes unitários** dos módulos sem UI (`Random`, `TimbreDNA`,
    `Generator`, `Architect`, `Preset`, `Parameters`), rodando sem host.
-   **Determinismo:** golden tests --- seeds e entradas fixas devem
    produzir DNA e grafo idênticos a um snapshot versionado. Mudança
    intencional no gerador incrementa a versão do gerador e atualiza os
    snapshots.
-   **Ida e volta de preset:** salvar e carregar reproduz o estado
    completo.
-   **Render offline:** renderizar notas de um instrumento sem host e
    verificar propriedades medidas (ex.: Brightness maior → centróide
    espectral maior), em vez de comparar áudio bit a bit.
-   **Plugin:** `pluginval` no build Linux (e no Windows quando houver).
-   **Tempo real:** checagem de alocação/lock na thread de áudio em
    build de debug, **⚠ proposta**.

------------------------------------------------------------------------

## 9. Escopo do primeiro MVP

O primeiro protótipo deve validar o conceito, não tentar entregar o
instrumento definitivo.

### Objetivo

Comprovar que o sistema consegue gerar um instrumento determinístico,
apresentar sua identidade espectral, permitir edição manual e
salvar/restaurar o resultado.

### Escopo

1.  Seed determinística.
2.  Free Generation e Guided Generation.
3.  Famílias da Guided Generation: **Pad, Lead, Bass e Textures**.
4.  As oito características da seção 5.1, como macros automatizáveis.
5.  Timbre DNA com as dimensões da seção 6.2.
6.  Template fixo de síntese subtrativa com FM simples (seção 6.4).
7.  Osciladores básicos, par FM e noise.
8.  Filtros.
9.  Envelopes e LFOs.
10. Mixer.
11. Polifonia e entrada MIDI.
12. Lock por dimensão do DNA.
13. Edição manual dos parâmetros do grafo.
14. Visualização FFT live.
15. Destaque visual das influências das características.
16. Presets com estado completo.
17. Troca de instrumento com fade-out das vozes ativas.
18. Build Standalone e VST3 no Linux.

### Fora do primeiro MVP

-   Hybrid Generation.
-   Interação direta com o espectro (além do destaque).
-   Topologia de grafo livre (adicionar/remover/reconectar nodes).
-   Famílias além das quatro do MVP (ex.: Bell, Pluck, Brass).
-   Pitch Behavior e Dynamic Response no DNA.
-   Interpretação de linguagem natural.
-   IA ou modelos de machine learning.
-   Análise automática de áudio de referência.
-   Recombinação de grafos arbitrários.
-   Síntese granular avançada.
-   Todas as técnicas de síntese possíveis.
-   Sistema sofisticado de otimização perceptual.

Esses itens podem ser considerados depois que o núcleo estiver validado.

------------------------------------------------------------------------

## 10. Etapas de desenvolvimento

### Fase 0 --- Preparação

-   Criar repositório Git.
-   Definir estrutura CMake/JUCE.
-   Criar plugin mínimo (Standalone + VST3) que compile no Ubuntu.
-   Confirmar que carrega no REAPER e passa no `pluginval`.
-   Configurar a infraestrutura de testes unitários.
-   Documentar versões e instruções de compilação.

### Fase 1 --- Instrumento básico

-   Criar o motor DSP inicial.
-   Implementar os nodes do template do MVP.
-   Implementar MIDI e polifonia.
-   Garantir reprodução estável no REAPER.

### Fase 2 --- Geração determinística

-   Implementar PRNG e distribuições próprias, com sequências por
    subsistema.
-   Criar o primeiro modelo de Timbre DNA.
-   Gerar parâmetros de síntese a partir do DNA.
-   Verificar reprodução determinística (golden tests).
-   Salvar e recuperar o estado.

### Fase 3 --- Parameter Influence System

-   Implementar as macros fixas expostas ao host.
-   Implementar Influence Maps (característica → DNA).
-   Ligar macros às propriedades do instrumento.
-   Definir e testar a regra de sobreposição de influências.

### Fase 4 --- Visualização espectral

-   Implementar análise FFT.
-   Criar espectro live.
-   Definir paleta espectral.
-   Implementar destaque de influência.
-   Validar desempenho e legibilidade.

### Fase 5 --- Refinamento manual

-   Implementar edição de parâmetros do grafo.
-   Preservar geração original.
-   Implementar Lock por dimensão do DNA.
-   Implementar undo/redo.
-   Implementar regeneração localizada inicial.
-   Criar visualização técnica do grafo.

### Fase 6 --- Expansão generativa e Windows

-   Gerar e validar o build Windows; testar no FL Studio.
-   Adicionar outras arquiteturas de síntese e topologia livre.
-   Desenvolver mutação e exploração.
-   Implementar recombinação de DNA.
-   Expandir famílias e características.
-   Interação direta com o espectro.
-   Evoluir visualização temporal.

------------------------------------------------------------------------

## 11. Critérios de sucesso

O MVP será considerado validado quando:

-   A mesma seed e as mesmas entradas gerarem o mesmo DNA, grafo e
    valores de parâmetros.
-   Diferentes seeds produzirem variações perceptíveis.
-   As características provocarem mudanças sonoras coerentes e
    mensuráveis no render offline.
-   O usuário puder editar manualmente o resultado.
-   A visualização espectral refletir o áudio produzido.
-   A influência dos controles puder ser identificada visualmente.
-   A interface continuar responsiva durante a reprodução.
-   Presets e o estado salvo pelo DAW recuperarem o instrumento completo.
-   A lista de parâmetros vista pelo host não mudar entre gerações.
-   O plugin funcionar de forma estável no REAPER (Linux) e passar no
    `pluginval`.

A estabilidade no FL Studio (Windows) é critério da Fase 6.

------------------------------------------------------------------------

## 12. Riscos e decisões técnicas em aberto

### 12.1 Semântica das características

Termos como angelical, metálico, agressivo e delicado são subjetivos. O
projeto precisará definir como cada característica se traduz em
objetivos DSP, sem prometer uma correspondência universal.

### 12.2 Conflitos entre parâmetros

Características diferentes podem afetar as mesmas dimensões do DNA. O
sistema de influência precisará de regras de composição, prioridades ou
limites para evitar resultados imprevisíveis.

### 12.3 Complexidade do grafo

Geração livre de grafos pode produzir estruturas inválidas ou caras
demais para executar. O Architect deve validar compatibilidade, custo e
segurança antes de ativar uma nova estrutura. No MVP o risco é contido
pelo template fixo.

### 12.4 Determinismo entre versões e plataformas

A mesma seed não garante o mesmo resultado se o algoritmo mudar. Presets
devem armazenar a versão do gerador e o estado completo do instrumento;
carregar um preset nunca regenera a partir da seed. Estratégias de
migração ou compatibilidade deverão ser definidas. Entre plataformas, o
risco vem de ponto flutuante e de bibliotecas padrão diferentes ---
mitigado pelos requisitos da seção 7.1.

### 12.5 Custo de processamento

A liberdade de arquitetura não pode comprometer a estabilidade de áudio.
O sistema deverá impor limites configuráveis de nodes, vozes e custo de
processamento.

### 12.6 Visualização

A FFT mostra conteúdo espectral, mas não explica sozinha a percepção de
um timbre. A interface deve evitar sugerir que uma única visualização
descreve completamente o som.

### 12.7 Macros versus edição manual

Uma macro e uma edição manual podem atingir o mesmo parâmetro do grafo.
Regra do MVP: a edição manual (override) prevalece até o usuário
resetá-la.

### 12.8 Teste no Windows tardio

Com quase todo o teste no Linux, problemas específicos do Windows ou do
FL Studio só aparecem na Fase 6. Mitigação: CMake sem dependências de
plataforma e, se possível, um build Windows automatizado (CI) antes
disso.

------------------------------------------------------------------------

## 13. Decisões

### Confirmadas

-   O Timbre Lab é um instrumento virtual generativo, não apenas um
    sintetizador modular convencional.
-   O usuário pode gerar rapidamente ou personalizar profundamente.
-   A geração pode ser livre, orientada ou híbrida (híbrida pós-MVP).
-   O usuário terá controle técnico manual completo.
-   A interface não será baseada em prompts ou conversa com IA.
-   Seeds serão usadas para reproduzir gerações.
-   Presets armazenarão o estado completo, não apenas a seed.
-   O espectro terá identidade visual própria e também mostrará a
    influência dos controles.
-   Atualização espectral: **live**.
-   Interação: **combined**, por knobs e manipulação direta do espectro;
    no MVP, **somente destaque de influência**.
-   Evolução temporal: **dynamic**.
-   A visualização deve distinguir influência prevista de resultado
    efetivamente medido.
-   O projeto deve manter geração e processamento de áudio em
    responsabilidades separadas.
-   Automação no DAW: **somente macros fixas**; parâmetros internos do
    grafo não são expostos ao host.
-   Síntese do MVP: **subtrativa + FM simples**.
-   Grafo do MVP: **template fixo**, com formato serializado genérico.
-   Características do MVP: Brightness, Metallic, Attack / Transient,
    Movement, Warmth, Noise / Air, Width / Detune, Decay / Length.
-   Famílias do MVP: Pad, Lead, Bass, Textures.
-   Lock: por **dimensão do Timbre DNA**.
-   Troca de instrumento com notas soando: **fade-out curto** das vozes
    antigas.
-   Desenvolvimento e testes principalmente no **Ubuntu** (Standalone +
    VST3, REAPER, `pluginval`); build Windows posterior.
-   Licença JUCE: **AGPLv3** por enquanto.
-   Interface minimalista em **preto e dourado**; o espectro mantém sua
    paleta própria.
-   Sobreposição de características: soma ponderada limitada a [0, 1].
-   Edição manual prevalece sobre a macro até reset.
-   Volume master exposto ao host como macro.
-   Dimensões do DNA, Influence Maps e template do grafo conforme as
    seções 5.4, 6.2 e 6.4.

### Em aberto

-   Como o build Windows será gerado: CI ou máquina Windows.
-   Itens marcados com **⚠ proposta** neste documento.

------------------------------------------------------------------------

## 14. Próxima ação recomendada

Antes de implementar o gerador completo, fechar o primeiro protótipo
visual e o contrato de dados entre:

1.  Características (macros) e seus IDs.
2.  Influence Maps.
3.  Timbre DNA (valores de cada dimensão).
4.  Instrument Graph (template do MVP e formato serializado).
5.  Formato do preset/estado.
6.  Analisador espectral.

Em paralelo, executar a Fase 0: repositório, esqueleto CMake/JUCE e
plugin mínimo carregando no REAPER.

O objetivo é validar o ciclo completo --- **gerar, visualizar, editar,
tocar e salvar** --- antes de ampliar a variedade de síntese.

------------------------------------------------------------------------

*Este documento é a especificação inicial do Timbre Lab. Decisões ainda
não validadas devem permanecer explícitas e poderão ser revistas durante
os protótipos.*
