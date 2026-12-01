#ifndef HAL_UART_H
#define HAL_UART_H

/*
 * ============================================================
 * hal_uart.h - Driver de comunicación serie USART0
 * ============================================================
 * Implementación de bajo nivel para transmisión y recepción serial
 * sobre USART0 (Pines 0 RX y 1 TX) a 115200 baudios, formato 8N1
 * y modo doble velocidad (U2X0 = 1).
 * sobre USART0 (Pines 0 RX y 1 TX) a 115200 baudios, formato 8N1,
 * modo doble velocidad (U2X0 = 1) e interrupción de recepción (RXCIE0)
 * con buffer circular en RAM para no perder bytes en tramas largas.
 *
 * Registros de control utilizados:
 *   - UCSR0A : Banderas de estado (UDRE0, RXC0) y modo U2X0
 *   - UCSR0B : Habilitación de RX y TX (RXEN0, TXEN0)
 *   - UCSR0B : Habilitación de RX, TX e interrupción RX (RXCIE0, RXEN0, TXEN0)
 *   - UCSR0C : Formato de trama (8 bits de datos, sin paridad, 1 stop)
 *   - UBRR0  : Registro divisor de baud rate
 *   - UDR0   : Registro de datos de E/S
 * ============================================================
 */

#include "config_registros.h"

// Prototipos
void configurar_uart0(void);
void uart0_rx_isr(void);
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
uint8_t uart0_disponible(void);
int uart0_leer_byte(void);
int uart0_peek(void);

// Buffer interno de 1 byte para implementar peek nativo
static unsigned char peek_buffer = 0;
static unsigned char peek_disponible = 0;
// Buffer circular de recepción alimentado por ISR(USART0_RX_vect)
static volatile uint8_t uart0_rx_buf[UART_RX_BUFFER_SIZE];
static volatile uint8_t uart0_rx_head = 0;
static volatile uint8_t uart0_rx_tail = 0;

void configurar_uart0(void) {
  cli(); // Desactivar interrupciones globales temporalmente

  // Reiniciar índices del buffer circular
  uart0_rx_head = 0;
  uart0_rx_tail = 0;
  
  // Habilitar doble velocidad (U2X0 = 1) para reducir error a 0.2% en 115200 baud
  // Habilitar doble velocidad (U2X0 = 1): a 16 MHz con UBRR0 = 16 el error es +2.1% (mejor que -3.5% en U2X0 = 0)
  REGISTRO_SET_BIT(UCSR0A, U2X0);
  
  UBRR0H = (unsigned char)(UBRR_VALOR >> 8);
  UBRR0L = (unsigned char)(UBRR_VALOR);
  
  // Habilitar recepción (RXEN0) y transmisión (TXEN0)
  UCSR0B = (1 << RXEN0) | (1 << TXEN0);
  // Habilitar interrupción de recepción (RXCIE0), recepción (RXEN0) y transmisión (TXEN0)
  UCSR0B = (1 << RXCIE0) | (1 << RXEN0) | (1 << TXEN0);
  
  // Configurar trama: 8 bits de datos, sin paridad, 1 bit de parada (8N1)
  UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
  
  sei(); // Restaurar interrupciones
}

// Rutina llamada desde ISR(USART0_RX_vect) al recibir cada byte por hardware
void uart0_rx_isr(void) {
  uint8_t byte_recibido = UDR0;
  uint8_t siguiente = (uint8_t)((uart0_rx_head + 1) % UART_RX_BUFFER_SIZE);
  if (siguiente != uart0_rx_tail) {
    uart0_rx_buf[uart0_rx_head] = byte_recibido;
    uart0_rx_head = siguiente;
  }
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
uint8_t uart0_disponible(void) {
  return (uart0_rx_head != uart0_rx_tail) ? 1 : 0;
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
int uart0_leer_byte(void) {
  if (uart0_rx_head == uart0_rx_tail) {
    return -1;
  }
  return peek_buffer;
  uint8_t dato = uart0_rx_buf[uart0_rx_tail];
  uart0_rx_tail = (uint8_t)((uart0_rx_tail + 1) % UART_RX_BUFFER_SIZE);
  return (int)dato;
}

unsigned char uart0_leer_byte_con_peek(void) {
  if (peek_disponible) {
    peek_disponible = 0;
    return peek_buffer;
int uart0_peek(void) {
  if (uart0_rx_head == uart0_rx_tail) {
    return -1;
  }
  return uart0_leer_byte();
  return (int)uart0_rx_buf[uart0_rx_tail];
}

unsigned char uart0_disponible_con_peek(void) {
  if (peek_disponible) return 1;
  return uart0_disponible();
}

#endif // HAL_UART_H
