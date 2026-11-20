#ifndef CONFIG_REGISTROS_H
#define CONFIG_REGISTROS_H

/*
 * ============================================================
 * config_registros.h - Versión V3 (Temporización estándar Arduino)
 * ============================================================
 * Definiciones base del sistema: macros de manipulación de bits,
 * constantes de configuración del USART0 y parámetros editables
 * del sistema SCADA.
 *
 * Utiliza millis(), micros(), delay(), delayMicroseconds() nativos
 * de Arduino para la base temporal.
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
