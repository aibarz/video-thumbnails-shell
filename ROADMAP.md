# Estado y próximos pasos

## Windows x64

- Implementado el proveedor COM bajo demanda, el trabajador libVLC y los scripts de instalación y retirada por usuario.
- Compilación con MSVC en GitHub Actions.
- En el T520 se validó extracción y respuesta de la interfaz de miniaturas de Windows con dos grabaciones XMEye privadas. Ambas tenían extensión `.h264` y vídeo HEVC. No se han publicado las grabaciones.
- Se comprobó el uso del trabajador con una copia parcial de 16 MiB. La instalación no añade servicios.
- Pendiente validar H.264 real, más variantes y archivos dañados, así como una carpeta grande con caché fría y caliente.
- Pendiente verificar la retirada y restauración en más versiones de Windows.

## Fases posteriores

1. AVI XMEye después de validar H.264.
2. Confirmar si Rusty Files usa el proveedor de miniaturas de Windows.
3. Evaluar un `.thumbnailer` para Linux reutilizando la extracción.
