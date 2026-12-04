# Sistema SCADA - Código Arduino

## Versiones del firmware

| Carpeta | Descripción |
|---|---|
| Sistema_SCADA_Serial/ | Código original (proyecto de Programación), con funciones y librerías de Arduino (requiere TimerFive). |
| SCADA_Final_Registros/ | **Versión final** para Sistemas Embebidos: programada por registros del ATmega2560, con HMI local (LCD 20x4 + teclado 4x4). No requiere librerías externas. |
| SCADA_Final_Registros_SinHMI/ | Misma versión final con HMI_HABILITADA = 0; se usa solo para comparar memoria con el original. |

- Las carpetas control/ArduinoRegistrosV1 a V7 son el historial de desarrollo y se conservan como respaldo.
- Uso de memoria (Arduino IDE, placa Arduino Mega 2560): original 15 034 B Flash / 587 B SRAM; final sin HMI 11 388 B / 444 B; final con HMI 15 852 B / 1 296 B.
- Pines de la HMI: ver SCADA_Final_Registros/PINES_LCD_TECLADO.txt. Ruido de relés en el LCD: ver control/SOLUCION_LCD_RUIDO_RELES.txt.

> Salvo que se indique lo contrario, este documento describe la **versión final** (`SCADA_Final_Registros`).

## Descripción General

Firmware del Arduino Mega 2560 que controla la planta de dosificación y mezcla. Se comunica por puerto serie (USB, 115200 baudios) con la Raspberry Pi, que actúa como gateway hacia el SCADA web. La versión final está programada directamente sobre los registros del ATmega2560 (GPIO, USART0, Timer5, INT4/INT5) y agrega una HMI local con LCD 20x4 y teclado 4x4 que convive con el control remoto.

El sistema SCADA del proyecto IC1 se comunicaba por Bluetooth HC-05 a 9600 baudios. El código original de este proyecto (`Sistema_SCADA_Serial`) lo reemplazó por el enlace serie con la Raspberry Pi, y la versión final mantiene ese protocolo.

## Funcionalidades

### 1. Control de Nivel (3 Sensores Ultrasónicos)
- **Pines**: 16-21 (Trigger: 16, 18, 20 | Echo: 17, 19, 21)
  - Bombo 2: Trig 16 / Echo 17 · Tanque de mezcla: Trig 18 / Echo 19 · Bombo 1: Trig 20 / Echo 21
- **Funciones**: `nivel()`, `filtrado()`
- **Características**:
  - Lectura secuencial de los 3 depósitos cada 100 ms, con 30 ms entre sensores
  - Lecturas fuera de 1–40 cm se descartan y se conserva la última válida
  - Filtro de media móvil de 10 muestras + suavizado exponencial (α = 0.8)
  - Conversión distancia → porcentaje (28 cm vacío, 4 cm lleno), limitado a 0–100 %

### 2. Control de Caudal (2 Caudalímetros)
- **Pines**: D2 (INT4) y D3 (INT5), flanco ascendente
- **Funciones**: `pulse1()`, `pulse2()`, `caudal()`
- **Características**:
  - Medición con caudalímetros YF-S401 (1700 y 11 760 pulsos/L, calibración empírica); el volumen se acumula en ml
  - Solo se cuentan pulsos mientras la bomba correspondiente está encendida, con filtro antirrebote de 2,5 ms
  - `caudal()` copia los acumulados con las interrupciones deshabilitadas (copia atómica)

### 3. Control de Reposición
- **Actuadores**:
  - Bomba de reposición / camión (Pin 9)
  - Electroválvula Bombo 1 (Pin 10)
  - Electroválvula Bombo 2 (Pin 8)
- **Función**: `activacion()` - sección reposición
- **Características**:
  - Reposición automática hasta el nivel objetivo (%)
  - Códigos: 1000–1100 (Bombo 1), 2000–2100 (Bombo 2); el valor después del 1000/2000 es el nivel objetivo en %
  - Parada de reposición con el comando `F` (también la detiene el comando `D`)
  - Detección de error: código 722 si el nivel ya es igual o mayor que el objetivo

### 4. Control de Proceso de Mezcla
- **Actuadores**:
  - Bomba depósito 1 (Pin 5)
  - Bomba depósito 2 (Pin 6)
  - Motor mezclador (Pin 7)
  - Bomba de mezcla / vaciado (Pin 4)
