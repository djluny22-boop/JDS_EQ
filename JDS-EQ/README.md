# JDS EQ

Plugin VST3 para Windows, pensado para FL Studio. Channel strip de 4 bandas con filtros HPF/LPF, compresor, gate/expansor, bypass de EQ y dinámica, ganancia de entrada y salida, phase y un color analógico opcional. Fondo dorado y diseño inspirado en la estética de consolas de estudio clásicas.

## Parámetros

| Sección   | Controles |
|-----------|-----------|
| Filters   | HPF (20-400 Hz), LPF (3-22 kHz) |
| HF        | Ganancia ±16 dB, frecuencia 1.5-16 kHz, campana/shelf |
| HMF       | Ganancia ±16 dB, frecuencia 0.8-6 kHz, Q |
| LMF       | Ganancia ±16 dB, frecuencia 0.2-2.5 kHz, Q |
| LF        | Ganancia ±16 dB, frecuencia 30-300 Hz, campana/shelf |
| Compress  | Threshold, Ratio, Release, on/off |
| Gate      | Threshold, Range, on/off |
| Routing   | EQ IN, DYN IN |
| Gain      | Input, Output, Phase, Analog |

## Compilar en GitHub (sin instalar nada)

1. Crea un repositorio nuevo en GitHub llamado `jds-eq`.
2. Sube estos archivos (o usa los comandos de abajo).
3. Ve a la pestaña **Actions** del repositorio y espera a que termine el workflow **Build JDS EQ**.
4. Entra en la ejecución terminada y descarga el artefacto **JDS-EQ-VST3-Windows**. Dentro está `JDS EQ.vst3`.

Comandos para subirlo desde tu PC:

```bash
git init
git add .
git commit -m "JDS EQ v1.0"
git branch -M main
git remote add origin https://github.com/TU_USUARIO/jds-eq.git
git push -u origin main
```

## Compilar en tu PC (Windows)

Requisitos: Visual Studio 2022 con "Desarrollo para escritorio con C++", CMake 3.22+ y Git.

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

El resultado queda en `build\JDSEQ_artefacts\Release\VST3\JDS EQ.vst3`.

## Instalar en FL Studio

1. Copia `JDS EQ.vst3` a `C:\Program Files\Common Files\VST3\`.
2. En FL Studio: **Options → Manage plugins**, pulsa **Find installed plugins** (o **Start scanning** si no aparece).
3. Carga **JDS EQ** desde el Mixer como cualquier VST3 (suele aparecer en la categoría EQ/Fx).

## Notas

- El procesado es una aproximación propia de un channel strip de 4 bandas con dinámica; no es un modelado exacto de hardware.
- El diseño toma la distribución de paneles y perillas de referencia, pero no usa logotipos ni marcas de terceros.
- Plugin ID: `Jdsx` / `Jeq1`. Cambia `PLUGIN_MANUFACTURER_CODE` y `PLUGIN_CODE` en `CMakeLists.txt` si quieres otros.
