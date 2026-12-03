#ifndef INTERFAZ_USUARIO_H
#define INTERFAZ_USUARIO_H

/*
 * ============================================================
 * interfaz_usuario.h - Interfaz Hombre-Máquina (HMI) Local
 * ============================================================
 * Gestión de menús locales en Display LCD 20x4 y Teclado Matricial 4x4.
 * Permite visualizar el estado del proceso en tiempo real y operar
 * la planta de forma autónoma (ajuste de recetas, inicio, parada y
 * vaciado) sin depender exclusivamente de la conexión con el SCADA web.
 *
 * Mapa de navegación por teclas:
 *   [A] -> Monitoreo de niveles en tanques y estado de fase
 *   [B] -> Monitoreo de caudales dosificados y tiempo de mezclado
 *   [C] -> Menú de configuración de receta (ingredientes, tiempos)
 *   [D] -> Comandos de marcha (iniciar, pausar, vaciar, reposición)
 *   [*] -> Borrar dígito / Cancelar
 *   [#] -> Confirmar valor / Enter
 * ============================================================
 */

#include "config_registros.h"
#include "variables_globales.h"
#include "hal_timers.h"
#include "hal_lcd.h"
#include "hal_teclado.h"
#include "control_proceso.h"

// Estados de pantalla activa
typedef enum {
  PANTALLA_NIVELES = 0,
  PANTALLA_CAUDAL_TIEMPO,
  PANTALLA_CONFIGURACION,
  PANTALLA_ACCIONES,
  PANTALLA_EDITANDO_VALOR,
  PANTALLA_MENSAJE
} TipoPantalla;

// Variables de estado de la interfaz
static TipoPantalla pantallaActual = PANTALLA_NIVELES;
static TipoPantalla pantallaDestino = PANTALLA_NIVELES;
static unsigned long tiempoUltimoRefrescoLCD = 0;
const unsigned long INTERVALO_REFRESCO_LCD = 350; // ms entre actualizaciones visuales
static unsigned long tiempoInicioMensaje = 0;
static unsigned long duracionMensajeMs = 800;

// Variables de buffer para ingreso numérico
static uint8_t parametroAEditar = 0; // 1: Ing1, 2: Ing2, 3: Horas, 4: Minutos, 5: Repo B1, 6: Repo B2
static char bufferEntrada[8];
static uint8_t indiceBuffer = 0;

// Prototipos
void ui_iniciar(void);
void ui_actualizar(void);
static void ui_mostrar_niveles(void);
static void ui_mostrar_caudal_tiempo(void);
static void ui_mostrar_menu_config(void);
static void ui_mostrar_menu_acciones(void);
static void ui_mostrar_edicion(void);
static void ui_mostrar_mensaje_temporal(const char* linea1, const char* linea2, unsigned long duracionMs, TipoPantalla siguiente);
static void ui_procesar_tecla(char tecla);
static void ui_iniciar_edicion(uint8_t param, const char* titulo);
static void ui_guardar_valor_editado(void);
static void ui_avisar_accion_remota(char accion);

/*
 * Inicializa los periféricos de la interfaz local
 */
void ui_iniciar(void) {
  lcd_iniciar();
  teclado_iniciar();

  lcd_limpiar();
  lcd_set_cursor(0, 2);
  lcd_escribir_texto("SISTEMA SCADA IC");
  lcd_set_cursor(1, 1);
  lcd_escribir_texto("Arduino Mega 2560");
  lcd_set_cursor(2, 1);
  lcd_escribir_texto("HMI Piso de Planta");
  lcd_set_cursor(3, 4);
  lcd_escribir_texto("Iniciando...");
  delay(1500);
  lcd_limpiar();
}

/*
 * Función principal a llamar en loop()
 */
