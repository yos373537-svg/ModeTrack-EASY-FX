# ModeTrack Easy FX
Requisitos: CMake 3.22+, Git y Visual Studio 2022 (Windows) o Xcode (macOS).

    cmake -B build
    cmake --build build --config Release

Resultado en `build/ModeTrackFX_artefacts/Release/` (VST3, AU solo en macOS, Standalone).
Copiar el VST3 a `C:\Program Files\Common Files\VST3` o `~/Library/Audio/Plug-Ins/VST3`;
el AU a `~/Library/Audio/Plug-Ins/Components`.

## Editor
El plugin captura los últimos 4 compases (4/4). Elige un efecto en "Pincel" y arrastra para pintar
regiones (1/16). Clic derecho borra. Shift+arrastrar selecciona el bucle y "Loop" lo repite.
La rueda hace zoom.
