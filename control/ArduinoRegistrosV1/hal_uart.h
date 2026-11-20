#ifndef HAL_UART_H
#define HAL_UART_H

/*
 * ============================================================
 * hal_uart.h - Capa de Abstracción de Hardware: UART0
 * ============================================================
 * Reemplaza las funciones de la clase Serial de Arduino por
 * acceso directo a los registros USART0 del ATmega2560:
 *   Serial.begin()     -> configurar_uart0()
 *   Serial.print()     -> uart0_enviar_cadena / entero / float
 *   Serial.println()   -> uart0_enviar_println
 *   Serial.read()      -> uart0_leer_byte_con_peek()
 *   Serial.available() -> uart0_disponible_con_peek()
 *   Serial.peek()      -> uart0_peek()
 *
 * Registros utilizados:
 *   UCSR0A (U2X0, UDRE0, RXC0)
 *   UCSR0B (RXEN0, TXEN0)
 *   UCSR0C (UCSZ01, UCSZ00)
 *   UBRR0H / UBRR0L
 *   UDR0
 * ============================================================
 */

#include "config_registros.h"

// Prototipos
void configurar_uart0(void);
void uart0_enviar_byte(unsigned char dato);
void uart0_enviar_cadena(const char* cadena);
void uart0_enviar_entero(long valor);
void uart0_enviar_float(float valor, int decimales);
void uart0_enviar_println(const char* cadena);

unsigned char uart0_disponible(void);
unsigned char uart0_leer_byte(void);
unsigned char uart0_peek(void);
unsigned char uart0_leer_byte_con_peek(void);
unsigned char uart0_disponible_con_peek(void);

// Buffer interno de 1 byte para implementar peek nativo
static unsigned char peek_buffer = 0;
static unsigned char peek_disponible = 0;

void configurar_uart0(void) {
  cli(); // Desactivar interrupciones globales temporalmente
  
  // Habilitar doble velocidad (U2X0 = 1) para reducir error a 0.2% en 115200 baud
  REGISTRO_SET_BIT(UCSR0A, U2X0);
  
  UBRR0H = (unsigned char)(UBRR_VALOR >> 8);
  UBRR0L = (unsigned char)(UBRR_VALOR);
  
  // Habilitar recepción (RXEN0) y transmisión (TXEN0)
  UCSR0B = (1 << RXEN0) | (1 << TXEN0);
  
  // Configurar trama: 8 bits de datos, sin paridad, 1 bit de parada (8N1)
  UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
  
  sei(); // Restaurar interrupciones
}

void uart0_enviar_byte(unsigned char dato) {
  // Esperar hasta que el buffer de transmisión esté vacío (UDRE0 = 1)
  while (!(UCSR0A & (1 << UDRE0)));
  UDR0 = dato;
}

void uart0_enviar_cadena(const char* cadena) {
  while (*cadena) {
    uart0_enviar_byte(*cadena);
    cadena++;
  }
}

void uart0_enviar_entero(long valor) {
  char buffer[12];
  int idx = 0;
  
  if (valor < 0) {
    uart0_enviar_byte('-');
    valor = -valor;
  }
  
  if (valor == 0) {
    uart0_enviar_byte('0');
    return;
  }
  
  while (valor > 0) {
    buffer[idx++] = '0' + (valor % 10);
    valor /= 10;
  }
  
  for (int j = idx - 1; j >= 0; j--) {
    uart0_enviar_byte(buffer[j]);
  }
}

void uart0_enviar_float(float valor, int decimales) {
  if (valor < 0.0) {
    uart0_enviar_byte('-');
    valor = -valor;
  }
  
  float redondeo = 0.5;
  for (int d = 0; d < decimales; d++) {
    redondeo /= 10.0;
  }
  valor += redondeo;
  
  unsigned long parteEntera = (unsigned long)valor;
  uart0_enviar_entero(parteEntera);
  
  if (decimales > 0) {
    uart0_enviar_byte('.');
    float resto = valor - (float)parteEntera;
    for (int d = 0; d < decimales; d++) {
      resto *= 10.0;
      int digito = (int)resto;
      uart0_enviar_byte('0' + digito);
      resto -= digito;
    }
  }
}

void uart0_enviar_println(const char* cadena) {
  uart0_enviar_cadena(cadena);
  uart0_enviar_byte('\r');
  uart0_enviar_byte('\n');
}

unsigned char uart0_disponible(void) {
  return (UCSR0A & (1 << RXC0)) ? 1 : 0;
}

unsigned char uart0_leer_byte(void) {
  while (!(UCSR0A & (1 << RXC0)));
  return UDR0;
}

unsigned char uart0_peek(void) {
  if (!peek_disponible) {
    while (!(UCSR0A & (1 << RXC0)));
    peek_buffer = UDR0;
    peek_disponible = 1;
  }
  return peek_buffer;
}

unsigned char uart0_leer_byte_con_peek(void) {
  if (peek_disponible) {
    peek_disponible = 0;
    return peek_buffer;
  }
  return uart0_leer_byte();
}

unsigned char uart0_disponible_con_peek(void) {
  if (peek_disponible) return 1;
  return uart0_disponible();
}

#endif // HAL_UART_H
