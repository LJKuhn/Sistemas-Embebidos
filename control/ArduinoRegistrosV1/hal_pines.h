#ifndef HAL_PINES_H
#define HAL_PINES_H

/*
 * ============================================================
 * hal_pines.h - Capa de Abstracción de Hardware: Pines GPIO
 * ============================================================
 * Mapeo de pines a registros DDRx, PORTx, PINx:
 *   - pinMode() -> DDRx (1 = Salida, 0 = Entrada)
 *   - digitalWrite() -> PORTx
 *   - digitalRead() / pulseIn() -> PINx
 *
 * Mapeo físico Arduino Mega 2560:
 *   Pin 2:  PE4 (INT4)   - Caudalímetro 1
 *   Pin 3:  PE5 (INT5)   - Caudalímetro 2
 *   Pin 4:  PG5          - Bomba Mezcla
 *   Pin 5:  PE3          - Bomba Depósito 1
 *   Pin 6:  PH3          - Bomba Depósito 2
 *   Pin 7:  PH4          - Motor Mezclador
 *   Pin 8:  PH5          - Electroválvula Bombo 2
 *   Pin 9:  PH6          - Bomba Reposición (Camión)
 *   Pin 10: PB4          - Electroválvula Bombo 1
 *   Pin 13: PB7          - LED / Reservado
 *   Pin 16: PH1          - Trigger Bombo 2
 *   Pin 17: PH0          - Echo Bombo 2
 *   Pin 18: PD3          - Trigger Bombo Mezcla
 *   Pin 19: PD2          - Echo Bombo Mezcla
 *   Pin 20: PD1          - Trigger Bombo 1
 *   Pin 21: PD0          - Echo Bombo 1
 * ============================================================
 */

#include "config_registros.h"
#include "hal_timers.h"

// Prototipos
void configurar_pines_sensores(void);
void configurar_pines_actuadores(void);
void configurar_pines_caudalimetros(void);
void configurar_interrupciones_externas(void);
void estado_inicial_actuadores(void);

// Funciones de actuadores (Relés activos en LOW)
void pin4_HIGH(void);   void pin4_LOW(void);
void pin5_HIGH(void);   void pin5_LOW(void);
void pin6_HIGH(void);   void pin6_LOW(void);
void pin7_HIGH(void);   void pin7_LOW(void);
void pin8_HIGH(void);   void pin8_LOW(void);
void pin9_HIGH(void);   void pin9_LOW(void);
void pin10_HIGH(void);  void pin10_LOW(void);
void pin13_HIGH(void);  void pin13_LOW(void);

// Control de triggers y echos ultrasónicos
void trigger_HIGH(int pinTrig);
void trigger_LOW(int pinTrig);
volatile uint8_t* obtener_echo_registro(int pinEcho);
uint8_t obtener_echo_bit(int pinEcho);

// Medición de pulsos y utilidades
unsigned long mi_pulseIn(volatile uint8_t* pinReg, uint8_t pinBit, unsigned long timeout_us);
float mi_constrain(float valor, float minimo, float maximo);

void configurar_pines_sensores(void) {
  // Echo como entradas (DDRx bit = 0)
  REGISTRO_CLEAR_BIT(DDRH, PH0);  // Pin 17
  REGISTRO_CLEAR_BIT(DDRD, PD2);  // Pin 19
  REGISTRO_CLEAR_BIT(DDRD, PD0);  // Pin 21
  
  // Triggers como salidas (DDRx bit = 1)
  REGISTRO_SET_BIT(DDRH, PH1);    // Pin 16
  REGISTRO_SET_BIT(DDRD, PD3);    // Pin 18
  REGISTRO_SET_BIT(DDRD, PD1);    // Pin 20
}

void configurar_pines_actuadores(void) {
  REGISTRO_SET_BIT(DDRG, PG5);    // Pin 4
  REGISTRO_SET_BIT(DDRE, PE3);    // Pin 5
  REGISTRO_SET_BIT(DDRH, PH3);    // Pin 6
  REGISTRO_SET_BIT(DDRH, PH4);    // Pin 7
  REGISTRO_SET_BIT(DDRH, PH5);    // Pin 8
  REGISTRO_SET_BIT(DDRH, PH6);    // Pin 9
  REGISTRO_SET_BIT(DDRB, PB4);    // Pin 10
  REGISTRO_SET_BIT(DDRB, PB7);    // Pin 13
}

void configurar_pines_caudalimetros(void) {
  // Configurar como entradas con Pull-up interno activo (DDR=0, PORT=1)
  REGISTRO_CLEAR_BIT(DDRE, PE4);  // Pin 2
  REGISTRO_SET_BIT(PORTE, PE4);
  REGISTRO_CLEAR_BIT(DDRE, PE5);  // Pin 3
  REGISTRO_SET_BIT(PORTE, PE5);
}