void ui_actualizar(void) {
  // 0. Detectar conmutaciones de relés: el ruido eléctrico que generan puede
  //    desincronizar el LCD (modo 4 bits), así que se lo reinicia poco después.
  static uint8_t ultimoEstadoReles = 0;
  static unsigned long tiempoCambioReles = 0;
  static uint8_t resincronizarLCD = 0;
  uint8_t estadoReles = (EBomba1 ? 0x01 : 0) | (EBomba2 ? 0x02 : 0) | (EBombaM ? 0x04 : 0) |
                        (EMezclador ? 0x08 : 0) | (EBombaR ? 0x10 : 0) |
                        (EValvula1 ? 0x20 : 0) | (EValvula2 ? 0x40 : 0);
  if (estadoReles != ultimoEstadoReles) {
    ultimoEstadoReles = estadoReles;
    tiempoCambioReles = millis();
    resincronizarLCD = 1;
  }

  // 1. Lectura inmediata de teclas para respuesta ágil
  char tecla = teclado_leer_tecla();
  if (tecla != '\0') {
    if (pantallaActual == PANTALLA_MENSAJE) {
      pantallaActual = pantallaDestino;
      lcd_limpiar();
    }
    ui_procesar_tecla(tecla);
    // Forzar redibujado inmediato tras pulsar una tecla
    tiempoUltimoRefrescoLCD = 0;
  }

  // Aviso temporal de acciones recibidas desde el sistema remoto (Raspberry Pi)
  if (accionRemotaPendiente != 0) {
    char accion = accionRemotaPendiente;
    accionRemotaPendiente = 0;
    ui_avisar_accion_remota(accion);
  }

  // 2. Finalizar mensaje temporal no bloqueante al cumplirse el tiempo
  if (pantallaActual == PANTALLA_MENSAJE) {
    if ((millis() - tiempoInicioMensaje) >= duracionMensajeMs) {
      pantallaActual = pantallaDestino;
      lcd_limpiar();
      tiempoUltimoRefrescoLCD = 0;
    } else {
      return;
    }
  }

  // Reinicio del LCD 50 ms después de una conmutación de relés y redibujado inmediato
  if (resincronizarLCD && (millis() - tiempoCambioReles) >= 50UL) {
    resincronizarLCD = 0;
    lcd_iniciar();
    tiempoUltimoRefrescoLCD = 0;
  }

  // 3. Refresco periódico de pantalla para evitar parpadeos
  if ((millis() - tiempoUltimoRefrescoLCD) >= INTERVALO_REFRESCO_LCD) {
    tiempoUltimoRefrescoLCD = millis();

    switch (pantallaActual) {
      case PANTALLA_NIVELES:
        ui_mostrar_niveles();
        break;
      case PANTALLA_CAUDAL_TIEMPO:
        ui_mostrar_caudal_tiempo();
        break;
      case PANTALLA_CONFIGURACION:
        ui_mostrar_menu_config();
        break;
      case PANTALLA_ACCIONES:
        ui_mostrar_menu_acciones();
        break;
      case PANTALLA_EDITANDO_VALOR:
        ui_mostrar_edicion();
        break;
      case PANTALLA_MENSAJE:
        break;
    }
  }
}

/*
 * PANTALLA A: Monitoreo de Niveles en tiempo real
 */
static void ui_mostrar_niveles(void) {
  lcd_set_cursor(0, 0);
  lcd_escribir_texto("[NIVELES DE TANQUES]");

  // Fila 1: Bombo 1 y Bombo 2
  lcd_set_cursor(1, 0);
  lcd_escribir_texto("B1:");
  lcd_escribir_float(constrainedPorcentaje1, 1);
  lcd_escribir_texto("%   ");

  lcd_set_cursor(1, 10);
  lcd_escribir_texto("B2:");
  lcd_escribir_float(constrainedPorcentaje2, 1);
  lcd_escribir_texto("%   ");

  // Fila 2: Bombo de Mezcla
  lcd_set_cursor(2, 0);
  lcd_escribir_texto("BMezcla:");
  lcd_escribir_float(constrainedPorcentaje3, 1);
  lcd_escribir_texto("%     ");

  // Fila 3: Estado general del proceso
  lcd_set_cursor(3, 0);
  lcd_escribir_texto("Est: ");
  // La reposición no modifica EProceso (es un campo de la telemetría),
  // por eso se indica aparte cuando la bomba de reposición está encendida.
  if (EBombaR == 1) {
    if (EProceso == 1) lcd_escribir_texto("MARCHA+REPO ");
    else lcd_escribir_texto("REPONIENDO ");
    lcd_escribir_texto("B");
    lcd_escribir_texto((EValvula2 == 1) ? "2 " : "1 ");
  }
  else if (EProceso == 0) lcd_escribir_texto("INACTIVO       ");
  else if (EProceso == 1) lcd_escribir_texto("EN MARCHA      ");
  else if (EProceso == 2) lcd_escribir_texto("FINALIZADO     ");
  else if (EProceso == 3) lcd_escribir_texto("PAUSADO        ");
  else lcd_escribir_texto("DESCONOCIDO    ");
}

