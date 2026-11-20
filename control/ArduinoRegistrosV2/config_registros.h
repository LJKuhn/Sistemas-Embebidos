#ifndef CONFIG_REGISTROS_H
#define CONFIG_REGISTROS_H

/*
 * ============================================================
 * config_registros.h
 * ============================================================
 * Definiciones base del sistema: macros de manipulación de bits,
 * constantes de configuración del USART0, Timer0 y parámetros
 * editables del sistema SCADA.
 *
 * NO se incluye ninguna librería externa.
 * Los registros del ATmega2560 ya están mapeados por el compilador
 * AVR-GCC (a través de <avr/io.h> incluido automáticamente).
 * ============================================================
 */

// ============================================================
// MACROS AUXILIARES PARA MANIPULACIÓN DE BITS
// ============================================================

// Poner un bit en 1 en un registro
#define REGISTRO_SET_BIT(reg, bit)    ((reg) |=  (1 << (bit)))

// Poner un bit en 0 en un registro
#define REGISTRO_CLEAR_BIT(reg, bit)  ((reg) &= ~(1 << (bit)))

// Leer el valor de un bit (retorna 0 o 1)
#define REGISTRO_READ_BIT(reg, bit)   (((reg) >> (bit)) & 1)


// ============================================================
// CONFIGURACIÓN DE COMUNICACIÓN SERIAL (USART0)
// ============================================================

#define BAUD_RATE 115200
// Con modo U2X (doble velocidad) para mejor precisión (error 0.2%):
// UBRR = (F_CPU / (8 * BAUD)) - 1 = (16000000 / (8 * 115200)) - 1 ≈ 16
#define UBRR_VALOR 16


// ============================================================
// CONSTANTES PARA TIMER0 (base de tiempo millis/micros)
// ============================================================
// Timer0 con prescaler /64 a 16MHz:
//   Tick = 4 us, Overflow cada 256 ticks = 1024 us ≈ 1.024 ms
#define FRACT_INC 3      // Parte fraccionaria por overflow
#define FRACT_MAX 125    // Umbral para sumar 1 ms extra
#define MILLIS_INC 1     // Milisegundos enteros por overflow


// ============================================================
// CONSTANTES DE FILTRADO ESTADÍSTICO
// ============================================================

#define NUM_READINGS 10  // Número de lecturas a promediar
#define ALPHA 0.8        // Factor suavizado exponencial (0-1)


// ============================================================
// PARÁMETROS GLOBALES EDITABLES (extern, definidos en .ino)
// ============================================================

extern float pulsosnecesarios1;        // Caudalímetro 1 (default: 1700.0)
extern float pulsosnecesarios2;        // Caudalímetro 2 (default: 11760.0)
extern float PORCENTAJE_CORTE_VACIADO; // Corte de vaciado (default: 5.0%)

#endif // CONFIG_REGISTROS_H
