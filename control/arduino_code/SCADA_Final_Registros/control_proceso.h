#ifndef CONTROL_PROCESO_H
#define CONTROL_PROCESO_H

/*
 * ============================================================
 * control_proceso.h - Máquina de estados y control de proceso
 * ============================================================
 * Lógica de lazo cerrado para reposición de reactivos, dosificación
 * secuencial de ingredientes por conteo de pulsos de caudal,
 * temporizado de agitación intermitente y vaciado de producto.
 * ============================================================
 */

#include "config_registros.h"
#include "variables_globales.h"
#include "hal_timers.h"
#include "hal_pines.h"

void pulse1(void);
void pulse2(void);
void caudal(void);
void frenadoReposicion(void);
void cmd_iniciar(void);
void cmd_pausar(void);
void cmd_vaciar(void);
void cmd_desechar(void);
void cmd_parada_reposicion(void);
void cmd_reposicion(int codigo);
void activacion(void);

void pulse1() {
  static unsigned long lastPulse1 = 0;
  unsigned long now = micros();
  // Filtro antirrebote de 2500 us
  if (EBomba1 == 1 && (now - lastPulse1 >= 2500UL)) {
    waterFlow1 += 1000.0 / pulsosnecesarios1;
    lastPulse1 = now;
  }
}

void pulse2() {
  static unsigned long lastPulse2 = 0;
  unsigned long now = micros();
  // Filtro antirrebote de 2500 us
  if (EBomba2 == 1 && (now - lastPulse2 >= 2500UL)) {
    waterFlow2 += 1000.0 / pulsosnecesarios2;
    lastPulse2 = now;
  }
}

void caudal() {
  uint8_t sreg = SREG;   // guardar estado de interrupciones
  cli();                 // deshabilitar interrupciones durante la copia
  cantidad1 = waterFlow1;
  cantidad2 = waterFlow2;
  SREG = sreg;           // restaurar estado anterior
}

void frenadoReposicion() {
  flagParadaR = 1;
  EBombaR = 0;
  EValvula1 = 0;
  EValvula2 = 0;
  bomboSeleccionado = 0;
  valorMaxReposicion = 0;
  convinacion = 0;
  
  pin9_HIGH();   // Apagar bomba reposición
  pin10_HIGH();  // Apagar EV bombo 1
  pin8_HIGH();   // Apagar EV bombo 2
}

void cmd_iniciar() {
  TiempoHorUso = (unsigned long)TiempoHor * 3600000UL;
  TiempoMinUso = (unsigned long)TiempoMin * 60000UL;
  liquido1 = (Ingrediente1 >= 10000.0) ? (Ingrediente1 - 10000.0) : Ingrediente1;
  liquido2 = (Ingrediente2 >= 20000.0) ? (Ingrediente2 - 20000.0) : Ingrediente2;

  if (mezclaPausada == 1 && (TiempoHorUso + TiempoMinUso) > 0) {
    // Reanudar mezclado pausado conservando el tiempo acumulado
    mezclaPausada = 0;
    activarMezcla = 1;
    continuar = 0;
    TInicioMezclado = millis();
    previousMillis = millis();
    pin7_LOW();
    EMezclador = 1;
    MotorOn = 1;
    MotorOff = 0;
    EProceso = 1;
  } else if ((liquido1 <= 0 && liquido2 <= 0) && (TiempoHorUso + TiempoMinUso) > 0 && activarMezcla == 0) {
    // Iniciar mezclado directo si no hay dosificación pendiente
    activarMezcla = 1;
    continuar = 0;
    tiempoMezcladoAcumulado = 0;
    TInicioMezclado = millis();
    previousMillis = millis();
    pin7_LOW();
    EMezclador = 1;
    MotorOn = 1;
    MotorOff = 0;
    EProceso = 1;
  } else {
    continuar = 1;
  }
}

void cmd_pausar() {
  // Detener también la reposición: apaga bomba y electroválvulas (pines 9, 10 y 8)
  frenadoReposicion();
  if (activarMezcla == 1) {
    tiempoMezcladoAcumulado += (millis() - TInicioMezclado);
    mezclaPausada = 1;
  }
  detener = 1;
  activarMezcla = 0;
  continuar = 0;
  vaciar = 0;
  desechar = 0;
  convinacion = 0;
  bomboSeleccionado = 0;
  valorMaxReposicion = 0;
  EProceso = 3; // Pausado

  pin7_HIGH();
  pin5_HIGH();
  pin6_HIGH();
  pin4_HIGH();
  EBomba1 = 0;
  EBomba2 = 0;
  EBombaM = 0;
  EMezclador = 0;
}

