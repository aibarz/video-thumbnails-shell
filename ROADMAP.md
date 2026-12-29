# Plan de trabajo

## Inicio

Empezar después de finalizar el trabajo de vídeo en curso. Primera fase limitada a `.h264` y H.264 en Windows. AVI queda para después.

## 1. Extracción

- Revisar [vlc-xmeye-demux](https://github.com/aibarz/vlc-xmeye-demux) y probar si libVLC con sus módulos compatibles puede extraer un fotograma sin mostrar una ventana.
- Detectar el códec por contenido. Las muestras privadas documentadas con extensión `.h264` contienen HEVC; verificar H.264 real cuando exista una muestra adecuada.
- Si libVLC no resulta práctico, evaluar FFmpeg con un adaptador del formato XMEye y revisar las licencias.
- No modificar las grabaciones. Manejar archivos truncados o desconocidos sin bloquear el proceso.

## 2. Windows

- Implementar `IThumbnailProvider` e `IInitializeWithStream`. Mantener el aislamiento de procesos de Windows.
- Generar miniaturas bajo demanda y aprovechar la caché de Windows. No crear un servicio residente ni un vigilante de carpetas.
- Registrar optativamente el proveedor para `.h264`, conservando y restaurando la configuración anterior.
- Medir tiempo, CPU y memoria con una carpeta de prueba, incluida una apertura con caché vacía. Ajustar la concurrencia y los tiempos de espera según los resultados.
- Probar instalación, caché y desinstalación en un equipo.

## 3. Fases posteriores

- AVI después de validar `.h264`.
- Confirmar la aplicación y versión de Rusty Files y comprobar si reutiliza el proveedor de Windows.
- Evaluar un `.thumbnailer` para Linux con el mismo extractor.

## Criterios de aceptación

- Explorer muestra una miniatura sin convertir el original.
- Los vídeos normales mantienen su comportamiento previo.
- Los archivos inválidos no bloquean el explorador.
- Se puede desinstalar y restaurar la configuración anterior.
- Se documentan códecs probados y coste medido de CPU y memoria.
