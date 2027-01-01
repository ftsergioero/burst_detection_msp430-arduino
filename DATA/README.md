# Datos

Las señales no se suben a GitHub: antes hay que confirmar el permiso de quienes las midieron.

## Conjunto para el modelo

Ventanas de 2 s a 200 Hz: 400 valores por fichero, en la escala del modelo y sin la media.

| Carpeta | Ventanas | Grabaciones |
|---|---|---|
| `entrenamiento/ruido` | 700 | 215 |
| `entrenamiento/ruptura` | 700 | 182 |
| `prueba/ruido` | 3289 | 59 |
| `prueba/ruptura` | 178 | 46 |

- **Reparto:** 80/20 por grabación y por campaña. Ninguna grabación está en los dos lados.
- **Rupturas:** hasta 4 ventanas por grabación, con la rotura a 0,3, 0,7, 1,1 y 1,5 s. No son independientes: los resultados se cuentan también por grabación.
- **Ruido:** ventanas sin solape, que terminan 0,1 s antes de la rotura o empiezan 4 s después.
- **Ruido largo:** 3154 de las 3289 ventanas de `prueba/ruido` son de este tipo y son fáciles. Las falsas alarmas se dan por separado para grupo 1, grupo 2 y largo.
- **Sin usar:** 1487 ventanas de la grabación larga TRAIN-6, para no desequilibrar el entrenamiento, y las 13 roturas de `Jaime_Test`, de otro tipo.

`indice.csv` indica de qué grabación e instante sale cada ventana y dónde está la rotura.

Se genera con `python3 MODEL/preparar_datos.py` a partir de `signals/tesis`. El inicio de cada rotura se detecta automáticamente y se revisó en las 228 gráficas; `g2_0.5Ls_x62` se corrigió a mano.

## Grabaciones

`signals/` tiene unas cuantas grabaciones completas para las pruebas de `TESTS/`. `signals/tesis/` tiene todas, con las carpetas originales.
