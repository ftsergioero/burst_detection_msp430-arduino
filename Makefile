# Atajos del proyecto. Requiere uv (https://docs.astral.sh/uv); las pruebas, tambien gcc.
-include .env
PUERTO ?= 8765
export PUERTO

PY = uv run --no-project --python '>=3.12' --with-requirements "$(CURDIR)/MODEL/requirements.txt" python
export PY

.PHONY: ayuda interfaz datos entrenar comparar localizacion probar grabaciones placas
ayuda:
	@echo "make interfaz      abre el panel de entrenamiento en http://localhost:$(PUERTO)"
	@echo "make entrenar      entrena el modelo final y genera el codigo C del firmware"
	@echo "make comparar      compara los 10 tipos de modelo"
	@echo "make probar        comprueba el firmware en el PC"
	@echo "make grabaciones   guarda en el firmware grabaciones no vistas, para la autoprueba"
	@echo "make placas ARDUINO=/dev/ttyUSB0 MSP=/dev/ttyACM1   pasa las pruebas con las placas reales"
	@echo "make localizacion  simula la localizacion con dos sensores"
	@echo "make datos         vuelve a crear DATA/entrenamiento y DATA/prueba (los reemplaza)"

interfaz:
	$(PY) MODEL/interfaz.py

entrenar:
	$(PY) MODEL/entrenar_final.py

comparar:
	$(PY) MODEL/comparar_modelos.py

grabaciones:
	$(PY) MODEL/exportar_grabaciones.py

localizacion:
	$(PY) MODEL/simular_localizacion.py

probar:
	$(MAKE) -C TESTS

placas:
	$(MAKE) -C TESTS placas ARDUINO=$(ARDUINO) MSP=$(MSP) OPCIONES='$(OPCIONES)'

datos:
	$(PY) MODEL/preparar_datos.py
