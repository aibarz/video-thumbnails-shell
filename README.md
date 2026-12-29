# XMEye thumbnails for Windows

Show previews of XMEye `.h264` recordings in Windows Explorer using an on-demand native thumbnail provider and the existing VLC 3 x64 installation with the XMEye demux plugin.

## Instalación en Windows x64

1. Descarga y extrae `xmthumb-win-x64.zip` desde [Releases](https://github.com/aibarz/video-thumbnails-shell/releases/latest).
2. Haz doble clic en `install.cmd`.
3. Abre una carpeta con archivos `.h264` en Explorer y selecciona iconos grandes.

Se instala para el usuario actual. El instalador localiza VLC 3 x64 con `plugins\demux\libxmeye_plugin.dll`. El módulo se mantiene en [vlc-xmeye-demux](https://github.com/aibarz/vlc-xmeye-demux). Si VLC está en otra ruta, ejecuta desde PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1 -VlcDirectory 'D:\Program Files\VideoLAN.VLC'
```

No se instala ningún servicio ni tarea residente. Rusty Files depende de si utiliza los proveedores de miniaturas de Windows. Linux y AVI quedan para fases posteriores.

## Desinstalación

```powershell
powershell -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA\XmEyeThumbnails\uninstall.ps1"
```

Se restaura la asociación anterior si este proveedor todavía la controla. Windows puede conservar imágenes en caché. Si la DLL sigue en uso, cierra Explorer o cierra sesión antes de borrar los archivos restantes.

## How it works

Explorer calls an `IThumbnailProvider` when it needs an image. The provider reads up to 16 MiB from the supplied stream into a temporary file, launches a short-lived worker using libVLC, and returns a bitmap. The probe allowance covers the XMEye demuxer's need to find a keyframe in mid-GOP exports. Temporary files are deleted after the request. The worker runs below normal priority and permits two simultaneous decodes per Windows session. The provider times out the worker after 20 seconds. No recording is uploaded or modified.

The current validation used XMEye files with HEVC payloads despite their `.h264` extension. Raw H.264 and other XMEye variants need separate validation. If a file has no decodable keyframe in the sampled portion, no thumbnail is returned.

## Build

GitHub Actions builds the x64 DLL and worker with MSVC. The workflow uploads the package as an artifact. Build output contains no recordings or VLC binaries.

## Source

- `src/provider.cpp` implements the native COM provider.
- `src/worker.cpp` decodes one frame through libVLC.
- `scripts/install.ps1` and `scripts/uninstall.ps1` manage per-user registration.
