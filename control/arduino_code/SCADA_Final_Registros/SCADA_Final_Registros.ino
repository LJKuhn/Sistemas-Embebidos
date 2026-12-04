/*
 * ============================================================
 * PROYECTO FINAL - SISTEMAS EMBEBIDOS
 * Sistema de Control de Planta de Dosificación y Mezcla de Fluidos
 * Firmware para Arduino Mega 2560 (Microcontrolador ATmega2560)
 * ============================================================
 *
 * Módulos implementados:
 *   - Control a bajo nivel mediante registros (GPIO, USART0, Timer5, INT4/5)
 *   - Interfaz HMI local autónoma con LCD 20x4 (Puerto C) y Teclado 4x4 (Puerto A)
 *   - Comunicación serie bidireccional con Raspberry Pi (Gateway IoT / SCADA Web)
 *   - Lazo cerrado de control para bombas, electroválvulas y mezclador
 *   - Lectura y filtrado digital de nivel (HC-SR04) y caudales (YF-S401)
 *
 * Mapeo de pines Arduino Mega 2560:
 *   - Pines 0, 1   : Serial Raspberry Pi (PE0, PE1)
 *   - Pines 2, 3   : Caudalímetros con interrupción externa (PE4/INT4, PE5/INT5)
 *   - Pines 4..10  : Bombas, electroválvulas y motor mezclador
 *   - Pin 13       : Indicador LED de estado
 *   - Pines 16..21 : Triggers y Echos de sensores ultrasónicos
 *   - Pines 22..29 : Teclado matricial 4x4 (Puerto A completo: PA0..PA7)
 *   - Pines 30..35 : Pantalla LCD 20x4 (Puerto C: PC7..PC2)
 * ============================================================
 */

// Inclusión de módulos
#include "config_registros.h"
#include "variables_globales.h"
#include "hal_uart.h"
#include "hal_timers.h"
#include "hal_pines.h"
#include "control_proceso.h"
#include "comunicacion.h"
#include "sensores_nivel.h"
#include "hal_lcd.h"
#include "hal_teclado.h"
#include "interfaz_usuario.h"

// ============================================================
// DEFINICIÓN DE VARIABLES GLOBALES
// ============================================================

// Parámetros de calibración
float pulsosnecesarios1 = 1700.0;
float pulsosnecesarios2 = 11760.0;
float PORCENTAJE_CORTE_VACIADO = 5.0;

// Temporizadores de ciclo
unsigned long tiempoMonitoreo = 0;
unsigned long tiempoLecturaNivel = 0;
const unsigned long INTERVALO_ENTRE_SENSORES = 65;  // ms; 3 sensores ~195 ms, igual que antes
unsigned long TInicioMezclado = 0;
unsigned long tiempoMezcladoAcumulado = 0;
unsigned long previousMillis = 0;
unsigned long TiempoMotorOn = 3000;
unsigned long TiempoMotorOff = 5000;

// Variables de comunicación y control de flujo
int g = 0;
char valor = 'F';
byte flagTransmicion = 1;
volatile uint8_t contadorTicks250ms = 0;
volatile uint8_t flagEnvioTelemetria = 0;
byte continuar = 0;
int convinacion = 0;
int bomboSeleccionado = 0;
int valorMaxReposicion = 0;
byte activarMezcla = 0;
byte mezclaPausada = 0;
byte vaciar = 0;
char accionRemotaPendiente = 0;  // Última acción recibida por serial para avisar en el LCD (0 = ninguna)

// Estados de actuadores
byte flagParadaR = 0;
byte flagR = 0;
byte flagM = 0;
byte EMezclador = 0;
byte EBomba1 = 0;
byte EBomba2 = 0;
byte EBombaM = 0;
byte EBombaR = 0;
byte EValvula1 = 0;
byte EValvula2 = 0;
byte EProceso = 0;
byte EBomboM = 0;
int horaRest = 0;
int minRest = 0;
int error = 0;
byte desechar = 0;
byte arranque2 = 0;
byte detener = 0;

// Control de nivel
int i = 0;
int x = 25;
int bandera1 = 0;
int trig = 16;
int eco = 17;

float duracion = 0.0;
float distancia = 0.0;
float distancia1 = 0.0;
float distancia2 = 0.0;
float distancia3 = 0.0;
float ultimaDistanciaValida1 = 28.0;
float ultimaDistanciaValida2 = 28.0;
float ultimaDistanciaValida3 = 28.0;
float constrainedPorcentaje1 = 0.0;
float constrainedPorcentaje2 = 0.0;
float constrainedPorcentaje3 = 0.0;
float Fporcentaje1 = 0.0;
float Fporcentaje2 = 0.0;
float Fporcentaje3 = 0.0;

