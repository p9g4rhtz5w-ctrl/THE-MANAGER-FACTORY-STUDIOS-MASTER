# THE MANAGER FACTORY STUDIOS MASTER (v1.0.0)
Analizador y monitor de mastering. C++17, JUCE 8.0.4, CMake. El audio pasa sin cambios.

## Compilar en Windows 10/11 (64 bits)
1. Instala Visual Studio 2022 (carga "Desarrollo para el escritorio con C++"), CMake 3.22+ y Git.
2. Ejecuta `build_windows.bat` (la primera vez descarga JUCE).
3. Copia la carpeta `.vst3` de `build\TMFMaster_artefacts\Release\VST3` a `C:\Program Files\Common Files\VST3`.
4. Vuelve a escanear plugins en tu DAW y colocalo al final del bus master.

Sin Visual Studio: sube el proyecto a un repositorio de GitHub y la accion `Windows VST3` genera el plugin.

## Implementado
LUFS M/S/I (BS.1770, con puertas), sample peak, true peak 4x, clips, peak hold, PSR (pico real de 3 s menos LUFS S),
correlacion, balance, anchura, correlacion por bandas, balance tonal, FFT 47 barras L/R y M/S, referencia tonal,
historial, presets (fabrica y usuario), ES/EN, guardado de estado, mono y estereo.

## Pendiente o no incluido
- Prueba en Windows y en DAW (Cubase, FL Studio, Studio One, REAPER, Ableton, Bitwig).
- "True Loudness Dynamics": no es una medida estandar; falta definirla. No hay LRA.
- Referencia a partir de un archivo de audio; comparacion A/B.
- AU (requiere macOS; sin probar) y AAX (requiere SDK de Avid).
- Instalador de Windows.
- Historial: se guarda solo durante la sesion.

## Notas
- Las curvas tonales y metas de los presets por genero son puntos de partida orientativos.
- "vs REF" = energia de la banda respecto al total, comparada con la curva elegida (Rosa si no hay ninguna).
- MINIMAL / ESTANDAR / PRECISION cambian la resolucion FFT (2048 / 4096 / 8192), no el diseno.
- Fuente Inter incluida (licencia en Resources/Fonts). JUCE tiene su propia licencia: revisala antes de vender.
