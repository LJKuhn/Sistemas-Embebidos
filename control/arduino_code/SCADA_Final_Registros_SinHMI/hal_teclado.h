#ifndef HAL_TECLADO_H
#define HAL_TECLADO_H

/*
 * ============================================================
 * hal_teclado.h - Driver para Teclado Matricial 4x4
 * ============================================================
 * Barrido y lectura directa por registros sobre el Puerto A completo.
 *
 * Mapeo de pines en Arduino Mega 2560 (Puerto A):
 *   - Filas (Entradas con pull-up interna activa):
 *       Fila 1: Pin 22 -> PA0
 *       Fila 2: Pin 23 -> PA1
 *       Fila 3: Pin 24 -> PA2
 *       Fila 4: Pin 25 -> PA3
 *   - Columnas (Salidas para barrido en nivel bajo):
 *       Columna 1: Pin 26 -> PA4
 *       Columna 2: Pin 27 -> PA5
 *       Columna 3: Pin 28 -> PA6
 *       Columna 4: Pin 29 -> PA7
 * ============================================================
 */

#include "config_registros.h"
#include "hal_timers.h"

// Prototipos
void teclado_iniciar(void);
char teclado_leer_tecla(void);
char teclado_obtener_tecla_cruda(void);

// Matriz de caracteres 4x4
// Mapa ajustado al cableado real del teclado: el conector quedó invertido,
// por eso filas y columnas aparecen traspuestas y en orden inverso.
// Índices: mapa_teclado[fila PA0..PA3][columna PA4..PA7]
static const char mapa_teclado[4][4] = {
  {'D', 'C', 'B', 'A'},
  {'#', '9', '6', '3'},
  {'0', '8', '5', '2'},
  {'*', '7', '4', '1'}
};

/*
 * Inicializa el Puerto A para el teclado matricial
 */
void teclado_iniciar(void) {
  // Filas (PA0..PA3) como ENTRADAS (bits 0..3 en 0)
  DDRA &= 0xF0;
  // Habilitar resistencias Pull-Up internas en las filas (bits 0..3 en 1)
  PORTA |= 0x0F;

  // Columnas (PA4..PA7) como SALIDAS (bits 4..7 en 1)
  DDRA |= 0xF0;
  // Dejar todas las columnas en HIGH (1) por defecto
  PORTA |= 0xF0;
}

/*
 * Realiza un barrido completo de la matriz y retorna el carácter presionado en este instante
 */
char teclado_obtener_tecla_cruda(void) {
  for (uint8_t col = 0; col < 4; col++) {
    // Poner la columna actual en LOW (0) manteniendo las demás en HIGH (1)
    PORTA = (PORTA | 0xF0) & ~(1 << (PA4 + col));
    
    // Breve pausa para estabilización
    delayMicroseconds(5);

    // Leer el estado de las filas (nibble bajo de PINA)
    uint8_t filas = PINA & 0x0F;

    // Verificar si alguna fila está en 0 (tecla presionada)
    for (uint8_t fila = 0; fila < 4; fila++) {
      if (!(filas & (1 << fila))) {
        // Restaurar columnas a HIGH antes de salir
        PORTA |= 0xF0;
        return mapa_teclado[fila][col];
      }
    }

    // Restaurar columna a HIGH
    PORTA |= (1 << (PA4 + col));
  }

  // Ninguna tecla detectada
  PORTA |= 0xF0;
  return '\0';
}

/*
 * Lee una pulsación con filtro antirrebote (debounce) usando millis()
 */
char teclado_leer_tecla(void) {
  static char ultimaTeclaPresionada = '\0';
  static unsigned long tiempoUltimoCambio = 0;
  const unsigned long TIEMPO_ANTIRREBOTE = 40; // 40 ms

  char teclaActual = teclado_obtener_tecla_cruda();

  if (teclaActual != ultimaTeclaPresionada) {
    if ((millis() - tiempoUltimoCambio) > TIEMPO_ANTIRREBOTE) {
      tiempoUltimoCambio = millis();
      ultimaTeclaPresionada = teclaActual;
      if (teclaActual != '\0') {
        return teclaActual;
      }
    }
  }

  return '\0';
}

#endif // HAL_TECLADO_H