/*
 * PANTALLA B: Caudales dosificados y tiempo de mezcla restante
 */
static void ui_mostrar_caudal_tiempo(void) {
  lcd_set_cursor(0, 0);
  lcd_escribir_texto("[DOSIFIC. Y TIEMPO] ");

  // Fila 1: Ingrediente 1
  lcd_set_cursor(1, 0);
  lcd_escribir_texto("L1:");
  lcd_escribir_float(cantidad1, 0);
  lcd_escribir_texto("/");
  lcd_escribir_float(liquido1, 0);
  lcd_escribir_texto("ml   ");

  // Fila 2: Ingrediente 2
  lcd_set_cursor(2, 0);
  lcd_escribir_texto("L2:");
  lcd_escribir_float(cantidad2, 0);
  lcd_escribir_texto("/");
  lcd_escribir_float(liquido2, 0);
  lcd_escribir_texto("ml   ");

  // Fila 3: Tiempo restante de mezclado
  lcd_set_cursor(3, 0);
  lcd_escribir_texto("T.Rest: ");
  if (horaRest < 10) lcd_escribir_texto("0");
  lcd_escribir_entero(horaRest);
  lcd_escribir_texto("h:");
  if (minRest < 10) lcd_escribir_texto("0");
  lcd_escribir_entero(minRest);
  lcd_escribir_texto("m    ");
}

/*
 * PANTALLA C: Menú de selección de parámetro a editar
 */
static void ui_mostrar_menu_config(void) {
  lcd_set_cursor(0, 0);
  lcd_escribir_texto("[CONFIGURAR PARAM.] ");
  lcd_set_cursor(1, 0);
  lcd_escribir_texto("1:Ingr 1  2:Ingr 2  ");
  lcd_set_cursor(2, 0);
  lcd_escribir_texto("3:Horas   4:Minutos ");
  lcd_set_cursor(3, 0);
  lcd_escribir_texto("5:RepoB1  6:RepoB2  ");
}

/*
 * PANTALLA D: Control de Proceso manual
 */
static void ui_mostrar_menu_acciones(void) {
  lcd_set_cursor(0, 0);
  lcd_escribir_texto("[ACCIONES DE MARCHA]");
  lcd_set_cursor(1, 0);
  lcd_escribir_texto("1:INICIAR 2:PAUSAR  ");
  lcd_set_cursor(2, 0);
  lcd_escribir_texto("3:VACIAR  4:DESECHAR");
  lcd_set_cursor(3, 0);
  lcd_escribir_texto("5:PARADA REPOSICION ");
}

/*
 * PANTALLA EDICIÓN: Ingreso de números mediante el teclado
 */