- **Funciones**: `activacion()`, `cmd_iniciar()`, `cmd_pausar()`, `cmd_vaciar()`, `cmd_desechar()`
- **Características**:
  - Transferencia secuencial de líquidos (primero el 1, después el 2)
  - Mezclado intermitente (3 s ON / 5 s OFF) durante el tiempo programado
  - Pausa y reanudación conservando el tiempo de mezcla acumulado
  - Vaciado / descarte automático hasta que el tanque de mezcla baja al 5 %

### 5. Comunicación Bidireccional
- **Transmisión**: trama CSV de 19 campos cada 1 segundo (base de tiempo del Timer5)
- **Recepción**: comandos de una letra, con parámetro numérico opcional (ver tabla)
- **Puerto**: USART0 (pines 0 y 1, USB) a 115200 baudios, 8N1, recepción por interrupción con buffer circular de 64 bytes

### 6. HMI Local (LCD 20x4 + Teclado 4x4)
- **Pines**: LCD en 30–35 (Puerto C), teclado en 22–29 (Puerto A)
- **Pantallas**: `A` niveles y estado, `B` dosificación y tiempo restante, `C` configuración de la receta, `D` acciones de marcha (iniciar, pausar, vaciar, desechar, parar reposición)
- Muestra un aviso temporal cuando llega una orden remota y la línea de estado indica la reposición en curso
- El LCD se reinicia automáticamente 50 ms después de cada conmutación de relés (ver `control/SOLUCION_LCD_RUIDO_RELES.txt`)
- Se puede deshabilitar en compilación con `HMI_HABILITADA 0` en `config_registros.h`

## Arquitectura del Código

```
SCADA_Final_Registros/
│
├── SCADA_Final_Registros.ino   Variables globales, ISRs, setup() y loop()
├── config_registros.h          Macros de bits, baudios, filtrado, HMI_HABILITADA
├── variables_globales.h        Declaraciones extern de las variables del proceso
├── hal_uart.h                  Driver USART0 (115200, U2X, RX por interrupción)
├── hal_timers.h                Timer5 en modo CTC (base de 250 ms)
├── hal_pines.h                 GPIO de actuadores, sensores y caudalímetros; INT4/INT5
├── hal_lcd.h                   Driver LCD HD44780 en modo 4 bits (Puerto C)
├── hal_teclado.h               Barrido del teclado 4x4 (Puerto A)
├── control_proceso.h           pulse1/2, caudal, activacion y comandos del proceso
├── comunicacion.h              enviarValores, lectura y procesarComando
├── sensores_nivel.h            nivel y filtrado de los HC-SR04
└── interfaz_usuario.h          Pantallas y menús de la HMI

setup()
├── USART0 a 115200 → "ARDUINO_READY"
├── Relés precargados en HIGH (apagados) y luego configurados como salida
├── Pines de sensores (16-21) y caudalímetros (2, 3)
├── INT4/INT5 en flanco ascendente
├── Inicialización de los filtros de nivel (28 cm)
├── Timer5 (250 ms)
├── HMI (si HMI_HABILITADA)
└── "SISTEMA_LISTO"

loop()
├── lectura()        Procesa los comandos del buffer de recepción
├── nivel() + filtrado()   Cada 100 ms
├── enviarValores()  Cada 1 s (bandera del Timer5)
├── activacion()     Control de reposición, dosificación, mezcla y vaciado
├── caudal()         Copia atómica de los volúmenes
└── ui_actualizar()  HMI (si HMI_HABILITADA)

ISRs
├── USART0_RX_vect   Guarda cada byte en el buffer circular
├── TIMER5_COMPA_vect  Cada 4 ticks (1 s) habilita el envío de telemetría
├── INT4_vect        pulse1()
└── INT5_vect        pulse2()
```

## Protocolo de Comunicación

### Datos Transmitidos (CSV - cada 1 segundo)

```
average1,porcentaje1,average2,porcentaje2,average3,porcentaje3,cantidad1,cantidad2,bomba1,bomba2,bombaM,mezclador,bombaR,error,horaRest,minRest,proceso,valvula1,valvula2
```

**Ejemplo**:
```
12.50,64.6,15.30,52.9,10.20,74.2,250.00,0.00,0,1,0,0,0,0,0,30,1,0,0
```

