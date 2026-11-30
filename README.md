# CRAY LDR VOCAL SPACE

Reverb vocal VST3 (Windows x64) con interfaz de procesador de rack 2U de hardware analogico.

- **Motor actual:** una FDN de 8 líneas (Hadamard), con difusión, primeras reflexiones, modulación y pre-delay. HALL, ROOM, PLATE y CHAMBER son actualmente variantes de configuración de esta arquitectura; todavía no son motores DSP independientes.
- **Uso AUX:** MIX arranca al 100 % wet para evitar duplicar la señal seca en un retorno. El control MIX sigue disponible para usos insert o ajustes manuales.
- **Vocal control:** de-esser en el envio a la reverb (con medidor de reduccion de ganancia) y ducking por la voz seca.
- **Tono:** corte de graves, corte de agudos y amortiguacion de agudos (HF damp).
- **GUI:** frontal 19" 2U, 8 secciones (INPUT, REVERB ENGINE, SPACE, REFLECTIONS, MODULATION, TONE, VOCAL CONTROL, OUTPUT),
  potenciometros con escala serigrafiada, fader de MIX, selector rotativo de motor, interruptor de bypass,
  VU analogicos, LEDs, pantalla LCD. Redimensionable manteniendo proporciones (vectorial).

## Compilar en GitHub (sin instalar nada)

1. Crea un repositorio y sube **el contenido** de este zip (incluida la carpeta oculta `.github`).
2. Abre la pestana **Actions** → workflow **Build VST3 (Windows x64)** (se lanza solo con cada push).
3. Al terminar, descarga el artefacto `CRAY-LDR-VOCAL-SPACE-VST3-win64`.
4. Descomprime y copia la carpeta `CRAY LDR VOCAL SPACE.vst3` a `C:\Program Files\Common Files\VST3`.
5. Reescanea plugins en FL Studio / Ableton Live.

## Compilar en local

Requisitos: Visual Studio 2022 (C++), CMake 3.22+, Git.

```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

JUCE 8.0.6 se descarga solo con CMake (FetchContent).

## Estructura

- `Source/ReverbCore.h`: DSP en C++ puro. Pendiente de una batería reproducible de pruebas de respuesta impulsional, RT60, estabilidad y carga.
- `Source/PluginProcessor.*`: parametros, medidores, bypass con crossfade.
- `Source/Hardware.h`: chasis, knobs, fader, VU, LEDs, LCD, interruptor.
- `Source/PluginEditor.*`: composicion del frontal y escalado.
