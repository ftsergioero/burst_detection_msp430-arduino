# Datos

`signals/` está en `.gitignore`: antes de publicar las grabaciones hay que confirmar el permiso de quienes las midieron.

| Ficheros | Frecuencia | Duración | Contenido |
|---|---|---|---|
| `g1_rotura_*` | 200 Hz | 10 s | Grupo 1 de la tesis: una rotura por fichero |
| `g2_rotura_*` | 400 Hz | 10 s | Grupo 2: una rotura por fichero, con el caudal de fuga en el nombre |
| `g2_ruido_*` | 400 Hz | 10 s | Grupo 2: sin rotura |

Están en la escala con la que se entrenó el modelo (la misma que recibe `ccw_extraer`), antes de restar la media.

Los originales están en la carpeta de la tesis: `All_signals/` y `My_signals/mediciones 2/`.