static void ui_mostrar_edicion(void) {
  lcd_set_cursor(0, 0);
  if (parametroAEditar == 1) lcd_escribir_texto("EDITAR INGREDIENTE 1");
  else if (parametroAEditar == 2) lcd_escribir_texto("EDITAR INGREDIENTE 2");
  else if (parametroAEditar == 3) lcd_escribir_texto("EDITAR HORAS MEZCLA ");
  else if (parametroAEditar == 4) lcd_escribir_texto("EDITAR MINUTOS MEZC.");
  else if (parametroAEditar == 5) lcd_escribir_texto("NIVEL OBJ REPO B1(%)");
  else if (parametroAEditar == 6) lcd_escribir_texto("NIVEL OBJ REPO B2(%)");

  lcd_set_cursor(1, 0);
  lcd_escribir_texto("Nuevo: ");
  lcd_escribir_texto(bufferEntrada);
  lcd_escribir_texto("_      ");

  lcd_set_cursor(2, 0);
  lcd_escribir_texto("                    ");

  lcd_set_cursor(3, 0);
  lcd_escribir_texto("[#]=GUARDAR [*]=BORR");
}

/*
 * Inicializa el buffer para ingresar un valor
 */
static void ui_iniciar_edicion(uint8_t param, const char* titulo) {
  parametroAEditar = param;
  indiceBuffer = 0;
  bufferEntrada[0] = '\0';
  pantallaActual = PANTALLA_EDITANDO_VALOR;
  lcd_limpiar();
}

/*
 * Muestra una confirmación temporal en pantalla sin bloquear el loop principal
 */
static void ui_mostrar_mensaje_temporal(const char* linea1, const char* linea2, unsigned long duracionMs, TipoPantalla siguiente) {
  lcd_limpiar();
  lcd_set_cursor(1, 2);
  lcd_escribir_texto(linea1);
  if (linea2[0] != '\0') {
    lcd_set_cursor(2, 2);
    lcd_escribir_texto(linea2);
  }
  tiempoInicioMensaje = millis();
  duracionMensajeMs = duracionMs;
  pantallaDestino = siguiente;
  pantallaActual = PANTALLA_MENSAJE;
}

/*
 * Muestra el mensaje de una acción remota y vuelve a la pantalla que se estaba usando
 * (si se estaba editando un valor, el número ingresado se conserva)
 */
static void ui_avisar_accion_remota(char accion) {
  TipoPantalla volverA = (pantallaActual == PANTALLA_MENSAJE) ? pantallaDestino : pantallaActual;
  const char* texto;
  if (accion == 'A') texto = "INICIANDO MARCHA";
  else if (accion == 'D') texto = "PROCESO PAUSADO";
  else if (accion == 'V') texto = "VACIANDO MEZCLA";
  else if (accion == 'X') texto = "DESECHANDO LOTE";
  else if (accion == 'F') texto = "PARADA REPOSICION";
  else if (accion == 'R') texto = "INICIO REPOSICION";
  else return;
  ui_mostrar_mensaje_temporal(texto, "ORDEN REMOTA", 800UL, volverA);
}

/*
 * Guarda el valor numérico ingresado en la variable global del sistema
 */
static void ui_guardar_valor_editado(void) {
  if (indiceBuffer == 0) {
    pantallaActual = PANTALLA_CONFIGURACION;
    lcd_limpiar();
    return;
  }

  long valor = atol(bufferEntrada);

  switch (parametroAEditar) {
    case 1: // Ingrediente 1 (ml)
      Ingrediente1 = (double)valor;
      mezclaPausada = 0;
      break;
    case 2: // Ingrediente 2 (ml)
      Ingrediente2 = (double)valor;
      mezclaPausada = 0;
      break;
    case 3: // Horas de mezcla
      TiempoHor = (int)valor;
      break;
    case 4: // Minutos de mezcla
      TiempoMin = (int)valor;
      break;
    case 5: // Reposición Bombo 1 (Código 1000 + %)
      if (valor > 100) valor = 100;
      cmd_reposicion(1000 + (int)valor);
      break;
    case 6: // Reposición Bombo 2 (Código 2000 + %)
      if (valor > 100) valor = 100;
      cmd_reposicion(2000 + (int)valor);
      break;
  }

  // Notificación de confirmación no bloqueante en pantalla
  ui_mostrar_mensaje_temporal("VALOR GUARDADO!", "Parametro Activo", 1000UL, PANTALLA_CONFIGURACION);
}

