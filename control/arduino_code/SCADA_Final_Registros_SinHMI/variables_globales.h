#ifndef VARIABLES_GLOBALES_H
#define VARIABLES_GLOBALES_H

/*
 * ============================================================
 * variables_globales.h - Declaraciones de variables del sistema
 * ============================================================
 * Declaraciones extern de las variables globales de proceso,
 * temporización, niveles, caudales y estados de actuadores.
 * (Las instancias reales residen en SCADA_Final_Registros_SinHMI.ino).
 * ============================================================
 */

#include "config_registros.h"

// ============================================================
// TEMPORIZACIÓN
// ============================================================
extern unsigned long tiempoMonitoreo;
extern unsigned long tiempoLecturaNivel;
extern const unsigned long INTERVALO_LECTURA_NIVEL;
extern unsigned long TInicioMezclado;
extern unsigned long tiempoMezcladoAcumulado;
extern unsigned long previousMillis;
extern unsigned long TiempoMotorOn;
extern unsigned long TiempoMotorOff;

// ============================================================
// COMUNICACIÓN Y BANDERAS DE CONTROL
// ============================================================
extern int g;
extern char valor;
extern byte flagTransmicion;
extern volatile uint8_t contadorTicks250ms;
extern volatile uint8_t flagEnvioTelemetria;
extern byte continuar;
extern int convinacion;
extern int bomboSeleccionado;
extern int valorMaxReposicion;
extern byte activarMezcla;
extern byte mezclaPausada;
extern byte vaciar;
extern char accionRemotaPendiente;

// ============================================================
// ESTADOS DE MOTORES/ACTUADORES
// ============================================================
extern byte flagParadaR;
extern byte flagR;
extern byte flagM;
extern byte EMezclador;
extern byte EBomba1;
extern byte EBomba2;
extern byte EBombaM;
extern byte EBombaR;
extern byte EValvula1;
extern byte EValvula2;
extern byte EProceso;
extern byte EBomboM;
extern int horaRest;
extern int minRest;
extern int error;
extern byte desechar;
extern byte arranque2;
extern byte detener;

// ============================================================
// CONTROL DE NIVEL
// ============================================================
extern int i;
extern int x;
extern int bandera1;
extern int trig;
extern int eco;
extern float duracion;
extern float distancia;
extern float distancia1;
extern float distancia2;
extern float distancia3;
extern float ultimaDistanciaValida1;
extern float ultimaDistanciaValida2;
extern float ultimaDistanciaValida3;
extern float constrainedPorcentaje1;
extern float constrainedPorcentaje2;
extern float constrainedPorcentaje3;
extern float Fporcentaje1;
extern float Fporcentaje2;
extern float Fporcentaje3;

// ============================================================
// ESTADÍSTICA/FILTRADO
// ============================================================
extern float readings1[NUM_READINGS];
extern float readings2[NUM_READINGS];
extern float readings3[NUM_READINGS];
extern int readIndex;
extern float total1;
extern float total2;
extern float total3;
extern float average1;
extern float average2;
extern float average3;
extern float smoothed1;
extern float smoothed2;
extern float smoothed3;
extern bool initialized1;
extern bool initialized2;
extern bool initialized3;

// ============================================================
// CONTROL DE CAUDAL
// ============================================================
extern volatile double waterFlow1;
extern volatile double waterFlow2;
extern double Ingrediente1;
extern double Ingrediente2;
extern double cantidad1;
extern double cantidad2;
extern double liquido1;
extern double liquido2;
extern int bandera_c;
extern byte terminoLlenadoLiquido1;
extern byte terminoLlenadoLiquido2;

// ============================================================
// TIEMPO DE MEZCLA
// ============================================================
extern int TiempoHor;
extern int TiempoMin;
extern long TiempoHorUso;
extern long TiempoMinUso;
extern byte MotorOn;
extern byte MotorOff;

#endif // VARIABLES_GLOBALES_H
