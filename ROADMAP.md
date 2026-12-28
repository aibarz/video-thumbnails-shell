# Plan de trabajo

## Inicio

Empezar después de finalizar el trabajo de vídeo en curso. El primer objetivo es una prueba pequeña en Windows.

## 1. Extracción

- Revisar la documentación y el código de [vlc-xmeye-demux](https://github.com/aibarz/vlc-xmeye-demux).
- Probar una captura con la versión compatible de VLC y sus módulos XMEye. Comprobar si libVLC permite extraer el fotograma sin mostrar una ventana.
- Si no resulta práctico, evaluar un extractor de línea de comandos con FFmpeg y un adaptador del formato XMEye, revisando las licencias antes de reutilizar código.
- Probar H.264, HEVC y archivos con extensión incorrecta cuando haya muestras autorizadas. Registrar qué combinaciones se han validado.
- No modificar las grabaciones. Manejar archivos truncados o desconocidos sin bloquear el proceso.

## 2. Windows

- Crear un proveedor de miniaturas compatible con el Explorador mediante `IThumbnailProvider` y la inicialización de archivo adecuada.
- Mantener la decodificación fuera del proceso del explorador cuando sea viable. Definir tiempos de espera y límites ajustables según las pruebas.
- Registrar únicamente las extensiones necesarias de forma optativa. Conservar y restaurar las asociaciones o proveedores anteriores.
- Probar instalación, caché, desinstalación y restauración en un equipo Windows antes de ampliar el despliegue.

## 3. Rusty Files

- Confirmar el nombre y la versión de la aplicación.
- Comprobar si reutiliza los proveedores de miniaturas de Windows. Si los admite, aprovecharlos.
- Si necesita una extensión propia, evaluar su API y reutilizar el extractor común cuando sea posible.

## 4. Linux

- Evaluar un `.thumbnailer` compatible con el escritorio elegido y el mismo extractor.
- Registrar el tipo MIME cuando proceda y probar el gestor de archivos utilizado.

## Criterios de aceptación

- El explorador muestra una miniatura de una grabación XMEye de prueba sin convertir el archivo original.
- Los vídeos normales mantienen su comportamiento previo.
- Un archivo inválido no bloquea el explorador.
- Se puede desinstalar y recuperar la configuración anterior.
- La documentación distingue formatos probados de formatos pendientes.
