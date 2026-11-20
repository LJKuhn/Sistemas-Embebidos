/*
 * ============================================================
 * ArduinoRegistros.ino - ARCHIVO PRINCIPAL
 * Sistema SCADA con Registros Directos del ATmega2560
 * ============================================================
 *
 * Estructura modular del proyecto en archivos de cabecera (.h):
 *   - config_registros.h   : Constantes, macros y parámetros editables
 *   - variables_globales.h : Declaraciones de variables del sistema
 *   - hal_uart.h           : Driver USART0 a nivel registro (Raspberry Pi)
 *   - hal_timers.h         : Drivers de Timer0 (reloj) y Timer5 (muestreo)
 *   - hal_pines.h          : Control GPIO directo y medición de pulsos
 *   - control_proceso.h    : Lógica de bombas, reposición y mezcla
 *   - comunicacion.h       : Protocolo serial y comandos de Raspberry Pi
 *   - sensores_nivel.h     : Lectura ultrasónica y filtrado digital
 *   - hal_lcd.h            : Driver LCD 20x4 modo 4 bits (Puerto C, pines 30..35)
 *   - hal_teclado.h        : Driver Teclado Matricial 4x4 (Puerto A, pines 22..29)
 *   - interfaz_usuario.h   : Menús locales, visualización y carga de recetas
 *
 * Mapeo de pines Arduino Mega 2560:
 *   - Pines 0, 1   : Serial Raspberry Pi (PE0, PE1)
 *   - Pines 2, 3   : Caudalímetros con interrupción (PE4/INT4, PE5/INT5)
 *   - Pines 4..10  : Bombas, electroválvulas y motor mezclador
 *   - Pin 13       : Indicador LED / Reservado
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

// Base de tiempo (Timer0)
volatile unsigned long timer0_millis = 0;
volatile unsigned char timer0_fract = 0;
volatile unsigned long timer0_overflow_count = 0;

// Parámetros de calibración
float pulsosnecesarios1 = 1700.0;
float pulsosnecesarios2 = 11760.0;
float PORCENTAJE_CORTE_VACIADO = 5.0;

// Temporizadores de ciclo
unsigned long tiempoEnvio = 0;
unsigned long tiempoMonitoreo = 0;
unsigned long tiempoLecturaNivel = 0;
const unsigned long INTERVALO_LECTURA_NIVEL = 100;
unsigned long TInicioMezclado = 0;
unsigned long tiempoMezcladoAcumulado = 0;
unsigned long previousMillis = 0;
unsigned long TiempoMotorOn = 3000;
unsigned long TiempoMotorOff = 5000;

// Variables de comunicación
int g = 0;
char valor = 'F';
String estado;
byte flagTransmicion = 1;
byte continuar = 0;
int convinacion = 0;
int bomboSeleccionado = 0;
int valorMaxReposicion = 0;
byte activarMezcla = 0;
byte vaciar = 0;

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

// Interrupción de desbordamiento de Timer0 para mantener base de tiempo
ISR(TIMER0_OVF_vect) {
  unsigned long m = timer0_millis;
  unsigned char f = timer0_fract;
  m += MILLIS_INC;
  f += FRACT_INC;
  if (f >= FRACT_MAX) {
    f -= FRACT_MAX;
    m += 1;
  }
  timer0_fract = f;
  timer0_millis = m;
  timer0_overflow_count++;
}

// Interrupción periódica Timer5 (cada 250 ms) para procesar comandos seriales
ISR(TIMER5_COMPA_vect) {
  lectura();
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
  cli(); // Deshabilitar interrupciones durante configuración
  
  // 1. Inicializar base de tiempo (Timer0)
  configurar_timer0();
  sei(); // Habilitar interrupciones para que Timer0 funcione
  
  // 2. Inicializar puerto serie USART0
  configurar_uart0();
  uart0_enviar_println("ARDUINO_READY");

  // 3. Configurar puertos GPIO y estados iniciales
  configurar_pines_sensores();
  configurar_pines_actuadores();
  estado_inicial_actuadores();
  configurar_pines_caudalimetros();
  
  // 4. Configurar interrupciones de caudalímetros
  configurar_interrupciones_externas();

  // 5. Inicializar filtros de nivel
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

  // 6. Configurar temporizador de muestreo de comandos (Timer5)
  configurar_timer5();
  
  // 7. Inicializar interfaz de usuario local (LCD 20x4 + Teclado 4x4)
  ui_iniciar();
  
  uart0_enviar_println("SYSTEM_INITIALIZED");
}

// ============================================================
// BUCLE PRINCIPAL (LOOP)
// ============================================================

void loop() {
  // Monitoreo interno opcional
  if ((tiempoMonitoreo + 2000) <= mi_millis()) {
    // monitoreo();
    tiempoMonitoreo = mi_millis();
  }

  // Lectura de niveles y filtrado continuo
  if ((tiempoLecturaNivel + INTERVALO_LECTURA_NIVEL) <= mi_millis()) {
    nivel();
    filtrado();
    tiempoLecturaNivel = mi_millis();
  }

  // Transmisión periódica a Raspberry Pi cada 1 segundo
  if ((tiempoEnvio + 1000) <= mi_millis()) {
    enviarValores();
    tiempoEnvio = mi_millis();
  }

  // Control de procesos y actualización de caudal
  activacion();
  caudal();

  // Actualización de la interfaz de usuario local (LCD + Teclado)
  ui_actualizar();
}
