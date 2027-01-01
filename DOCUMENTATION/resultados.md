# Resultados

Todo medido en el PC el 31-12-2026, con las grabaciones de la tesis. Nada se ha medido aún en la placa.

"Acierto" es la media del acierto en cada clase y grupo, para que el ruido largo, que es fácil, no infle la cifra.

## Por qué no se usa la SVM de la tesis

- El 62 de 62 se reproduce, pero depende del reparto: en 200 repartos al azar del mismo CSV la SVM acierta el 93,3 % de media y solo una vez el 100 %.
- El ruido de entrenamiento no incluía el del grupo 2. Cualquier modelo entrenado sin él da 88 falsas alarmas de 88 en ese ruido; no se arregla con más ventanas.

## Características

| Características (gradient boosting) | Validación | Campaña nueva |
|---|---|---|
| Wavelet + desviación típica | 97,9 % | 90,5 % |
| + energía de 1 a 3 Hz | 98,2 % | 90,8 % |
| **+ pico de 1 a 3 Hz** | **98,9 %** | **96,3 %** |

- Filtrar la señal antes de la wavelet no mejora nada, y un pasa-altas empeora: más de la mitad de la energía de la rotura está entre 1 y 3 Hz.
- La mejora en campañas nuevas viene casi toda de una campaña (0,5 L/s).
- El filtro necesita 32 bits. Con 16, el pico sale mal.

## Modelos

Validación anidada, con 564 combinaciones de hiperparámetros y el pico incluido.

| Modelo | Acierto | Campaña nueva | Memoria |
|---|---|---|---|
| Random forest | 98,9 % | 93,3 % | 148,7 KB |
| **Gradient boosting** | **98,9 %** | **96,6 %** | **18,2 KB** |
| Red neuronal | 98,2 % | 96,1 % | 2,9 KB |
| Árbol | 98,1 % | 92,1 % | 0,4 KB |
| SVM RBF | 97,8 % | 91,7 % | 37,1 KB |

Se usan 100 árboles de profundidad 2: 98,8 %, 96,3 % en campaña nueva y 6,2 KB.

## Detector continuo

Entrenado con la rotura en más posiciones y ruido solapado. Cifras en `parametros.md`. La alarma exige dos ventanas seguidas con más del 80 % de confianza: con una sola hay más falsas alarmas en el ruido del grupo 2.

En `Jaime_Test` (13 grabaciones de otro tipo, sin usar para entrenar) salta con la primera caída en 12, aunque en una tarda unos 2 s. En la otra, la alarma llega antes del golpe principal. También salta cuando la presión **sube** de golpe: un cambio de consumo brusco puede dar una falsa alarma.

## Localización

Simulación con dos sensores en 65,2 m y onda a 300 m/s, valor supuesto: error mediano de 0,3 m en el grupo 1 y 0,8 m en el grupo 2. Sin reflexiones ni cambios de forma de la onda, así que es optimista.
