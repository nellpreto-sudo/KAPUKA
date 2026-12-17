# KAPUKA

Plugin VST3 de drum bus em JUCE 8 / C++17, para Windows x64. Arquitetura híbrida série + paralelo,
baseada nas funções descritas publicamente do Cradle Orion. DSP e interface próprios: sem engenharia
reversa e sem código ou dados de plugins comerciais. O som não é uma cópia do original.

## Cadeia de sinal

```
IN (Input ±18 dB, target meter)
 -> 1 DRIVE   8 estágios de saturação em série, cores A/B/C, Hi-Pass 25 Hz
 -> 2 PESO    harmónicos a partir dos graves, 50 ou 80 Hz
 -> 3 COLA    2:1, attack 30 ms, release automático, GR máximo 2 dB, side-chain HPF A=100 Hz / B=40 Hz, Mix
 -> 4 BRILHO  saturação assimétrica (tipo pêntodo) + excitação de agudos
 -> 5 HARMONIC EQ  40 / 100 / 3k / 10k / 20k, boost 0..6 dB com harmónicos
 + PARALELOS  SUB (<80 Hz) | LOW (200..800 Hz) | GRIT (transientes), somados
 -> LOUD      compressão paralela agressiva (tipo all-buttons) + soft clip: sobe o RMS sem subir o pico
OUT (Output ±18 dB, MATCH)
```

Os paralelos saem, por defeito, antes do Harmonic EQ (PRE EQ). O botão POST EQ fá-los sair depois.

## Uso rápido

1. Coloca o KAPUKA no Drum Bus e toca a parte mais forte.
2. Clica **CAL**: durante 3 s ouve o sinal e ajusta o Input para picos a -6 dBFS.
3. Escolhe um preset e ajusta. O módulo COLA trabalha entre -1 e -2 dB de GR (zona marcada) e nunca passa de -2 dB.
4. Liga **MATCH** para comparar com o BYPASS ao mesmo volume.

- Medidores: a zona verde é o sweet spot; a linha marca o alvo (pico -6 dBFS, RMS -12 dBFS) e a zona
  acende quando o nível está dentro. O pico fica seguro 1,5 s.
- Knobs e faders: arrastar; Shift para ajuste fino; duplo clique repõe o padrão.
- A / B comparam duas regulações; **A>B** copia A para B.
- Oversampling 1x / 2x / 4x. Num PC fraco usa 1x ao produzir e 2x no bounce.

## Instalar

1. No GitHub: aba **Actions** -> última execução verde -> artefacto `KAPUKA-Windows-x64-VST3`.
2. Extrai para `C:\Program Files\Common Files\VST3\KAPUKA.vst3\` (a pasta tem de conter `Contents`).
3. No Studio One / FL Studio, faz um novo scan de plugins.

## Compilar localmente (Windows, Visual Studio 2022 + CMake)

```
cmake -S . -B build -A x64
cmake --build build --config Release --target KAPUKA_VST3
cmake --build build --config Release --target kapuka_dsp_test
```

## Notas

- Os valores de saturação, limiar e níveis paralelos são escolhas de projeto, testadas com sinais
  sintéticos. Falta afinar de ouvido com as tuas baterias.
- Tom: o KAPUKA tem um roll-off analógico suave nos agudos (cerca de 2 a 3 dB abaixo dos médios em
  material de banda larga), para soar sedoso e não brilhante. O boost de 10 kHz do Harmonic EQ
  continua a funcionar por cima disso.
- Preset **Orion Match** (o default): ajustado offline contra uma gravação do Orion e a bateria original.
  O Orion estava com o EQ e os paralelos desligados, por isso este preset usa só a cadeia em série
  (Drive, Harmonics, Compressão, Lift), com EQ e paralelos desligados (liga-os no painel quando quiseres).
  Resultado nesse material: erro de curva de cerca de 1,3 dB e crest factor de 14,0 dB (Orion 12,9).
  O preset **Drum Bus Base** guarda o som anterior, com EQ e paralelos ligados.
- Peso: o módulo Harmonics tem um reforço de corpo (100 a 200 Hz) que sobe com o botão HARMONICS. Ajustado contra o
  Orion: erro entre 63 e 250 Hz abaixo de 1 dB nesse material, com o erro médio da curva em cerca de 0,7 dB.
- Densidade: no fim da cadeia em série há um soft clip relativo ao pico recente, ligado ao Drive. Sobe o nível
  médio sem subir os picos. Ajustado contra o Orion: crest factor de cerca de 12,9 dB nesse material.
- Compressor (modo Shadow Hills, 2:1, attack 30 ms): o default dá cerca de 1 dB de GR; sobe o COMP para 1 a 2 dB (nunca passa de 2 dB).
