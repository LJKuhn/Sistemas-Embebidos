#ifndef CONFIG_REGISTROS_H
#define CONFIG_REGISTROS_H

/*
 * ============================================================
 * config_registros.h - Configuración general y macros de bajo nivel
 * ============================================================
 * Definición de macros para manejo de bits en registros del ATmega2560,
 * parámetros de comunicación serial USART0 y constantes de filtrado.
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
// Con modo U2X (doble velocidad) para reducir error frente al modo normal (-3.5% vs +2.1%):
// UBRR = (F_CPU / (8 * BAUD)) - 1 = (16000000 / (8 * 115200)) - 1 ≈ 16 (error +2.1% según datasheet)
#define UBRR_VALOR 16
#define UART_RX_BUFFER_SIZE 64


// ============================================================
// INTERRUPTOR DE COMPILACIÓN DE LA HMI
// ============================================================

// Interruptor de compilación de la HMI (LCD 20x4 + teclado 4x4)
// 1 = firmware completo con control local; 0 = solo control remoto (comparación de memoria con el original)
#define HMI_HABILITADA 0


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