void configurar_interrupciones_externas(void) {
  // Configurar INT4 (pin 2) e INT5 (pin 3) para flanco ascendente (RISING): ISCn1=1, ISCn0=1
  REGISTRO_SET_BIT(EICRB, ISC41);
  REGISTRO_SET_BIT(EICRB, ISC40);
  REGISTRO_SET_BIT(EICRB, ISC51);
  REGISTRO_SET_BIT(EICRB, ISC50);
  // Habilitar interrupciones externas en el registro EIMSK
  REGISTRO_SET_BIT(EIMSK, INT4);
  REGISTRO_SET_BIT(EIMSK, INT5);
}

void estado_inicial_actuadores(void) {
  // Relés activos en bajo: HIGH = Apagado
  pin4_HIGH();
  pin5_HIGH();
  pin6_HIGH();
  pin7_HIGH();
  pin8_HIGH();
  pin9_HIGH();
  pin10_HIGH();
  pin13_LOW();
}

// Implementación de actuadores individuales
void pin4_HIGH(void) { REGISTRO_SET_BIT(PORTG, PG5); }
void pin4_LOW(void)  { REGISTRO_CLEAR_BIT(PORTG, PG5); }

void pin5_HIGH(void) { REGISTRO_SET_BIT(PORTE, PE3); }
void pin5_LOW(void)  { REGISTRO_CLEAR_BIT(PORTE, PE3); }

void pin6_HIGH(void) { REGISTRO_SET_BIT(PORTH, PH3); }
void pin6_LOW(void)  { REGISTRO_CLEAR_BIT(PORTH, PH3); }

void pin7_HIGH(void) { REGISTRO_SET_BIT(PORTH, PH4); }
void pin7_LOW(void)  { REGISTRO_CLEAR_BIT(PORTH, PH4); }

void pin8_HIGH(void) { REGISTRO_SET_BIT(PORTH, PH5); }
void pin8_LOW(void)  { REGISTRO_CLEAR_BIT(PORTH, PH5); }

void pin9_HIGH(void) { REGISTRO_SET_BIT(PORTH, PH6); }
void pin9_LOW(void)  { REGISTRO_CLEAR_BIT(PORTH, PH6); }

void pin10_HIGH(void) { REGISTRO_SET_BIT(PORTB, PB4); }
void pin10_LOW(void)  { REGISTRO_CLEAR_BIT(PORTB, PB4); }

void pin13_HIGH(void) { REGISTRO_SET_BIT(PORTB, PB7); }
void pin13_LOW(void)  { REGISTRO_CLEAR_BIT(PORTB, PB7); }

void trigger_HIGH(int pinTrig) {
  switch (pinTrig) {
    case 16: REGISTRO_SET_BIT(PORTH, PH1); break;
    case 18: REGISTRO_SET_BIT(PORTD, PD3); break;
    case 20: REGISTRO_SET_BIT(PORTD, PD1); break;
  }
}

void trigger_LOW(int pinTrig) {
  switch (pinTrig) {
    case 16: REGISTRO_CLEAR_BIT(PORTH, PH1); break;
    case 18: REGISTRO_CLEAR_BIT(PORTD, PD3); break;
    case 20: REGISTRO_CLEAR_BIT(PORTD, PD1); break;
  }
}

volatile uint8_t* obtener_echo_registro(int pinEcho) {
  switch (pinEcho) {
    case 17: return &PINH;
    case 19: return &PIND;
    case 21: return &PIND;
    default: return &PINH;
  }
}

uint8_t obtener_echo_bit(int pinEcho) {
  switch (pinEcho) {
    case 17: return PH0;
    case 19: return PD2;
    case 21: return PD0;
    default: return 0;
  }
}

unsigned long mi_pulseIn(volatile uint8_t* pinReg, uint8_t pinBit, unsigned long timeout_us) {
  unsigned long inicio_espera = mi_micros();
  
  // Esperar a que el pin baje si ya estaba en HIGH
  while ((*pinReg >> pinBit) & 1) {
    if ((mi_micros() - inicio_espera) >= timeout_us) return 0;
  }
  
  // Esperar el inicio del flanco ascendente (HIGH)
  while (!((*pinReg >> pinBit) & 1)) {
    if ((mi_micros() - inicio_espera) >= timeout_us) return 0;
  }
  unsigned long inicio_pulso = mi_micros();
  
  // Esperar el flanco descendente (LOW)
  while ((*pinReg >> pinBit) & 1) {
    if ((mi_micros() - inicio_espera) >= timeout_us) return 0;
  }
  
  return mi_micros() - inicio_pulso;
}

float mi_constrain(float valor, float minimo, float maximo) {
  if (valor < minimo) return minimo;
  if (valor > maximo) return maximo;
  return valor;
}

#endif // HAL_PINES_H
