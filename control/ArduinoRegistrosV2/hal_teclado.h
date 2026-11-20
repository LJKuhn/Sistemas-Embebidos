#ifndef HAL_TECLADO_H
#define HAL_TECLADO_H

/*
 * ============================================================
 * hal_teclado.h - Driver de Teclado Matricial 4x4
 * ============================================================
 * Manejo directo por registros de todo el Puerto A (sin librerías).
 *
 * Conexión física con Arduino Mega 2560 (Puerto A):
 *   - Filas (Rows):    Pines 22, 23, 24, 25 -> PA0, PA1, PA2, PA3
 *   - Columnas (Cols): Pines 26, 27, 28, 29 -> PA4, PA5, PA6, PA7
 *
 * Mapa de Teclas Estándar:
 *             Col 0(PA4)  Col 1(PA5)  Col 2(PA6)  Col 3(PA7)
 *   Fila 0(PA0):  [1]         [2]         [3]         [A]
 *   Fila 1(PA1):  [4]         [5]         [6]         [B]
 *   Fila 2(PA2):  [7]         [8]         [9]         [C]
 *   Fila 3(PA3):  [*]         [0]         [#]         [D]
 *
 * Principio de funcionamiento:
 *   - Filas (PA0..PA3) se configuran como ENTRADAS con PULL-UP interno (nivel 1 en reposo).
 *   - Columnas (PA4..PA7) se configuran como SALIDAS puestas normalmente en HIGH (1).
 *   - Para el barrido, se pone cada columna en LOW (0) una por una.
 *   - Si se presiona una tecla, la fila correspondiente se conecta a la columna activa y lee LOW (0).
 * ============================================================
 */

#include "config_registros.h"
#include "hal_timers.h"

// Prototipos
void teclado_iniciar(void);
char teclado_leer_tecla(void);
char teclado_obtener_tecla_cruda(void);

// Matriz de caracteres 4x4
static const char mapa_teclado[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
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
 * Retorna '\0' si no hay ninguna tecla presionada.
 */
char teclado_obtener_tecla_cruda(void) {
  for (uint8_t col = 0; col < 4; col++) {
    // Poner la columna actual en LOW (0) manteniendo las demás en HIGH (1)
    // Bits 4..7 del PORTA corresponden a columnas 0..3
    PORTA = (PORTA | 0xF0) & ~(1 << (PA4 + col));
    
    // Breve pausa para estabilización de capacitancia de pista
    mi_delayMicroseconds(5);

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
 * Lee una pulsación con filtro antirrebote (debounce) y detección de un solo pulso
 * (disparo único por pulsación para no repetir dígitos indefinidamente).
 */
char teclado_leer_tecla(void) {
  static char ultimaTeclaPresionada = '\0';
  static unsigned long tiempoUltimoCambio = 0;
  const unsigned long TIEMPO_ANTIRREBOTE = 40; // 40 milisegundos

  char teclaActual = teclado_obtener_tecla_cruda();

  if (teclaActual != ultimaTeclaPresionada) {
    if ((mi_millis() - tiempoUltimoCambio) > TIEMPO_ANTIRREBOTE) {
      tiempoUltimoCambio = mi_millis();
      ultimaTeclaPresionada = teclaActual;
      if (teclaActual != '\0') {
        return teclaActual; // Retorna la tecla una sola vez al presionarla
      }
    }
  }

  return '\0'; // Sin nueva pulsación
}

#endif // HAL_TECLADO_H
