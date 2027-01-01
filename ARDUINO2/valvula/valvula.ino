/* Valvula en lazo cerrado (Arduino Uno): cierra cuando el MSP430 detecta una
 * rotura y solo abre al pulsar el boton de rearme.
 *
 * Necesita la biblioteca LiquidCrystal_I2C (Frank de Brabander). */
#include <LiquidCrystal_I2C.h>
#include "config.h"
#include "control.h"

const uint16_t PASO_US = 1200;       // medio paso del 28BYJ-48
const int UMBRAL_LINEA = 307;        // 1,5 V: separa 0 y 3,3 V

LiquidCrystal_I2C lcd(LCD_DIRECCION, 16, 2);
Control control(POS_ABIERTA, POS_CERRADA);

void mover_motor(int8_t giro)
{
    static const uint8_t SECUENCIA[8] = {1, 3, 2, 6, 4, 12, 8, 9};
    static uint8_t fase;
    static uint32_t ultimo;

    if (giro == 0) {                 // sin corriente: la reductora aguanta la posicion
        for (uint8_t i = 0; i < 4; i++) digitalWrite(PIN_MOTOR[i], LOW);
        return;
    }
    if (micros() - ultimo < PASO_US) return;
    ultimo = micros();
    fase = (fase + giro * SENTIDO) & 7;
    for (uint8_t i = 0; i < 4; i++) digitalWrite(PIN_MOTOR[i], SECUENCIA[fase] >> i & 1);
}

void luz(bool rojo, bool verde, bool azul)
{
    digitalWrite(PIN_ROJO, rojo);
    digitalWrite(PIN_VERDE, verde);
    digitalWrite(PIN_AZUL, azul);
}

void mostrar()
{
    static const char *const VALVULA[] = {
        "Valvula abierta ", "Cerrando...     ", "Valvula cerrada ", "Abriendo...     ", "VALVULA ATASCADA"
    };
    static int8_t anterior = -1;
    bool parpadeo = millis() / 250 & 1;
    int8_t ahora = control.estado * 4 + control.cerrar * 2 + control.hay_latido;

    if (control.estado == ATASCADA) luz(parpadeo, false, false);
    else if (control.cerrar) luz(true, false, false);
    else if (!control.hay_latido) luz(false, false, parpadeo);
    else luz(false, true, false);
    digitalWrite(PIN_ZUMBADOR, (control.estado == ATASCADA || control.estado == CERRANDO) && parpadeo);

    if (ahora == anterior) return;   // la pantalla es lenta: solo se escribe si algo cambia
    anterior = ahora;
    lcd.setCursor(0, 0);
    lcd.print(control.cerrar ? "ROTURA DETECTADA" : control.hay_latido ? "Presion normal  " : "Sin senal       ");
    lcd.setCursor(0, 1);
    lcd.print(VALVULA[control.estado]);
}

void setup()
{
    for (uint8_t i = 0; i < 4; i++) pinMode(PIN_MOTOR[i], OUTPUT);
    pinMode(PIN_ROJO, OUTPUT);
    pinMode(PIN_VERDE, OUTPUT);
    pinMode(PIN_AZUL, OUTPUT);
    pinMode(PIN_ZUMBADOR, OUTPUT);
    pinMode(PIN_BOTON, INPUT_PULLUP);
    pinMode(PIN_REARME, INPUT);      // suelto
    Serial.begin(115200);
    lcd.init();
    lcd.backlight();
}

void loop()
{
    static uint32_t informe;
    Entradas e;

    e.ms = millis();
    e.alarma = analogRead(PIN_ALARMA) > UMBRAL_LINEA;
    e.latido = analogRead(PIN_LATIDO) > UMBRAL_LINEA;
    e.boton = digitalRead(PIN_BOTON) == LOW;
    e.posicion = analogRead(PIN_POSICION);
    control.actualizar(e);

    mover_motor(control.giro);
    digitalWrite(PIN_REARME, LOW);
    pinMode(PIN_REARME, control.pedir_rearme ? OUTPUT : INPUT);
    mostrar();

    if (e.ms - informe >= 500) {     // para calibrar y para registrar las pruebas
        informe = e.ms;
        Serial.print(F("valvula,"));
        Serial.print(control.estado);
        Serial.print(',');
        Serial.println(e.posicion);
    }
}
