# Documentação do Timbre Lab

Documentação interna do Timbre Lab, instrumento virtual generativo
(VST3 / Standalone) em C++ com JUCE: descreve o **estado atual** do código —
comportamento, contratos e arquitetura como estão hoje. Cada arquivo aqui é
fonte verificável; quando código e doc divergem, a doc é corrigida no mesmo
MR/PR. `.agents/docs` indica que a estrutura também foi pensada para consumo
por agentes/assistentes IA.

A visão de produto e o roadmap (o que ainda será feito) ficam em
[`Timbre_Lab_Development.md`](../../Timbre_Lab_Development.md), fora desta
pasta.

## Estrutura

- [`overview.md`](./overview.md) — o que o projeto é hoje, stack, domínios e
  glossário.
- [`architecture/`](./architecture/) — [núcleo × plugin](./architecture/overview.md):
  camadas, dependências e invariantes.
- [`guides/`](./guides/) — [desenvolvimento](./guides/development.md): build,
  testes e validação do plugin.
- [`specs/`](./specs/) — comportamento atual por domínio:
  - [parâmetros e DNA](./specs/parametros-e-dna.md) — macros, Timbre DNA,
    Influence Map, overrides;
  - [determinismo](./specs/determinismo.md) — PRNG e sequências por
    subsistema;
  - [grafo](./specs/grafo.md) — formato, catálogo de nodes, template do MVP,
    validação;
  - [geração](./specs/geracao.md) — seed → DNA (Free/Guided, famílias),
    locks e estado gerado;
  - [architect](./specs/architect.md) — DNA → parâmetros do template e
    características ao vivo;
  - [preset e estado](./specs/preset-e-estado.md) — formato JSON, carga,
    erros e estado salvo pelo DAW;
  - [motor de áudio](./specs/motor-de-audio.md) — vozes, nodes, modulação,
    troca de instrumento e tempo real;
  - [espectro](./specs/espectro.md) — FIFO de análise, FFT, suavização,
    espectrograma e paleta espectral.
  - [interface](./specs/interface.md) — editor, painel técnico, teclado na
    tela e overrides pelo processor.

TODO: `guides/build-and-release.md` e `guides/ci-cd.md` quando houver build
Windows e CI.

## Como contribuir

Ao alterar código que muda comportamento observável, atualize no lugar a doc
do domínio no mesmo MR/PR — sem histórico, sem critérios de aceite. A spec de
trabalho do SDD fica em `.agents/specs/` e sai no fim do MR.

## Convenções de estilo (todos os arquivos)

- Idioma: pt-BR. Identificadores em inglês quando o código também usa.
- Cada arquivo começa com seção curta **Objetivo / Audiência**.
- Cada arquivo termina com **Referências** apontando para caminhos de código.
- Diagramas em `mermaid`/ASCII quando úteis; preferir prosa curta a diagrama
  vago.
- Linhas curtas; tabelas podem ser largas.

## Verificação de integridade

Para checar se nenhum link relativo dentro de `.agents/docs/**/*.md` aponta
para arquivo inexistente, rode na raiz do repositório:

```sh
find .agents/docs -name '*.md' | while read f; do
  dir=$(dirname "$f")
  grep -oE '\]\([^)]+\)' "$f" | sed -E 's/^\]\(([^)]+)\)$/\1/' | \
  while read link; do
    case "$link" in
      http://*|https://*|mailto:*|tel:*|\#*) continue ;;
    esac
    target="${link%#*}"
    target="${target%\?*}"
    [ -z "$target" ] && continue
    [ ! -e "$dir/$target" ] && echo "BROKEN: $f → $link"
  done
done
```

Saída vazia = todos os links resolvem.
