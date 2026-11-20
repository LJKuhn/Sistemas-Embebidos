#ifndef HAL_TIMERS_H
#define HAL_TIMERS_H

/*
 * ============================================================
 * hal_timers.h - Capa de Abstracción de Hardware: Temporizadores
 * ============================================================
 * Reemplaza las funciones de temporización y delays de Arduino:
 *   millis()              -> mi_millis()
 *   micros()              -> mi_micros()
 *   delay()               -> mi_delay()
 *   delayMicroseconds()   -> mi_delayMicroseconds()
 *   Timer5.initialize()   -> configurar_timer5()
 *
 * Registros utilizados:
 *   Timer0: TCCR0A, TCCR0B, TCNT0, TIMSK0, TIFR0
 *   Timer5: TCCR5A, TCCR5B, TCNT5, OCR5A, TIMSK5
 * ============================================================
 */

#include "config_registros.h"
#include "variables_globales.h"

void configurar_timer0(void);
void configurar_timer5(void);
unsigned long mi_millis(void);
unsigned long mi_micros(void);
void mi_delay(unsigned long ms);
void mi_delayMicroseconds(unsigned int us);

void configurar_timer0(void) {
  // Timer0 en modo normal (overflow cada 256 ticks)
  TCCR0A = 0x00;
  // Prescaler /64 (CS01=1, CS00=1) -> 16MHz / 64 = 250kHz (4us por tick)
  TCCR0B = (1 << CS01) | (1 << CS00);
  // Habilitar interrupción por desbordamiento TOIE0
  REGISTRO_SET_BIT(TIMSK0, TOIE0);
  TCNT0 = 0;
}

unsigned long mi_millis(void) {
  unsigned long m;
  uint8_t sreg_guardado = SREG;
  cli();
  m = timer0_millis;
  SREG = sreg_guardado;
  return m;
}

unsigned long mi_micros(void) {
  unsigned long m;
  uint8_t t;
  uint8_t sreg_guardado = SREG;
  cli();
  m = timer0_overflow_count;
  t = TCNT0;
  if ((TIFR0 & (1 << TOV0)) && (t < 255)) {
    m++;
  }
  SREG = sreg_guardado;
  return ((m << 8) + t) * 4;
}

void mi_delay(unsigned long ms) {
  unsigned long inicio = mi_millis();
  while ((mi_millis() - inicio) < ms);
}

void mi_delayMicroseconds(unsigned int us) {
  if (us == 0) return;
  
  if (us <= 16) {
    us <<= 2;
    if (us > 8) us -= 8;
    else return;
    
    __asm__ __volatile__ (
      "1: sbiw %0, 1" "\n\t"
      "brne 1b"        "\n\t"
      : "=w" (us)
      : "0" (us)
    );
  } else {
    unsigned long inicio = mi_micros();
    while ((mi_micros() - inicio) < us);
  }
}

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