| Campo | Tipo | Descripción |
|-------|------|-------------|
| average1 | float (2 dec.) | Distancia promedio Bombo 1 (cm) |
| porcentaje1 | float (1 dec.) | Nivel Bombo 1 (0-100 %) |
| average2 | float (2 dec.) | Distancia promedio Bombo 2 (cm) |
| porcentaje2 | float (1 dec.) | Nivel Bombo 2 (0-100 %) |
| average3 | float (2 dec.) | Distancia promedio tanque de mezcla (cm) |
| porcentaje3 | float (1 dec.) | Nivel tanque de mezcla (0-100 %) |
| cantidad1 | float (2 dec.) | Volumen acumulado del líquido 1 (ml) |
| cantidad2 | float (2 dec.) | Volumen acumulado del líquido 2 (ml) |
| bomba1 | 0/1 | Estado bomba depósito 1 |
| bomba2 | 0/1 | Estado bomba depósito 2 |
| bombaM | 0/1 | Estado bomba de mezcla / vaciado |
| mezclador | 0/1 | Estado motor mezclador |
| bombaR | 0/1 | Estado bomba de reposición |
| error | int | Código de error (0 = OK, 722 = nivel objetivo ya alcanzado) |
| horaRest | int | Horas restantes de mezcla |
| minRest | int | Minutos restantes de mezcla |
| proceso | int | Estado del proceso (0 = inactivo, 1 = en marcha, 2 = finalizado, 3 = pausado) |
| valvula1 | 0/1 | Estado electroválvula Bombo 1 |
| valvula2 | 0/1 | Estado electroválvula Bombo 2 |

### Comandos Recibidos

Los comandos `F`, `V`, `D`, `A`, `T` y `X` se ejecutan apenas llega la letra. Los que llevan número terminan con `\n`, `\r`, con la letra del comando siguiente o, si no llega nada más, a los 20 ms.

| Comando | Formato | Descripción | Ejemplo |
|---------|---------|-------------|---------|
| **R** | R{código} | Reposición a nivel objetivo | `R1050` = Bombo 1 al 50 % |
| **F** | F | Parar reposición | `F` |
| **C** | C{ml} | Ingrediente 1 en ml (acepta también 10000 + ml) y habilita la dosificación | `C2500` o `C12500` = 2500 ml |
| **c** | c{ml} | Ingrediente 2 en ml (acepta también 20000 + ml) | `c3200` o `c23200` = 3200 ml |
| **L1 / L2** | L1{ml} / L2{ml} | Alternativa a `C` / `c` | `L1500` = 500 ml de ingrediente 1 |
| **H** | H{horas} | Horas de mezcla | `H2` |
| **h** (o **M**, **m**) | h{minutos} | Minutos de mezcla | `h30` |
| **A** | A | Iniciar o reanudar: reanuda una mezcla pausada, arranca el mezclado si no hay líquidos para dosificar, o inicia la dosificación | `A` |
| **D** | D | Pausar: apaga bombas, mezclador y reposición, y conserva el tiempo de mezcla | `D` |
| **V** | V | Vaciar el tanque de mezcla (se apaga solo al llegar al 5 %) | `V` |
| **X** | X | Desechar el lote: vacía el tanque de mezcla y descarta el proceso en curso | `X` |
| **T** | T | Habilitar transmisión (compatibilidad; la telemetría se envía siempre) | `T` |
| **G** | G{n} | Seleccionar bombo (compatibilidad) | `G1` |

**Notas sobre comandos**:
- **Reposición**: 1000–1100 (Bombo 1), 2000–2100 (Bombo 2)
  - Ejemplo: `R1075` → Bombo 1 al 75 %
  - Ejemplo: `R2040` → Bombo 2 al 40 %
- **Ingredientes**: el valor está en ml. Si llega con el prefijo 10000 (ingrediente 1) o 20000 (ingrediente 2), se resta.
  - Ejemplo: 2,5 L → `C2500` o `C12500`; para el ingrediente 2, `c2500` o `c22500`

## Mapeo de Hardware

### Sensores

