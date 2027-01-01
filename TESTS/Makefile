# Pruebas del firmware en el PC (rama sin LEA de DSPLib). Requiere gcc y Python 3 con numpy.
PY  ?= python3
FW   = ../MSP430/detector
B    = build
DSP  = $(shell find $(FW)/dsplib/source -name '*.c' ! -path '*/lea/*')
INC  = -Istubs -I$(FW)/src -isystem $(FW)/dsplib/include
CC_  = $(CC) -std=gnu11 -O2 $(INC)
SANO = -Wall -Wextra -Wno-unknown-pragmas -fsanitize=undefined,address -fno-sanitize-recover=all

.PHONY: todo detector original cadena valvula evaluar placas limpiar
todo: detector original cadena valvula

# El detector nuevo da lo mismo en C y en Python.
detector: $(B)/detector_pc
	$(PY) comparar_detector.py $<

# ccw.c da lo mismo que el firmware de la tesis.
original: $(B)/comparar_firmware
	$(PY) ventanas.py > $(B)/ventanas.txt
	$< < $(B)/ventanas.txt > /dev/null

# El montaje completo simulado: PWM del Arduino, divisor, ADC y detector.
cadena: $(B)/cadena_pc
	$(PY) probar_cadena.py $<

# Logica de cierre y rearme de la valvula.
valvula: $(B)/control_pc
	$<

# Con las placas conectadas: make placas ARDUINO=/dev/ttyUSB0 MSP=/dev/ttyACM1
placas:
	$(PY) probar_placas.py $(ARDUINO) $(MSP) $(OPCIONES)

# SVM de la tesis con ventana deslizante sobre grabaciones reales.
evaluar:
	$(PY) evaluar_deslizante.py

$(B):
	mkdir -p $@

$(B)/detector_pc: detector_pc.c $(addprefix $(FW)/src/,detector.c arboles.c banda.c ccw.c) $(DSP) $(wildcard $(FW)/src/*.h) | $(B)
	$(CC_) $(SANO) $(filter %.c,$^) -o $@

$(B)/cadena_pc: cadena_pc.c $(addprefix $(FW)/src/,decimador.c detector.c arboles.c banda.c ccw.c) $(DSP) $(wildcard $(FW)/src/*.h) ../ARDUINO1/simulador/modulador.h | $(B)
	$(CC_) $(SANO) -I../ARDUINO1/simulador $(filter %.c,$^) -lm -o $@

$(B)/control_pc: control_pc.cpp ../ARDUINO2/valvula/control.h | $(B)
	$(CXX) -std=c++11 -O2 -Wall -Wextra -fsanitize=undefined,address -I../ARDUINO2/valvula $< -o $@

# El original no inicializa fillParams.value: aqui se pone a 0 para que sea repetible.
$(B)/modular_corregido.c: ../MSP430/original_tesis/modular.c | $(B)
	sed 's/msp_fill_q15(&fillParams, &input/fillParams.value = 0; &/' $< > $@

$(B)/comparar_firmware: comparar_firmware.c $(B)/modular_corregido.c $(FW)/src/ccw.c $(FW)/src/svm.c $(DSP) | $(B)
	$(CC_) -w -I$(B) -I../MSP430/original_tesis comparar_firmware.c $(FW)/src/ccw.c $(FW)/src/svm.c $(DSP) -lm -o $@

limpiar:
	rm -rf $(B)
