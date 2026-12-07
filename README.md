# Timbre Lab

Instrumento virtual generativo (VST3 / Standalone) em C++ com JUCE.
Visão e especificação: [`Timbre_Lab_Development.md`](Timbre_Lab_Development.md).

## Versões

| Item     | Versão                          |
|----------|---------------------------------|
| C++      | 20                              |
| CMake    | ≥ 3.22 (testado com 4.2)        |
| GCC      | testado com 15.2 (Ubuntu)       |
| JUCE     | 9.0.7 (submódulo `external/JUCE`, AGPLv3) |
| Catch2   | v3.16.1 (submódulo `external/Catch2`)     |
| pluginval| 1.0.4 (local, em `tools/`, fora do git)   |

## Clonar

```bash
git clone --recurse-submodules <url>
# ou, num clone já existente:
git submodule update --init --recursive
```

## Dependências no Ubuntu

```bash
sudo apt install build-essential cmake ninja-build pkg-config \
  libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
  libxrandr-dev libxrender-dev libglu1-mesa-dev
```

## Compilar e testar

```bash
cmake --preset debug          # configura (JUCE + plugin + testes)
cmake --build --preset debug  # compila
ctest --preset debug          # roda os testes unitários
```

Sem JUCE, só núcleo e testes (mais rápido): `--preset tests` nos três comandos.

Artefatos (`build/debug/src/plugin/TimbreLab_artefacts/Debug/`):

- `Standalone/Timbre Lab` — executável, roda sem DAW.
- `VST3/Timbre Lab.vst3` — também copiado automaticamente para `~/.vst3`
  (o REAPER encontra por lá após *Preferences → Plug-ins → VST → Re-scan*).

## Validar o plugin

```bash
mkdir -p tools/pluginval && cd tools/pluginval
curl -sSLO https://github.com/Tracktion/pluginval/releases/latest/download/pluginval_Linux.zip
unzip pluginval_Linux.zip && rm pluginval_Linux.zip && cd ../..

./tools/pluginval/pluginval --strictness-level 10 \
  --validate "build/debug/src/plugin/TimbreLab_artefacts/Debug/VST3/Timbre Lab.vst3"
```

## Estrutura

| Pasta         | Conteúdo |
|---------------|----------|
| `src/core`    | Núcleo em C++ puro, sem JUCE (DNA, gerador, grafo, preset…), testável sem host |
| `src/plugin`  | Integração JUCE: processor, editor, formatos |
| `tests`       | Testes unitários (Catch2) do núcleo |
| `external`    | Submódulos (JUCE, Catch2) |

## Windows

Build Windows previsto para depois, a partir do mesmo CMake
(Visual Studio 2022+, `cmake -B build -G "Visual Studio 17 2022"`).
