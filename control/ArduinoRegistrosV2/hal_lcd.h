#ifndef HAL_LCD_H
#define HAL_LCD_H

/*
 * ============================================================
 * hal_lcd.h - Driver de Pantalla LCD 20x4 (HD44780)
 * ============================================================
 * Manejo directo por registros en modo de 4 BITS (sin librerías).
 *
 * Conexión física con Arduino Mega 2560 (Puerto C):
 *   - RS (Register Select) : Pin 30 -> PC7 (0 = Comando, 1 = Dato)
 *   - E  (Enable)          : Pin 31 -> PC6 (Pulso activo en flanco descendente)
 *   - D4 (Data bit 4)      : Pin 32 -> PC5
 *   - D5 (Data bit 5)      : Pin 33 -> PC4
 *   - D6 (Data bit 6)      : Pin 34 -> PC3
 *   - D7 (Data bit 7)      : Pin 35 -> PC2
 *
 *   Conexiones estáticas:
 *   - R/W -> GND (Modo solo escritura permanente)
 *   - VSS -> GND, VDD -> +5V
 *   - V0  -> Terminal central de potenciómetro 10k (contraste)
 *   - A   -> +5V (con resistencia 220 ohm para backlight)
 *   - K   -> GND
 * ============================================================
 */

#include "config_registros.h"
#include "hal_timers.h"

// Definición de bits en el Puerto C
#define LCD_RS_BIT  PC7  // Pin 30
#define LCD_E_BIT   PC6  // Pin 31
#define LCD_D4_BIT  PC5  // Pin 32
#define LCD_D5_BIT  PC4  // Pin 33
#define LCD_D6_BIT  PC3  // Pin 34
#define LCD_D7_BIT  PC2  // Pin 35

// Prototipos de funciones LCD
void lcd_iniciar(void);
void lcd_comando(uint8_t cmd);
void lcd_dato(uint8_t data);
void lcd_escribir_texto(const char* str);
void lcd_set_cursor(uint8_t fila, uint8_t columna);
void lcd_limpiar(void);
void lcd_escribir_entero(long valor);
void lcd_escribir_float(float valor, int decimales);

// Funciones auxiliares internas
static void lcd_pulso_enable(void);
static void lcd_enviar_nibble(uint8_t nibble);

/*
 * Genera un pulso en la línea Enable (E): HIGH -> LOW
 * El HD44780 lee el bus de datos en el flanco descendente de E.
 */
static void lcd_pulso_enable(void) {
  REGISTRO_SET_BIT(PORTC, LCD_E_BIT);
  mi_delayMicroseconds(2); // Tiempo mínimo de Enable pulse width > 450 ns
  REGISTRO_CLEAR_BIT(PORTC, LCD_E_BIT);
  mi_delayMicroseconds(50); // Tiempo de ejecución de comando típico > 37 us
}

/*
 * Envía 4 bits (nibble) al bus de datos D4..D7
 */
static void lcd_enviar_nibble(uint8_t nibble) {
  // Poner D4 (PC5)
  if (nibble & 0x01) REGISTRO_SET_BIT(PORTC, LCD_D4_BIT);
  else               REGISTRO_CLEAR_BIT(PORTC, LCD_D4_BIT);

  // Poner D5 (PC4)
  if (nibble & 0x02) REGISTRO_SET_BIT(PORTC, LCD_D5_BIT);
  else               REGISTRO_CLEAR_BIT(PORTC, LCD_D5_BIT);

  // Poner D6 (PC3)
  if (nibble & 0x04) REGISTRO_SET_BIT(PORTC, LCD_D6_BIT);
  else               REGISTRO_CLEAR_BIT(PORTC, LCD_D6_BIT);

  // Poner D7 (PC2)
  if (nibble & 0x08) REGISTRO_SET_BIT(PORTC, LCD_D7_BIT);
  else               REGISTRO_CLEAR_BIT(PORTC, LCD_D7_BIT);

  lcd_pulso_enable();
}

/*
 * Envía un byte de comando al LCD en modo de 4 bits
 */
void lcd_comando(uint8_t cmd) {
  REGISTRO_CLEAR_BIT(PORTC, LCD_RS_BIT); // RS = 0 (Comando)
  lcd_enviar_nibble((cmd >> 4) & 0x0F);  // Nibble alto
  lcd_enviar_nibble(cmd & 0x0F);         // Nibble bajo
  
  // Comandos de limpieza o return home tardan hasta 1.64 ms
  if (cmd == 0x01 || cmd == 0x02) {
    mi_delay(2);
  }
}

/*
 * Envía un byte de dato (carácter ASCII) al LCD
 */
