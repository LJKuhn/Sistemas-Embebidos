#ifndef SENSORES_NIVEL_H
#define SENSORES_NIVEL_H

/*
 * ============================================================
 * sensores_nivel.h - Adquisición y filtrado de sensores ultrasónicos
 * ============================================================
 * Disparo y lectura secuencial de los tres sensores HC-SR04 mediante
 * registros directos, aplicando un filtro dual de media móvil (10 muestras)
 * y suavizado exponencial (alpha = 0.8) para eliminar fluctuaciones.
 *
 * Asignación física:
 *   - Tanque 2:      Trig = Pin 16 (PH1), Echo = Pin 17 (PH0)
 *   - Tanque Mezcla: Trig = Pin 18 (PD3), Echo = Pin 19 (PD2)
 *   - Tanque 1:      Trig = Pin 20 (PD1), Echo = Pin 21 (PD0)
 * ============================================================
 */

#include "config_registros.h"
#include "variables_globales.h"
#include "hal_timers.h"
#include "hal_pines.h"
#include "comunicacion.h"

uint8_t nivel(void);
void filtrado(void);
void calibracionNivelDirecto(void);

// Lectura de un sensor por vuelta, sin bloqueo: cada llamada dispara y lee
// UN solo sensor (i = 0, 1, 2). La separación entre sensores para evitar
// rebotes acústicos la da el loop() con INTERVALO_ENTRE_SENSORES (sin delay).
// Devuelve 1 cuando se completó el barrido de los tres sensores, 0 si no.
uint8_t nivel() {
  // Asegurar LOW antes del pulso
  trigger_LOW(trig);
  delayMicroseconds(2);

  // Pulso de disparo de 10 microsegundos
  trigger_HIGH(trig);
  delayMicroseconds(10);
  trigger_LOW(trig);

  // Leer pulso con timeout de 5000 us (~86 cm máx)
  volatile uint8_t* echoReg = obtener_echo_registro(eco);
  uint8_t echoBit = obtener_echo_bit(eco);
  duracion = (float)mi_pulseIn(echoReg, echoBit, 5000);

  // Conversión a centímetros
  distancia = duracion / 58.2;

  // Si la lectura está fuera de rango, marcar como inválida
  if (distancia < 1.0 || distancia > 40.0) {
    distancia = 999.0;
  }

  if (i == 0) distancia2 = distancia;
  if (i == 1) distancia3 = distancia;
  if (i == 2) distancia1 = distancia;

  trig += 2;
  eco += 2;
  i++;

  if (i >= 3) {
    // Barrido completo: reiniciar variables para el siguiente
    distancia = 0;
    i = 0;
    trig = 16;
    eco = 17;
    return 1;
  }
  return 0;
}

void filtrado() {
  // Restar valor antiguo del acumulador
  total1 -= readings1[readIndex];
  total2 -= readings2[readIndex];
  total3 -= readings3[readIndex];

  // Si la lectura actual es válida (distinta de 999), actualizar última válida
  if (distancia1 != 999.0) ultimaDistanciaValida1 = distancia1;
  readings1[readIndex] = ultimaDistanciaValida1;

  if (distancia2 != 999.0) ultimaDistanciaValida2 = distancia2;
  readings2[readIndex] = ultimaDistanciaValida2;

  if (distancia3 != 999.0) ultimaDistanciaValida3 = distancia3;
  readings3[readIndex] = ultimaDistanciaValida3;

  // Sumar nuevo valor
  total1 += readings1[readIndex];
  total2 += readings2[readIndex];
  total3 += readings3[readIndex];

  readIndex++;
  if (readIndex >= NUM_READINGS) {
    readIndex = 0;
  }

  // Media móvil
  average1 = total1 / NUM_READINGS;
  average2 = total2 / NUM_READINGS;
  average3 = total3 / NUM_READINGS;

  // Suavizado exponencial complementario
  if (!initialized1) { smoothed1 = average1; initialized1 = true; }
  else smoothed1 += ALPHA * (average1 - smoothed1);
  
  if (!initialized2) { smoothed2 = average2; initialized2 = true; }
  else smoothed2 += ALPHA * (average2 - smoothed2);
  
  if (!initialized3) { smoothed3 = average3; initialized3 = true; }
  else smoothed3 += ALPHA * (average3 - smoothed3);

  // Mapeo lineal a porcentaje: 28.0 cm = 0% (vacío), 4.0 cm = 100% (lleno)
  Fporcentaje1 = (28.0 - smoothed1) * 100.0 / (28.0 - 4.0);
  Fporcentaje2 = (28.0 - smoothed2) * 100.0 / (28.0 - 4.0);
  Fporcentaje3 = (28.0 - smoothed3) * 100.0 / (28.0 - 4.0);

  // Limitar entre 0.0% y 100.0%
  constrainedPorcentaje1 = mi_constrain(Fporcentaje1, 0.0, 100.0);
  constrainedPorcentaje2 = mi_constrain(Fporcentaje2, 0.0, 100.0);
  constrainedPorcentaje3 = mi_constrain(Fporcentaje3, 0.0, 100.0);
}

void calibracionNivelDirecto() {
  static unsigned long tiempoEnvioCal = 0;
  if ((tiempoEnvioCal + 300) > millis()) return;
  tiempoEnvioCal = millis();

  int trigCal = 16;
  int ecoCal = 17;

  for (int idx = 0; idx < 3; idx++) {
    trigger_LOW(trigCal);
    delayMicroseconds(2);
    trigger_HIGH(trigCal);
    delayMicroseconds(10);
    trigger_LOW(trigCal);

    volatile uint8_t* echoReg = obtener_echo_registro(ecoCal);
    uint8_t echoBit = obtener_echo_bit(ecoCal);
    duracion = (float)mi_pulseIn(echoReg, echoBit, 5000);
    float distCruda = duracion / 58.2;

    if (idx == 0) {
      distancia2 = distCruda;
      average2 = distCruda;
      constrainedPorcentaje2 = mi_constrain((28.0 - distCruda) * 100.0 / (28.0 - 4.0), 0.0, 100.0);
      Fporcentaje2 = constrainedPorcentaje2;
    }
    if (idx == 1) {
      distancia3 = distCruda;
      average3 = distCruda;
      constrainedPorcentaje3 = mi_constrain((28.0 - distCruda) * 100.0 / (28.0 - 4.0), 0.0, 100.0);
      Fporcentaje3 = constrainedPorcentaje3;
    }
    if (idx == 2) {
      distancia1 = distCruda;
      average1 = distCruda;
      constrainedPorcentaje1 = mi_constrain((28.0 - distCruda) * 100.0 / (28.0 - 4.0), 0.0, 100.0);
      Fporcentaje1 = constrainedPorcentaje1;
    }

    trigCal += 2;
    ecoCal += 2;
    delay(30);
  }

  enviarValores();
}

#endif // SENSORES_NIVEL_H