void cmd_vaciar() {
  vaciar = 1;
  desechar = 0;
  activarMezcla = 0;
  mezclaPausada = 0;
  continuar = 0;
  terminoLlenadoLiquido1 = 0;
  terminoLlenadoLiquido2 = 0;
  arranque2 = 0;
  liquido1 = 0;
  liquido2 = 0;
  tiempoMezcladoAcumulado = 0;
}

void cmd_desechar() {
  desechar = 1;
  vaciar = 0;
  activarMezcla = 0;
  mezclaPausada = 0;
  continuar = 0;
  terminoLlenadoLiquido1 = 0;
  terminoLlenadoLiquido2 = 0;
  arranque2 = 0;
  liquido1 = 0;
  liquido2 = 0;
  tiempoMezcladoAcumulado = 0;
}

void cmd_parada_reposicion() {
  frenadoReposicion();
}

void cmd_reposicion(int codigo) {
  convinacion = codigo;
  flagR = 1;
  flagM = 0;
  flagParadaR = 0;
}

void activacion() {
  // Decodificación de combinaciones de reposición
  if (convinacion >= 1000 && convinacion <= 1100) {
    bomboSeleccionado = 1;
    valorMaxReposicion = convinacion - 1000;
  }
  if (convinacion >= 2000 && convinacion <= 2200) {
    bomboSeleccionado = 2;
    valorMaxReposicion = convinacion - 2000;
  }

  // Lógica de Reposición
  if (flagParadaR == 0) {
    if (bomboSeleccionado == 1) {
      if (valorMaxReposicion <= constrainedPorcentaje1 && EBombaR == 0 && convinacion != 0) {
        error = 722;
      }
      if (valorMaxReposicion > constrainedPorcentaje1 && constrainedPorcentaje1 < 100) {
        EBombaR = 1; EValvula1 = 1; EValvula2 = 0;
        pin10_LOW(); pin9_LOW();
      }
      if (valorMaxReposicion <= constrainedPorcentaje1) {
        EBombaR = 0; EValvula1 = 0; flagParadaR = 1;
        valorMaxReposicion = 0; convinacion = 0; bomboSeleccionado = 0;
        pin9_HIGH(); pin10_HIGH();
      }
    }
    if (bomboSeleccionado == 2) {
      if (valorMaxReposicion <= constrainedPorcentaje2 && EBombaR == 0 && convinacion != 0) {
        error = 722;
      }
      if (valorMaxReposicion > constrainedPorcentaje2 && constrainedPorcentaje2 < 100) {
        EBombaR = 1; EValvula1 = 0; EValvula2 = 1;
        pin9_LOW(); pin8_LOW();
      }
      if (valorMaxReposicion <= constrainedPorcentaje2 || constrainedPorcentaje2 >= 100.0) {
        EBombaR = 0; EValvula2 = 0; flagParadaR = 1;
        valorMaxReposicion = 0; convinacion = 0; bomboSeleccionado = 0;
        pin9_HIGH(); pin8_HIGH();
      }
    }
  }

  // Tiempos y volúmenes requeridos
  TiempoHorUso = (unsigned long)TiempoHor * 3600000UL;
  TiempoMinUso = (unsigned long)TiempoMin * 60000UL;
  
  liquido1 = (Ingrediente1 >= 10000.0) ? (Ingrediente1 - 10000.0) : Ingrediente1;
  liquido2 = (Ingrediente2 >= 20000.0) ? (Ingrediente2 - 20000.0) : Ingrediente2;

  // Secuencia de transferencia de ingredientes
  if (continuar == 1) {
    horaRest = TiempoHor;
    minRest = TiempoMin;

    if (liquido1 <= 0) {
      terminoLlenadoLiquido1 = 1;
      arranque2 = 1;
    } else if (cantidad1 < liquido1) {
      pin5_LOW();
      EBomba1 = 1;
      EProceso = 1;
    } else {
      terminoLlenadoLiquido1 = 1;
      pin5_HIGH();
      EBomba1 = 0;
      arranque2 = 1;
    }

    if (liquido2 <= 0) {
      if (terminoLlenadoLiquido1 == 1) terminoLlenadoLiquido2 = 1;
    } else if (arranque2 == 1 && terminoLlenadoLiquido1 == 1) {
      if (cantidad2 < liquido2) {
        pin6_LOW();
        EBomba2 = 1;
        EProceso = 1;
      } else {
        terminoLlenadoLiquido2 = 1;
        pin6_HIGH();
        EBomba2 = 0;
        arranque2 = 0;
      }
    }

    // Al finalizar llenado de ambos, arrancar mezclado
    if (terminoLlenadoLiquido1 == 1 && terminoLlenadoLiquido2 == 1) {
      activarMezcla = 1;
      continuar = 0;
      terminoLlenadoLiquido1 = 0;
      terminoLlenadoLiquido2 = 0;
      arranque2 = 0;
      liquido1 = 0;
      liquido2 = 0;
      tiempoMezcladoAcumulado = 0;
      TInicioMezclado = millis();
      previousMillis = millis();
      pin7_LOW(); // Motor mezclador encendido
      EMezclador = 1;
      MotorOn = 1;
      MotorOff = 0;
    }
  }

  // Control de ciclo de mezclado intermitente
  if (activarMezcla == 1) {
    unsigned long currentMillis = millis();
    unsigned long tiempoTranscurridoSesion = currentMillis - TInicioMezclado;
    unsigned long tiempoTranscurridoTotal = tiempoMezcladoAcumulado + tiempoTranscurridoSesion;
    unsigned long tiempoTotalMezclado = TiempoHorUso + TiempoMinUso;

    if (tiempoTotalMezclado > 0 && tiempoTranscurridoTotal >= tiempoTotalMezclado) {
      activarMezcla = 0;
      mezclaPausada = 0;
      tiempoMezcladoAcumulado = 0;
      pin7_HIGH();
      EMezclador = 0;
      horaRest = 0;
      minRest = 0;
      EProceso = 2; // Mezcla finalizada
    } else {
      EProceso = 1;
      if (tiempoTotalMezclado > tiempoTranscurridoTotal) {
        unsigned long tiempoRestanteMs = tiempoTotalMezclado - tiempoTranscurridoTotal;
        horaRest = tiempoRestanteMs / 3600000UL;
        minRest = (tiempoRestanteMs % 3600000UL + 59999UL) / 60000UL;
      } else {
        horaRest = 0;
        minRest = 0;
      }

      if ((currentMillis - previousMillis) >= TiempoMotorOn && MotorOn == 1) {
        pin7_HIGH();
        EMezclador = 0;
        previousMillis = currentMillis;
        MotorOn = 0;
        MotorOff = 1;
      }
      if ((currentMillis - previousMillis) >= TiempoMotorOff && MotorOff == 1) {
        pin7_LOW();
        EMezclador = 1;
        previousMillis = currentMillis;
        MotorOn = 1;
        MotorOff = 0;
      }
    }
  }

  // Parada o pausa general
  if ((activarMezcla == 0 && continuar == 0 && vaciar == 0 && desechar == 0) || detener == 1) {
    if (detener == 1) {
      if (activarMezcla == 1) {
        tiempoMezcladoAcumulado += (millis() - TInicioMezclado);
        mezclaPausada = 1;
      }
      EProceso = 3; // Pausado
      activarMezcla = 0;
      continuar = 0;
      vaciar = 0;
      desechar = 0;
      detener = 0;
      convinacion = 0;
      bomboSeleccionado = 0;
      valorMaxReposicion = 0;
    }
    pin7_HIGH();
    pin5_HIGH();
    pin6_HIGH();
    pin4_HIGH();
    EBomba1 = 0;
    EBomba2 = 0;
    EBombaM = 0;
    EMezclador = 0;
  }

  // Desechar lote
  if (desechar == 1) {
    EProceso = 0;
    pin4_LOW();
    EBombaM = 1;
    liquido1 = 0; cantidad1 = 0;
    liquido2 = 0; cantidad2 = 0;
    waterFlow1 = 0; waterFlow2 = 0;
    tiempoMezcladoAcumulado = 0;
    activarMezcla = 0; mezclaPausada = 0; continuar = 0;
    terminoLlenadoLiquido1 = 0; terminoLlenadoLiquido2 = 0; arranque2 = 0;
    pin7_HIGH(); EMezclador = 0;

    if (constrainedPorcentaje3 <= PORCENTAJE_CORTE_VACIADO) {
      pin4_HIGH();
      EBombaM = 0;
      desechar = 0;
      EProceso = 0;
    }
  }

  // Vaciar bombo de mezcla
  if (vaciar == 1) {
    pin4_LOW();
    EBombaM = 1;
    liquido1 = 0; cantidad1 = 0;
    liquido2 = 0; cantidad2 = 0;
    waterFlow1 = 0; waterFlow2 = 0;
    tiempoMezcladoAcumulado = 0;
    activarMezcla = 0; mezclaPausada = 0; continuar = 0;
    terminoLlenadoLiquido1 = 0; terminoLlenadoLiquido2 = 0; arranque2 = 0;
    pin7_HIGH(); EMezclador = 0;

    if (constrainedPorcentaje3 <= PORCENTAJE_CORTE_VACIADO) {
      pin4_HIGH();
      EBombaM = 0;
      vaciar = 0;
      EProceso = 0;
    }
  }
}

#endif // CONTROL_PROCESO_H