void lcd_dato(uint8_t data) {
  REGISTRO_SET_BIT(PORTC, LCD_RS_BIT);   // RS = 1 (Dato)
  lcd_enviar_nibble((data >> 4) & 0x0F); // Nibble alto
  lcd_enviar_nibble(data & 0x0F);        // Nibble bajo
}

/*
 * Inicialización según el datasheet del controlador HD44780 en 4 bits
 */
void lcd_iniciar(void) {
  // Configurar pines PC2..PC7 como SALIDAS (DDRC = 1)
  DDRC |= (1 << LCD_RS_BIT) | (1 << LCD_E_BIT) |
          (1 << LCD_D4_BIT) | (1 << LCD_D5_BIT) |
          (1 << LCD_D6_BIT) | (1 << LCD_D7_BIT);

  // Estado inicial en LOW
  PORTC &= ~((1 << LCD_RS_BIT) | (1 << LCD_E_BIT) |
             (1 << LCD_D4_BIT) | (1 << LCD_D5_BIT) |
             (1 << LCD_D6_BIT) | (1 << LCD_D7_BIT));

  // Esperar más de 40 ms después de alimentar VDD a 4.5V
  mi_delay(50);

  // Secuencia de reinicio por software según estándar HD44780
  REGISTRO_CLEAR_BIT(PORTC, LCD_RS_BIT);
  
  lcd_enviar_nibble(0x03);
  mi_delay(5); // Esperar > 4.1 ms

  lcd_enviar_nibble(0x03);
  mi_delayMicroseconds(150); // Esperar > 100 us

  lcd_enviar_nibble(0x03);
  mi_delayMicroseconds(150);

  // Pasar a modo 4 bits
  lcd_enviar_nibble(0x02);
  mi_delayMicroseconds(150);

  // Configuración de función: 4 bits, 2/4 líneas, fuente 5x8 (0x28)
  lcd_comando(0x28);

  // Apagar display durante configuración (0x08)
  lcd_comando(0x08);

  // Limpiar pantalla (0x01)
  lcd_limpiar();

  // Modo de entrada: Incrementar cursor, sin desplazamiento de pantalla (0x06)
  lcd_comando(0x06);

  // Encender display: Display ON, Cursor OFF, Parpadeo OFF (0x0C)
  lcd_comando(0x0C);
}

/*
 * Limpia la pantalla y posiciona el cursor en (0,0)
 */
void lcd_limpiar(void) {
  lcd_comando(0x01); // Clear Display
  mi_delay(2);
}

/*
 * Posiciona el cursor en una fila (0..3) y columna (0..19)
 * Direcciones de memoria DDRAM para pantallas 20x4:
 *   Fila 0: 0x00 .. 0x13
 *   Fila 1: 0x40 .. 0x53
 *   Fila 2: 0x14 .. 0x27
 *   Fila 3: 0x54 .. 0x67
 */
void lcd_set_cursor(uint8_t fila, uint8_t columna) {
  static const uint8_t direcciones_filas[] = {0x00, 0x40, 0x14, 0x54};
  if (fila > 3) fila = 3;
  if (columna > 19) columna = 19;
  lcd_comando(0x80 | (direcciones_filas[fila] + columna));
}

/*
 * Imprime una cadena terminada en null
 */
void lcd_escribir_texto(const char* str) {
  while (*str) {
    lcd_dato((uint8_t)(*str));
    str++;
  }
}

/*
 * Imprime un número entero
 */
void lcd_escribir_entero(long valor) {
  char buffer[12];
  int idx = 0;

  if (valor < 0) {
    lcd_dato('-');
    valor = -valor;
  }

  if (valor == 0) {
    lcd_dato('0');
    return;
  }

  while (valor > 0) {
    buffer[idx++] = '0' + (valor % 10);
    valor /= 10;
  }

  for (int j = idx - 1; j >= 0; j--) {
    lcd_dato(buffer[j]);
  }
}

/*
 * Imprime un número en punto flotante con N decimales
 */
void lcd_escribir_float(float valor, int decimales) {
  if (valor < 0.0) {
    lcd_dato('-');
    valor = -valor;
  }

  float redondeo = 0.5;
  for (int d = 0; d < decimales; d++) {
    redondeo /= 10.0;
  }
  valor += redondeo;

  long parteEntera = (long)valor;
  lcd_escribir_entero(parteEntera);

  if (decimales > 0) {
    lcd_dato('.');
    float resto = valor - (float)parteEntera;
    for (int d = 0; d < decimales; d++) {
      resto *= 10.0;
      int digito = (int)resto;
      lcd_dato('0' + digito);
      resto -= digito;
    }
  }
}

#endif // HAL_LCD_H
