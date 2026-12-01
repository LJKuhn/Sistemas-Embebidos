#ifndef HAL_TIMERS_H
#define HAL_TIMERS_H

/*
 * ============================================================
 * hal_timers.h - Configuración de temporizadores de hardware
 * ============================================================
 * Configuración del Timer5 de 16 bits en modo CTC (Clear Timer on Compare Match)
 * con prescaler /64 para generar una base de tiempo periódica exacta cada 250 ms,
 * utilizada para el muestreo y procesamiento de comandos seriales.
 * con prescaler /64 para generar una base de tiempo periódica exacta cada 250 ms.
 * ============================================================
 */

#include "config_registros.h"
#include "variables_globales.h"

void configurar_timer5(void);

void configurar_timer5(void) {
  // Configuración de Timer5 en modo CTC (Clear Timer on Compare Match)
  // Base de 250 ms: 250000 us / 4 us por tick = 62500 ticks -> OCR5A = 62499
  TCCR5A = 0x00;
  TCCR5B = 0x00;
  TCNT5 = 0;
  OCR5A = 62499;
  // WGM52 = 1 (Modo CTC con OCR5A), CS51=1, CS50=1 (Prescaler /64)
  TCCR5B = (1 << WGM52) | (1 << CS51) | (1 << CS50);
  // Habilitar interrupción por comparación en OCR5A (OCIE5A)
  REGISTRO_SET_BIT(TIMSK5, OCIE5A);
}

#endif // HAL_TIMERS_H
