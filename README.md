# Video Thumbnails Shell

Miniaturas para grabaciones de vídeo de videovigilancia que el explorador no reconoce correctamente. El objetivo inicial es verlas en el Explorador de archivos de Windows sin convertir ni modificar los originales.

## Estado

**Planificado.** El desarrollo comenzará al terminar el trabajo de vídeo en curso. Aún no hay un proveedor de miniaturas instalado ni validado.

## Primer paso

1. Probar la extracción de un fotograma con el visor XMEye existente sobre una copia de una grabación local.
2. Generar una imagen con una pequeña herramienta de línea de comandos.
3. Si funciona, conectar esa herramienta al proveedor de miniaturas de Windows y probarlo en un solo equipo.

La referencia inicial es [vlc-xmeye-demux](https://github.com/aibarz/vlc-xmeye-demux). Sus módulos y versiones compatibles se documentan allí. La integración con el proveedor de miniaturas queda por comprobar.

## Alcance

- Primero XMEye/CMS y sus exportaciones con extensiones engañosas, como `.h264` o `.avi`.
- Detectar el contenido real cuando sea necesario. No cambiar las asociaciones de archivos sin consentimiento.
- Explorar la integración con Rusty Files después de confirmar qué aplicación y API de extensiones utiliza.
- Evaluar Linux después de validar Windows.

## Privacidad y funcionamiento

Las grabaciones permanecen en el equipo. Las pruebas públicas usarán datos sintéticos o muestras autorizadas para su publicación. No subir vídeos privados, audio, credenciales ni datos de cámaras.

Las miniaturas se generarán bajo demanda. Se aprovechará la caché del sistema cuando sea posible. Los errores y formatos desconocidos deberán devolver una miniatura vacía o permitir el comportamiento habitual del explorador.

Consulta [ROADMAP.md](ROADMAP.md) para los pasos y criterios de aceptación.
