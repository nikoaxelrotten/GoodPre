# GoodPre

Preamplificador estereo VST3 (solo Windows) hecho con JUCE 9.

## Que tiene
- **Preamp / Drive / Output** como siempre. El Drive es una saturacion sobremuestreada x4; con Drive en 0 el audio pasa sin tocar.
- **Character**: Clean (la original), Warm (asimetrica, armonicos pares) e Iron (los graves saturan antes, estilo transformador).
- **Auto Gain**: compensa lo que sube el volumen con el Drive (calibrado a -18 dBFS RMS).
- **High Pass**: pasaaltos de 12 dB/oct, de 20 a 300 Hz (apagado en el minimo).
- **Medidores VU** con balistica real (RMS, 300 ms), pico y LED de clip.
- **Presets**: 10 de fabrica y los tuyos (SAVE / DEL), comparacion **A/B**, doble clic para escribir valores.
- Latencia informada al DAW (6 muestras), parametros suavizados (sin chasquidos) y resultado independiente del tamano de bloque.

## Compilar
`cmake -S . -B build` y `cmake --build build --config Release`. JUCE 9.0.6 se descarga solo (o pasa `-DJUCE_DIR=ruta`).
En GitHub, el workflow compila y arma un zip con el plugin y el instalador (`installer/`), que sirve para cualquier otro plugin.

JUCE se usa bajo AGPLv3 (ver JUCE-LICENSE.md); para distribuir sin abrir el codigo hace falta una licencia comercial de JUCE.
