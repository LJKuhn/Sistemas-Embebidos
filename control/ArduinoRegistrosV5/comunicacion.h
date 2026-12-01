#ifndef COMUNICACION_H
#define COMUNICACION_H

/*
 * ============================================================
 * comunicacion.h - Protocolo de comunicación serial con Raspberry Pi
 * ============================================================
 * Implementa la transmisión periódica de tramas CSV con las variables
 * del proceso (niveles, caudales, estados) y la recepción / procesamiento
 * de los comandos remotos provenientes del sistema SCADA.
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
void procesarComando(const char* cmd);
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

// Buffer fijo para ensamblar comandos seriales sin bloqueo ni memoria dinámica
#define CMD_BUFFER_SIZE 24

static inline uint8_t es_comando_unico(char c) {
  return (c == 'F' || c == 'V' || c == 'D' || c == 'A' || c == 'T' || c == 'X');
}

void lectura() {
  if (uart0_disponible_con_peek()) {
    valor = uart0_leer_byte_con_peek();
  static char cmdBuf[CMD_BUFFER_SIZE];
  static uint8_t cmdLen = 0;
  static unsigned long ultimoByteMs = 0;

    if (valor == 'F') {
      g = 1;
      frenadoReposicion();
      flagParadaR = 1;
    }
  while (uart0_disponible()) {
    int dato = uart0_leer_byte();
    if (dato < 0) break;

    if (valor == 'R') {
      g = 2;
      obtencionEntero();
      flagR = 1;
      flagM = 0;
      flagParadaR = 0;
    }
    char c = (char)dato;
    ultimoByteMs = millis();

    if (valor == 'G') {
      g = 3;
      obtencionEntero();
    // Fin de trama por salto de línea
    if (c == '\r' || c == '\n') {
      if (cmdLen > 0) {
        cmdBuf[cmdLen] = '\0';
        procesarComando(cmdBuf);
        cmdLen = 0;
      }
      continue;
    }

    if (valor == 'S') {
      g = 4;
      obtencionEntero();
    // Si estaba acumulando un parámetro numérico y llega una nueva letra de comando,
    // cerrar y ejecutar el comando anterior antes de iniciar el nuevo.
    if (cmdLen > 0 && !((c >= '0' && c <= '9') || c == '.')) {
      cmdBuf[cmdLen] = '\0';
      procesarComando(cmdBuf);
      cmdLen = 0;
    }

    if (valor == 'C') {
      g = 5;
      obtencionEntero();
      continuar = 1;
    // Comandos de 1 solo carácter se ejecutan de inmediato
    if (cmdLen == 0 && es_comando_unico(c)) {
      cmdBuf[0] = c;
      cmdBuf[1] = '\0';
      procesarComando(cmdBuf);
      continue;
    }

    if (valor == 'c') {
      g = 6;
      obtencionEntero();
    if (cmdLen < (CMD_BUFFER_SIZE - 1)) {
      cmdBuf[cmdLen++] = c;
    }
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
  // Fallback no bloqueante (20 ms) por si llega un comando con número sin '\n' final
  if (cmdLen > 0 && (millis() - ultimoByteMs) >= 20UL) {
    cmdBuf[cmdLen] = '\0';
    procesarComando(cmdBuf);
    cmdLen = 0;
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
void procesarComando(const char* cmd) {
  if (cmd[0] == '\0') return;
  valor = cmd[0];

    if (valor == 'D') {
      g = 8;
      activarMezcla = 0;
      continuar = 0;
      detener = 1;
  if (valor == 'F') {
    g = 1;
    cmd_parada_reposicion();
  } else if (valor == 'R') {
    g = 2;
    if (cmd[1] != '\0') {
      cmd_reposicion(atoi(&cmd[1]));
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
  } else if (valor == 'G') {
    g = 3;
    if (cmd[1] != '\0') {
      bomboSeleccionado = atoi(&cmd[1]);
    }

    if (valor == 'T') {
      flagTransmicion = 1;
  } else if (valor == 'S') {
    g = 4;
  } else if (valor == 'C') {
    g = 5;
    if (cmd[1] != '\0') {
      Ingrediente1 = atof(&cmd[1]);
      mezclaPausada = 0;
    }

    if (valor == 'H') {
      g = 11;
      obtencionEntero();
    continuar = 1;
  } else if (valor == 'c') {
    g = 6;
    if (cmd[1] != '\0') {
      Ingrediente2 = atof(&cmd[1]);
      mezclaPausada = 0;
    }

    if (valor == 'h' || valor == 'M' || valor == 'm') {
      g = 12;
      obtencionEntero();
  } else if (valor == 'L' || valor == 'l') {
    if (cmd[1] == '1') {
      g = 5;
      if (cmd[2] != '\0') {
        Ingrediente1 = atof(&cmd[2]);
        mezclaPausada = 0;
      }
      continuar = 1;
    } else if (cmd[1] == '2') {
      g = 6;
      if (cmd[2] != '\0') {
        Ingrediente2 = atof(&cmd[2]);
        mezclaPausada = 0;
      }
    } else {
      g = 5;
      if (cmd[1] != '\0') {
        Ingrediente1 = atof(&cmd[1]);
        mezclaPausada = 0;
      }
      continuar = 1;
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
  } else if (valor == 'V') {
    g = 7;
    cmd_vaciar();
  } else if (valor == 'D') {
    g = 8;
    cmd_pausar();
  } else if (valor == 'A') {
    g = 10;
    cmd_iniciar();
  } else if (valor == 'T') {
    flagTransmicion = 1;
  } else if (valor == 'H') {
    g = 11;
    if (cmd[1] != '\0') {
      TiempoHor = atoi(&cmd[1]);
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
  } else if (valor == 'h' || valor == 'M' || valor == 'm') {
    g = 12;
    if (cmd[1] != '\0') {
      TiempoMin = atoi(&cmd[1]);
    }
  } else if (valor == 'X') {
    cmd_desechar();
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