/*
 * Máquina de estados de teclas del teclado 4x4
 */
static void ui_procesar_tecla(char tecla) {
  // Teclas directas de cambio de pantalla principal
  if (tecla == 'A') {
    pantallaActual = PANTALLA_NIVELES;
    lcd_iniciar();  // Reinicio completo: recupera el LCD si perdió la sincronización
    return;
  }
  if (tecla == 'B') {
    pantallaActual = PANTALLA_CAUDAL_TIEMPO;
    lcd_iniciar();  // Reinicio completo: recupera el LCD si perdió la sincronización
    return;
  }
  if (tecla == 'C') {
    pantallaActual = PANTALLA_CONFIGURACION;
    lcd_iniciar();  // Reinicio completo: recupera el LCD si perdió la sincronización
    return;
  }
  if (tecla == 'D') {
    pantallaActual = PANTALLA_ACCIONES;
    lcd_iniciar();  // Reinicio completo: recupera el LCD si perdió la sincronización
    return;
  }

  // Si estamos en modo de edición numérica
  if (pantallaActual == PANTALLA_EDITANDO_VALOR) {
    if (tecla >= '0' && tecla <= '9') {
      if (indiceBuffer < 6) { // Limitar longitud
        bufferEntrada[indiceBuffer++] = tecla;
        bufferEntrada[indiceBuffer] = '\0';
      }
    } else if (tecla == '*') {
      if (indiceBuffer > 0) {
        indiceBuffer--;
        bufferEntrada[indiceBuffer] = '\0';
      } else {
        // Cancelar y volver al menú
        pantallaActual = PANTALLA_CONFIGURACION;
        lcd_limpiar();
      }
    } else if (tecla == '#') {
      ui_guardar_valor_editado();
    }
    return;
  }

  // Si estamos en el Menú de Configuración (Pantalla C)
  if (pantallaActual == PANTALLA_CONFIGURACION) {
    if (tecla == '1') ui_iniciar_edicion(1, "Ingrediente 1");
    else if (tecla == '2') ui_iniciar_edicion(2, "Ingrediente 2");
    else if (tecla == '3') ui_iniciar_edicion(3, "Horas Mezcla");
    else if (tecla == '4') ui_iniciar_edicion(4, "Minutos Mezcla");
    else if (tecla == '5') ui_iniciar_edicion(5, "Reposicion B1");
    else if (tecla == '6') ui_iniciar_edicion(6, "Reposicion B2");
    return;
  }

  // Si estamos en el Menú de Acciones de Proceso (Pantalla D)
  if (pantallaActual == PANTALLA_ACCIONES) {
    if (tecla == '1') {
      // INICIAR DOSIFICACIÓN / CONTINUAR / REANUDAR MEZCLA
      cmd_iniciar();
      ui_mostrar_mensaje_temporal("INICIANDO MARCHA", "", 800UL, PANTALLA_CAUDAL_TIEMPO);
    } else if (tecla == '2') {
      // PAUSAR / DETENER
      cmd_pausar();
      ui_mostrar_mensaje_temporal("PROCESO PAUSADO", "", 800UL, PANTALLA_NIVELES);
    } else if (tecla == '3') {
      // VACIAR BOMBO MEZCLA
      cmd_vaciar();
      ui_mostrar_mensaje_temporal("VACIANDO MEZCLA", "", 800UL, PANTALLA_NIVELES);
    } else if (tecla == '4') {
      // DESECHAR PRODUCCIÓN
      cmd_desechar();
      ui_mostrar_mensaje_temporal("DESECHANDO LOTE", "", 800UL, PANTALLA_NIVELES);
    } else if (tecla == '5') {
      // PARADA DE EMERGENCIA DE REPOSICIÓN
      cmd_parada_reposicion();
      ui_mostrar_mensaje_temporal("PARADA REPOSICION", "", 800UL, PANTALLA_NIVELES);
    }
  }
}

#endif // INTERFAZ_USUARIO_H
