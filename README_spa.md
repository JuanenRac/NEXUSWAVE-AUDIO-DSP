<!-- =============================================================================
NEXUSWAVE-AUDIO-DSP
Copyright (C) JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-AUDIO-DSP banner" width="100%">
</p>

# NEXUSWAVE-AUDIO-DSP

<p align="center">
  <a href="README.md">English</a> |
  <b>Español</b> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Algoritmos DSP reutilizables y motores MPX y RDS

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.6-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**Dónde está:** versión 0.0.6. Hay un primer prototipo de generación, MPX estéreo con piloto y RDS básico, medido solo en simulación en un PC. Nada se ha probado en hardware real.

| | |
|---|---|
| Pruebas | 75 (`ctest`, `unittest`) |

## Resumen

NEXUSWAVE es una plataforma modular de nodos, subsistemas y herramientas para generar, procesar, distribuir, supervisar y controlar radiodifusión FM analógica. Trabaja con MPX en banda base; no genera ni amplifica RF.

El procesado de señal que comparten los nodos, separado de la integración de cada producto. Contiene los motores MPX y RDS como bibliotecas, con un modelo de referencia y un analizador en Python que mide la señal. Un primer prototipo genera MPX estéreo con RDS básico, probado solo en simulación. También tiene el modelo del estado de la cadena de audio que publica un nodo, con su texto JSON, comprobado contra el contrato del servidor. Tiene un procesador de audio para radiodifusión por software (control automático de ganancia, compresor de tres bandas, limitador de picos con anticipación, medidores y perfiles con nombre; por defecto solo actúa el limitador), probado solo con señales inventadas en un PC. El motor RDS admite además una lista de nombres de emisora, cada uno enviado varias veces, y puede cambiar el RadioText sin invertir su marca A/B. Tres entradas pueden cambiar lo que sale al aire, todas apagadas hasta que los ajustes las encienden: una parte de UECP por TCP, líneas de lo que está sonando por TCP o desde un fichero y un horario de programas; además envía grupos de formato libre y anuncia aplicaciones de datos abiertos (docs/LIVE.md). Probado solo con pruebas en un PC; nada de esto transmite. También tiene mensajes de tráfico (TMC) y avisos de emergencia (EWS), ambos apagados de fábrica y sin probar con ningún receptor (docs/TMC_EWS.md). Una alarma o prueba de emergencia termina sola tras un tiempo configurable (30 minutos de fábrica, hasta 1440; 0 no pone límite), contado en grupos emitidos; comprobado solo con pruebas en PC, sin receptor.

## Capturas de pantalla

<p align="center">
  <img src="docs/screenshots/audio-dsp-measurements.png" alt="Primeras líneas de las medidas de la señal compuesta que escribe el generador. Simulación en un PC: no se midió nada en equipos." width="100%">
</p>

<p align="center"><em>Primeras líneas de las medidas de la señal compuesta que escribe el generador. Simulación en un PC: no se midió nada en equipos.</em></p>

## Estado del proyecto

🟢 Hecho y verificado · 🟡 Funciona, con límites conocidos · 🟠 Hecho en parte o sin verificar · 🔴 Sin hacer

| Área | Estado | Qué significa aquí |
|---|---|---|
| Software | 🟠 | Prototipo: MPX estéreo con piloto y RDS básico, desde fuentes a 44,1, 48, 88,2, 96 kHz o la frecuencia del compuesto. Limitador de picos opcional, apagado por defecto. Falta el RDS completo. |
| Pruebas | 🟠 | Pruebas unitarias y medidas automáticas con señales sintéticas; sin receptor ni instrumento ajeno. |
| Hardware | 🔴 | Nada ha funcionado en hardware real. |
| Documentación | 🟠 | Ocho README y notas sobre la cadena, los niveles, las interfaces y las medidas simuladas. |

## Qué hace

- Núcleo C++17 portable sin dependencias de plataforma
- MPX estéreo con piloto de 19 kHz y RDS (el motor RDS único del proyecto: grupos 0A, 2A, 4A, 14A y 14B, enviado solo con ajustes aceptados, con toda la tabla básica de caracteres) desde fuentes de audio a 44,1, 48, 88,2, 96 kHz o la frecuencia del compuesto, con un limitador de picos opcional apagado por defecto
- Analizador en Python que mide piloto y separación y vuelve a leer el RDS

## Arquitectura

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-AUDIO-DSP - Arquitectura" width="100%">
</p>

Partes principales: Level meter, Pre-emphasis and audio low-pass, Stereo MPX generator, RDS groups and modulator, Reference model and analyser.

## Estructura del repositorio

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-AUDIO-DSP - Estructura del repositorio" width="100%">
</p>

## Primeros pasos

Clona el repositorio y ejecuta la comprobación y las pruebas (Python 3.11 o superior; el resto de herramientas depende del lenguaje del repositorio):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP.git
cd NEXUSWAVE-AUDIO-DSP
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Reglas básicas

- Nada de aquí está validado en hardware real; los resultados proceden de documentos, pruebas o simuladores.
- Las protecciones críticas son físicas o de un controlador independiente; ningún rol ni comando las anula y cada nodo conserva autonomía local.
- En el banco, usa carga ficticia o ninguna etapa de RF y cumple la ley de tu país.

## Repositorios relacionados

**NEXUSWAVE** está formado por repositorios independientes. Cada uno tiene su versión, sus pruebas y su README; esta es la familia completa:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentación, marca y generador de README de NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contratos, modelos y esquemas compartidos de NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contrato HTTP, WebSocket y MQTT versionado de NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Librerías cliente del API de NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simuladores, vectores de conformidad y bancos de NEXUSWAVE
* **NEXUSWAVE-AUDIO-DSP** (este repositorio) - Algoritmos DSP reutilizables y motores MPX y RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Software embebido común de los nodos NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Audio IP a MPX estéreo y RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Nodo de generación RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nodo de procesado de audio y redundancia de fuentes
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor y analizador de audio, MPX y RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetría, alarmas y control autorizado de transmisores
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Servidor del API de NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transporte, descubrimiento y comunicación segura
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Servicio de telemetría y alarmas del servidor
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Componentes web compartidos y reglas de diseño
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Consola web de NEXUSWAVE
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - Pantalla táctil local de operación
* **[NEXUSWAVE-HMI-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-HMI-NETWORK)** - Un panel independiente para el banco o la pared: una pantalla táctil ESP32-P4 de 10,1 pulgadas que funciona sola y llega al servidor por Ethernet o Wi-Fi
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Electrónica, mecánica y cadena MPX analógica
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilidades de prueba, diagnóstico y mantenimiento
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Instala y actualiza NEXUSWAVE en un ordenador
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Operación remota y supervisión en Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Operación remota y supervisión en iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Estado y alarmas en un reloj Wear OS

## 👤 Autor

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licencia

GPL-3.0-or-later. Ver [LICENSE](LICENSE). Revisa las licencias del código de terceros antes de reutilizarlo.