| Sensor | Tipo | Pines | Variable de Salida |
|--------|------|-------|-------------------|
| Nivel Bombo 1 | HC-SR04 | Trig:20, Echo:21 | distancia1, constrainedPorcentaje1 |
| Nivel Bombo 2 | HC-SR04 | Trig:16, Echo:17 | distancia2, constrainedPorcentaje2 |
| Nivel Tanque de mezcla | HC-SR04 | Trig:18, Echo:19 | distancia3, constrainedPorcentaje3 |
| Caudalímetro 1 | YF-S401 | D2 (INT4) | waterFlow1, cantidad1 |
| Caudalímetro 2 | YF-S401 | D3 (INT5) | waterFlow2, cantidad2 |

### Actuadores

| Actuador | Tipo | Pin | Variable de Control | Lógica |
|----------|------|-----|---------------------|--------|
| Bomba Depósito 1 | Relé | 5 | EBomba1 | LOW=ON, HIGH=OFF |
| Bomba Depósito 2 | Relé | 6 | EBomba2 | LOW=ON, HIGH=OFF |
| Bomba Mezcla / Vaciado | Relé | 4 | EBombaM | LOW=ON, HIGH=OFF |
| Motor Mezclador | Relé | 7 | EMezclador | LOW=ON, HIGH=OFF |
| Bomba Reposición | Relé | 9 | EBombaR | LOW=ON, HIGH=OFF |
| Electroválvula Bombo 1 | Relé | 10 | EValvula1 | LOW=ON, HIGH=OFF |
| Electroválvula Bombo 2 | Relé | 8 | EValvula2 | LOW=ON, HIGH=OFF |
| LED de estado | Salida digital | 13 | - | Se configura apagado; el proceso no lo usa |

**Nota**: Todos los relés son activos en bajo (LOW = activado, HIGH = desactivado). Al arrancar, el firmware los precarga en HIGH antes de configurarlos como salida para que no se activen durante el reinicio.

### HMI

| Elemento | Pines | Puerto |
|----------|-------|--------|
| LCD 20x4 (RS, E, D4–D7) | 30, 31, 32–35 | PC7, PC6, PC5–PC2 |
| Teclado 4x4 | 22–29 | PA0–PA7 |

El detalle del cableado (incluido el conector del teclado invertido) está en `SCADA_Final_Registros/PINES_LCD_TECLADO.txt`.

## Lógica de Filtrado

El sistema combina una media móvil de 10 muestras con un suavizado exponencial para reducir el ruido de los sensores ultrasónicos:

```cpp
// Pseudocódigo (filtrado() en sensores_nivel.h)
total = total - readings[readIndex]
readings[readIndex] = ultimaLecturaValida
total = total + readings[readIndex]
average = total / 10                               // NUM_READINGS
smoothed = smoothed + 0.8 * (average - smoothed)   // ALPHA

porcentaje = (28.0 - smoothed) * 100.0 / (28.0 - 4.0)   // 28 cm = vacío, 4 cm = lleno
porcentaje = constrain(porcentaje, 0, 100)
```

## Lógica de Proceso de Mezcla

### Fase 1: Transferencia de Líquidos

```
1. Se cargan los ingredientes con C{ml} y c{ml} (o desde la HMI)
2. C o A habilitan la dosificación → continuar = 1
3. Si cantidad1 < liquido1 → Bomba 1 ON
4. Cuando cantidad1 >= liquido1 → Bomba 1 OFF, terminoLlenadoLiquido1 = 1
5. Con el líquido 1 terminado, si cantidad2 < liquido2 → Bomba 2 ON
6. Cuando cantidad2 >= liquido2 → Bomba 2 OFF, terminoLlenadoLiquido2 = 1
7. Si ambos terminaron → activarMezcla = 1
```

### Fase 2: Mezclado Intermitente

```
1. activarMezcla = 1 → Motor ON por 3 segundos
2. Motor OFF por 5 segundos
3. Repetir el ciclo hasta completar TiempoHor * 3600000 + TiempoMin * 60000 (ms)
4. Al terminar → motor OFF y proceso = 2 (finalizado)
5. El comando D pausa la mezcla conservando el tiempo acumulado; A la reanuda
```

### Fase 3: Vaciado

```
1. Comando V (vaciar) o X (desechar) → Bomba de mezcla ON
2. Se vacía el tanque de mezcla
3. Cuando el nivel baja al 5 % (PORCENTAJE_CORTE_VACIADO) → Bomba de mezcla OFF automáticamente
```

