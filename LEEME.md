# CYBER VU - Plugin VST3 Vumetro Analogico Estereo / Mono (Windows 64 bits)

Plugin VST3 de medicion profesional con dos vumetros analogicos clasicos, tiras laterales de focos LED (-50 a 0 dB + indicador CLIP), modo **Estereo / Mono**, calibracion (-20 a -12 dBFS), modos **VU / PEAK / RMS**, respuesta **Slow / Fast**, controles de **Trim L/R**, y boton **PEAK RST** con indicador de picos.

---

## Guia paso a paso: Compilar en GitHub Actions

### 1. Extraer el archivo ZIP
1. Haz clic derecho sobre `CYBER_VU_PROYECTO.zip` -> **Extraer todo...**
2. Abre la carpeta `CYBER_VU`.

### 2. Crear un repositorio en GitHub
1. Entra a [https://github.com](https://github.com) y haz clic en **`+`** -> **New repository**.
2. Ponle de nombre `cyber-vu` y haz clic en **Create repository**.

### 3. Subir los archivos del proyecto
1. Haz clic en **uploading an existing file**.
2. Arrastra todo el contenido de la carpeta `CYBER_VU` (`Source`, `Presets`, `Assets`, `CMakeLists.txt`, `LEEME.md`, `compilar_windows.bat`, `.gitignore` y `.github`).
   - **Importante en Windows:** Si la carpeta oculta `.github` no se sube al arrastrar, creala manualmente en GitHub con el boton **Add file -> Create new file**, escribe `.github/workflows/build-windows.yml` y pega el contenido del archivo que viene en tu carpeta.
3. Haz clic en **Commit changes**.

### 4. Compilar y descargar desde Actions
1. Ve a la pestana **Actions** y espera a que el flujo **Build Cyber VU VST3 (Windows x64)** termine con check verde (4 a 8 minutos).
2. Entra a la ejecucion y descarga el Artifact **`Cyber-VU-VST3-Windows-x64`**.

### 5. Instalar en Windows y REAPER
1. Extrae el Artifact descargado y copia la carpeta **`Cyber VU.vst3`** en:
   ```
   C:\Program Files\Common Files\VST3\
   ```
2. Abre **REAPER**, ve a **Options -> Preferences -> Plug-ins -> VST** y haz clic en **Re-scan**.
3. Busca **Cyber VU** en tu lista de FX.