// Arreglos y medias para filtrado
float readings1[NUM_READINGS];
float readings2[NUM_READINGS];
float readings3[NUM_READINGS];
int readIndex = 0;
float total1 = 0;
float total2 = 0;
float total3 = 0;
float average1 = 0;
float average2 = 0;
float average3 = 0;
float smoothed1 = 0;
float smoothed2 = 0;
float smoothed3 = 0;
bool initialized1 = false;
bool initialized2 = false;
bool initialized3 = false;

// Variables de caudal
volatile double waterFlow1 = 0.0;
volatile double waterFlow2 = 0.0;
double Ingrediente1 = 0.0;
double Ingrediente2 = 0.0;
double cantidad1 = 0.0;
double cantidad2 = 0.0;
double liquido1 = 0.0;
double liquido2 = 0.0;
int bandera_c = 1;
byte terminoLlenadoLiquido1 = 0;
byte terminoLlenadoLiquido2 = 0;

// Variables de tiempo de mezclado
int TiempoHor = 0;
int TiempoMin = 0;
long TiempoHorUso = 0;
long TiempoMinUso = 0;
byte MotorOn = 1;
byte MotorOff = 0;

// ============================================================
// RUTINAS DE SERVICIO DE INTERRUPCIÓN (ISRs)
// ============================================================

// Interrupción de recepción USART0: almacena cada byte entrante en buffer circular
ISR(USART0_RX_vect) {
  uart0_rx_isr();
}

// Interrupción periódica Timer5: base de 250 ms; cada 4 interrupciones (1 s) se habilita
// el envío de la telemetría
ISR(TIMER5_COMPA_vect) {
  contadorTicks250ms++;
  if (contadorTicks250ms >= 4) {
    contadorTicks250ms = 0;
    flagEnvioTelemetria = 1;
  }
}

// Interrupción externa INT4 para caudalímetro 1 (Pin 2 = PE4)
ISR(INT4_vect) {
  pulse1();
}

// Interrupción externa INT5 para caudalímetro 2 (Pin 3 = PE5)
ISR(INT5_vect) {
  pulse2();
}

// ============================================================
// CONFIGURACIÓN (SETUP)
// ============================================================

void setup() {
  // 1. Inicializar puerto serie USART0 mediante registros
  configurar_uart0();
  uart0_enviar_println("ARDUINO_READY");

  // 2. Precargar relés en HIGH antes de pasar a salida (evita pulso LOW al reiniciar)
  estado_inicial_actuadores();
  configurar_pines_actuadores();
  configurar_pines_sensores();
  configurar_pines_caudalimetros();
  
  // 3. Configurar interrupciones de caudalímetros
  configurar_interrupciones_externas();

  // 4. Inicializar filtros de nivel
  for (int K = 0; K < NUM_READINGS; K++) {
    readings1[K] = 28.0;
    readings2[K] = 28.0;
    readings3[K] = 28.0;
  }
  total1 = 28.0 * NUM_READINGS;
  total2 = 28.0 * NUM_READINGS;
  total3 = 28.0 * NUM_READINGS;
  smoothed1 = 28.0;
  smoothed2 = 28.0;
  smoothed3 = 28.0;
  initialized1 = true;
  initialized2 = true;
  initialized3 = true;

  // 5. Configurar temporizador de muestreo de comandos (Timer5)
  configurar_timer5();
  
  // 6. Inicializar interfaz de usuario local (LCD 20x4 + Teclado 4x4)
  ui_iniciar();
  
  uart0_enviar_println("SISTEMA_LISTO");
}

// ============================================================
// BUCLE PRINCIPAL (LOOP)
// ============================================================

void loop() {
  // Lectura no bloqueante de comandos recibidos por USART0 en buffer circular
  lectura();

  // Monitoreo interno opcional
  if ((tiempoMonitoreo + 2000) <= millis()) {
    // monitoreo();
    tiempoMonitoreo = millis();
  }

  // Lectura de niveles: un sensor por vuelta, sin bloqueo.
  // Al completar los tres sensores se aplica el filtrado.
  if ((millis() - tiempoLecturaNivel) >= INTERVALO_ENTRE_SENSORES) {
    tiempoLecturaNivel = millis();
    if (nivel()) {
      filtrado();
    }
  }

  // Transmisión periódica a Raspberry Pi cada 1 segundo
  if (flagEnvioTelemetria) {
    flagEnvioTelemetria = 0;
    enviarValores();
  }

  // Control de procesos y actualización de caudal
  activacion();
  caudal();

  // Actualización de la interfaz de usuario local (LCD + Teclado)
  ui_actualizar();
}