## Diferencias entre el Código Original y la Versión Final

| Aspecto | Original (`Sistema_SCADA_Serial`) | Versión final (`SCADA_Final_Registros`) |
|---------|-----------------------------------|------------------------------------------|
| Puerto serie | Clase `Serial` de Arduino | Driver propio de USART0 por registros, RX por interrupción con buffer circular |
| Base de tiempo de 250 ms | Librería TimerFive | Timer5 en modo CTC por registros |
| Recepción de comandos | Dentro de la interrupción del timer, con `String` y `delay(15)` | En `loop()`, sin bloqueo, con buffer `char` de 24 bytes |
| Entradas y salidas | `pinMode()`, `digitalWrite()`, `pulseIn()` | Registros DDRx / PORTx / PINx y medición de pulso propia |
| Caudalímetros | `attachInterrupt()` | INT4 / INT5 configuradas en EICRB / EIMSK |
| HMI local | No tiene | LCD 20x4 + teclado 4x4 |
| Estructura | 1 archivo `.ino` | `.ino` + 11 módulos `.h` |
| Mensaje final de arranque | `SYSTEM_INITIALIZED` | `SISTEMA_LISTO` |

El protocolo serie (trama CSV de 19 campos y comandos), la lógica de control, los filtros y las calibraciones son los mismos en las dos versiones.

## Compilación y Carga

### Requisitos

- **IDE**: Arduino IDE 1.8.x o superior
- **Placa**: Arduino Mega 2560 (obligatorio: el código usa Timer5, PORTA, PORTC e INT4/INT5, que el Uno no tiene)
- **Librería**: TimerFive (instalar desde Library Manager). Solo se necesita para `Sistema_SCADA_Serial`; las versiones `SCADA_Final_Registros` y `SCADA_Final_Registros_SinHMI` no usan librerías externas.

### Pasos

1. Abrir `SCADA_Final_Registros/SCADA_Final_Registros.ino` en Arduino IDE (o `Sistema_SCADA_Serial.ino` para el original)
2. Instalar librería TimerFive (solo para `Sistema_SCADA_Serial`): `Sketch > Include Library > Manage Libraries > TimerFive`
3. Seleccionar placa: `Tools > Board > Arduino Mega 2560`
4. Seleccionar puerto: `Tools > Port > COM X` (donde esté conectado)
5. Compilar: `Sketch > Verify/Compile`
6. Cargar: `Sketch > Upload`

### Verificación

Abrir el Serial Monitor (115200 baud) y verificar mensajes:
```
ARDUINO_READY
SISTEMA_LISTO
```

Luego deberías ver datos CSV llegando cada segundo. Con la HMI habilitada, el LCD muestra la pantalla de inicio durante 1,5 s y después la pantalla de niveles.

## Integración con Raspberry Pi

### Conexión Física

```
Arduino Mega ----USB----> Raspberry Pi 4
    |
    +-- /dev/ttyUSB0 o /dev/ttyACM0
```

### Script Python de Prueba

```python
import serial
import time

# Conectar al Arduino
ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=1)
time.sleep(2)  # Esperar reset de Arduino

# Leer datos
while True:
    if ser.in_waiting > 0:
        line = ser.readline().decode('utf-8').strip()
        if ',' in line:  # Es un dato CSV
            campos = line.split(',')
            print(f"Nivel1: {campos[1]}%, Nivel2: {campos[3]}%, Nivel3: {campos[5]}%")
    time.sleep(0.1)

# Enviar comando de reposición
def reposicion_bombo1_50():
    ser.write(b'R1050\n')  # Bombo 1 al 50%

# Enviar receta y arrancar
def iniciar_mezcla(ml1, ml2, horas, minutos):
    ser.write(f'C{ml1}\n'.encode())   # Ingrediente 1 (ml)
    time.sleep(0.1)
    ser.write(f'c{ml2}\n'.encode())   # Ingrediente 2 (ml)
    time.sleep(0.1)
    ser.write(f'H{horas}\n'.encode())
    time.sleep(0.1)
    ser.write(f'h{minutos}\n'.encode())
    time.sleep(0.1)
    ser.write(b'A\n')  # Iniciar
```

## Troubleshooting

### Problema: No se reciben datos

