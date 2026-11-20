#ifndef COMUNICACION_H
#define COMUNICACION_H

/*
 * ============================================================
 * comunicacion.h - Protocolo Serial con Raspberry Pi - Versión V3
 * ============================================================
 * Manejo de:
 *   - Envío de telemetría en formato CSV (enviarValores)
 *   - Recepción y parsing de comandos (lectura, obtencionEntero)
 *   - Monitoreo / depuración por consola (monitoreo)
 * Utiliza delay() y millis() nativos de Arduino.
 * ============================================================
 */

#include "config_registros.h"
#include "variables_globales.h"
#include "hal_uart.h"
#include "hal_timers.h"
#include "hal_pines.h"
#include "control_proceso.h"

void enviarValores(void);
void lectura(void);
void obtencionEntero(void);
void monitoreo(void);

void enviarValores() {
  uart0_enviar_float(average1, 2);               uart0_enviar_byte(',');
  uart0_enviar_float(constrainedPorcentaje1, 1); uart0_enviar_byte(',');
  uart0_enviar_float(average2, 2);               uart0_enviar_byte(',');
  uart0_enviar_float(constrainedPorcentaje2, 1); uart0_enviar_byte(',');
  uart0_enviar_float(average3, 2);               uart0_enviar_byte(',');
  uart0_enviar_float(constrainedPorcentaje3, 1); uart0_enviar_byte(',');
  uart0_enviar_float(cantidad1, 2);              uart0_enviar_byte(',');
  uart0_enviar_float(cantidad2, 2);              uart0_enviar_byte(',');
  uart0_enviar_entero(EBomba1);                  uart0_enviar_byte(',');
  uart0_enviar_entero(EBomba2);                  uart0_enviar_byte(',');
  uart0_enviar_entero(EBombaM);                  uart0_enviar_byte(',');
  uart0_enviar_entero(EMezclador);               uart0_enviar_byte(',');
  uart0_enviar_entero(EBombaR);                  uart0_enviar_byte(',');
  uart0_enviar_entero(error);                    uart0_enviar_byte(',');
  uart0_enviar_entero(horaRest);                 uart0_enviar_byte(',');
  uart0_enviar_entero(minRest);                  uart0_enviar_byte(',');
  uart0_enviar_entero(EProceso);                 uart0_enviar_byte(',');
  uart0_enviar_entero(EValvula1);                uart0_enviar_byte(',');
  uart0_enviar_entero(EValvula2);
  uart0_enviar_byte('\r');
  uart0_enviar_byte('\n');
}

void lectura() {
  if (uart0_disponible_con_peek()) {
    valor = uart0_leer_byte_con_peek();

    if (valor == 'F') {
      g = 1;
      frenadoReposicion();
      flagParadaR = 1;
    }

    if (valor == 'R') {
      g = 2;
      obtencionEntero();
      flagR = 1;
      flagM = 0;
      flagParadaR = 0;
    }

    if (valor == 'G') {
      g = 3;
      obtencionEntero();
    }

    if (valor == 'S') {
      g = 4;
      obtencionEntero();
    }

    if (valor == 'C') {
      g = 5;
      obtencionEntero();
      continuar = 1;
    }

    if (valor == 'c') {
      g = 6;
      obtencionEntero();
    }

    if (valor == 'L' || valor == 'l') {
      delay(2);
      char sub = uart0_peek();
      if (sub == '1') {
        uart0_leer_byte_con_peek();
        g = 5;
        obtencionEntero();
        continuar = 1;
      } else if (sub == '2') {
        uart0_leer_byte_con_peek();
        g = 6;
        obtencionEntero();
      } else {
        g = 5;
        obtencionEntero();
        continuar = 1;
      }
    }

    if (valor == 'V') {
      g = 7;
      vaciar = 1;
      activarMezcla = 0;
      continuar = 0;
      terminoLlenadoLiquido1 = 0;
      terminoLlenadoLiquido2 = 0;
      arranque2 = 0;
      liquido1 = 0;
      liquido2 = 0;
    }

    if (valor == 'D') {
      g = 8;
      activarMezcla = 0;
      continuar = 0;
      detener = 1;
    }

    if (valor == 'A') {
      g = 10;
      continuar = 1;
      if ((terminoLlenadoLiquido1 == 1 && terminoLlenadoLiquido2 == 1) || (liquido1 <= 0 && liquido2 <= 0)) {
        if ((TiempoHorUso + TiempoMinUso) > 0 && activarMezcla == 0) {
          activarMezcla = 1;
          TInicioMezclado = millis();
          previousMillis = millis();
          pin7_LOW(); // Reanudar motor
          EMezclador = 1;
          MotorOn = 1;
          MotorOff = 0;
        }
      }
    }

    if (valor == 'T') {
      flagTransmicion = 1;
    }

    if (valor == 'H') {
      g = 11;
      obtencionEntero();
    }

    if (valor == 'h' || valor == 'M' || valor == 'm') {
      g = 12;
      obtencionEntero();
    }

    if (valor == 'X') {
      desechar = 1;
      activarMezcla = 0;
      continuar = 0;
      terminoLlenadoLiquido1 = 0;
      terminoLlenadoLiquido2 = 0;
      arranque2 = 0;
      liquido1 = 0;
      liquido2 = 0;
    }
  }
}

void obtencionEntero() {
  delay(15);
  while (uart0_disponible_con_peek()) {
    char c = uart0_leer_byte_con_peek();
    if (c == '\r' || c == '\n') break;
    if ((c >= '0' && c <= '9') || c == '.') {
      estado += c;
    }
  }

  if (estado.length() > 0) {
    if (g == 2) convinacion = estado.toInt();
    if (g == 3) bomboSeleccionado = estado.toInt();
    if (g == 5) Ingrediente1 = estado.toDouble();
    if (g == 6) Ingrediente2 = estado.toDouble();
    if (g == 11) TiempoHor = estado.toInt();
    if (g == 12) TiempoMin = estado.toInt();
    g = 0;
    estado = "";
  }
}

void monitoreo() {
  char valorStr[2] = {valor, '\0'};
  uart0_enviar_println(valorStr);
  
  uart0_enviar_cadena("TiempoHor:");
  uart0_enviar_entero(TiempoHor);
  uart0_enviar_cadena("  TiempoMin:");
  uart0_enviar_entero(TiempoMin);
  uart0_enviar_byte('\r'); uart0_enviar_byte('\n');
  
  uart0_enviar_cadena("Cantidad1:");
  uart0_enviar_float(cantidad1, 2);
  uart0_enviar_cadena("  Cantidad2:");
  uart0_enviar_float(cantidad2, 2);
  uart0_enviar_byte('\r'); uart0_enviar_byte('\n');
  
  uart0_enviar_cadena("activarMezcla:");
  uart0_enviar_entero(activarMezcla);
  uart0_enviar_cadena("  terminoLlenadoLiquido1:");
  uart0_enviar_entero(terminoLlenadoLiquido1);
  uart0_enviar_cadena("  terminoLlenadoLiquido2:");
  uart0_enviar_entero(terminoLlenadoLiquido2);
  uart0_enviar_byte('\r'); uart0_enviar_byte('\n');
  
  uart0_enviar_cadena(" arranque2:");
  uart0_enviar_entero(arranque2);
  uart0_enviar_byte('\r'); uart0_enviar_byte('\n');
}

#endif // COMUNICACION_H
