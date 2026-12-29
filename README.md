# Video Thumbnails Shell

Miniaturas para grabaciones de videovigilancia en el Explorador de archivos de Windows. La primera fase se centra en archivos `.h264` y vídeo H.264. Los AVI quedan para una fase posterior.

## Estado

**Planificado.** El desarrollo comenzará al terminar el trabajo de vídeo en curso. Aún no hay un proveedor de miniaturas instalado ni validado.

## Primer paso

1. Probar la extracción de un fotograma con el visor XMEye existente sobre una copia de una grabación local.
2. Generar una imagen con una pequeña herramienta de línea de comandos.
3. Si funciona, conectar esa herramienta al proveedor de miniaturas de Windows y probarlo en un solo equipo.

La referencia inicial es [vlc-xmeye-demux](https://github.com/aibarz/vlc-xmeye-demux). Hay muestras privadas con extensión `.h264` cuyo contenido es HEVC. Se verificará H.264 real con muestras adecuadas antes de declarar su soporte validado.

## Funcionamiento previsto

Windows solicitará la miniatura cuando la necesite. El proveedor devolverá una imagen y Windows podrá guardarla en su caché. No se instalará un servicio residente ni un proceso que vigile carpetas. El coste de decodificación se medirá en el equipo de prueba.

## Alcance

- Primero XMEye/CMS en archivos `.h264`. Detectar el códec real por contenido.
- AVI en una fase posterior.
- Explorar Rusty Files y Linux después de validar Windows.
- No modificar las grabaciones. Registrar el proveedor de forma optativa y conservar la configuración anterior.

## Privacidad

Las grabaciones permanecen en el equipo. Las pruebas públicas usarán datos sintéticos o muestras autorizadas para su publicación. No subir vídeos privados, audio, credenciales ni datos de cámaras.

Consulta [ROADMAP.md](ROADMAP.md) para los pasos y criterios de aceptación.