**Solución**:
1. Verificar que el LED TX del Arduino parpadee cada segundo
2. Verificar puerto Serial en Raspberry: `ls /dev/tty*`
3. Verificar permisos: `sudo chmod 666 /dev/ttyUSB0`
4. Verificar baudrate en Python y en el Serial Monitor: `115200`

### Problema: Comandos no funcionan

**Solución**:
1. Verificar formato: `R1050` (sin espacios)
2. Terminar cada comando con `\n` (si no, se ejecuta igual a los 20 ms de recibido el último carácter)
3. No mantener abierto el Serial Monitor del PC mientras la Raspberry usa el puerto: comparten USART0 (pines 0 y 1)

### Problema: Lecturas de nivel erráticas

**Solución**:
1. Verificar conexión de sensores ultrasónicos
2. Aumentar `NUM_READINGS` en `config_registros.h` para más filtrado (actualmente 10)
3. Verificar que los sensores no estén apuntando a superficies anguladas

### Problema: Caudalímetros no cuentan

**Solución**:
1. Verificar conexión en pines D2 y D3
2. Verificar que los caudalímetros estén generando pulsos (LED de caudalímetro)
3. Recordar que solo cuentan mientras la bomba correspondiente está encendida (`EBomba1` / `EBomba2`)

### Problema: Caracteres extraños en el LCD

**Solución**: es ruido eléctrico de los relés. El firmware reinicia el LCD solo y también al pulsar A, B, C o D. Ver `control/SOLUCION_LCD_RUIDO_RELES.txt`.

## Seguridad

### Paradas de Emergencia

- **Comando F**: Detiene inmediatamente la reposición
- **Comando D**: Pausa el proceso de mezcla y también detiene la reposición
- Desde la HMI: pantalla D, opciones 2 (pausar) y 5 (parar reposición)
- Todos los relés quedan apagados al reiniciar el Arduino (se precargan en HIGH)

### Detección de Errores

- **Error 722**: Nivel objetivo de reposición ya alcanzado
- Verificar que `valorMaxReposicion > porcentajeActual` antes de iniciar

## Mantenimiento

### Calibración de Sensores Ultrasónicos

Ajustar los valores en la función `filtrado()` (`sensores_nivel.h`):

```cpp
Fporcentaje1 = (28.0 - smoothed1) * 100.0 / (28.0 - 4.0);
//               ^^^^                        ^^^^   ^^^
//               |                           |      +-- Distancia con tanque lleno (cm)
//               +---------------------------+--------- Distancia con tanque vacío (cm)
```

Medir la distancia real con tanque vacío y lleno, y ajustar estos valores (también en `calibracionNivelDirecto()` y en la inicialización de los filtros en `setup()`).

### Calibración de Caudalímetros

Ajustar `pulsosnecesarios1` y `pulsosnecesarios2` (definidos al inicio del código), que se usan en las funciones de interrupción:

```cpp
void pulse1() {
  waterFlow1 += 1000.0 / pulsosnecesarios1;  // 1700 pulsos/L, resultado en ml
}

void pulse2() {
  waterFlow2 += 1000.0 / pulsosnecesarios2;  // 11760 pulsos/L
}
```

- YF-S401 (modelo instalado): nominal 5880 pulsos/L, rango 0,3–6 L/min, ±2 %. La calibración real se ajustó por prueba y error con un recipiente graduado.

### Tiempos de Mezclado

Ajustar en el código:

```cpp
unsigned long TiempoMotorOn = 3000;   // 3 segundos ON
unsigned long TiempoMotorOff = 5000;  // 5 segundos OFF
```

## Licencia

Este código es parte del proyecto SCADA para control de procesos industriales.
Desarrollado para la materia Instrumentación y Control 2 y 3.

**Autor**: Lautaro Kühn  
**Institución**: UNRaf  
**Fecha**: 2026

---

## Referencias

- [Datasheet HC-SR04](https://cdn.sparkfun.com/datasheets/Sensors/Proximity/HCSR04.pdf)
- [Datasheet YF-S401](https://wiki.dfrobot.com/SEN0216)
- [TimerFive Library](https://github.com/PaulStoffregen/TimerFive) (solo para `Sistema_SCADA_Serial`)
- Sistema SCADA del proyecto IC1: [`IC1/Proyecto/Programa/Sistema_SCADA/`](../../IC1/Proyecto/Programa/Sistema_SCADA/)
