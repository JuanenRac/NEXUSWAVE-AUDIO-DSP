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
  <a href="README_spa.md">Español</a> |
  <b>Deutsch</b> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Wiederverwendbare DSP-Algorithmen sowie MPX- und RDS-Engine

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.6-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**Stand:** Version 0.0.6. Es gibt einen ersten Prototyp der Erzeugung, Stereo-MPX mit Pilotton und einfachem RDS, nur in der Simulation am PC gemessen. Nichts wurde auf echter Hardware erprobt.

| | |
|---|---|
| Tests | 75 (`ctest`, `unittest`) |

## Überblick

NEXUSWAVE ist eine modulare Plattform aus Knoten, Teilsystemen und Werkzeugen, um analogen UKW-Rundfunk zu erzeugen, zu verarbeiten, zu verteilen, zu überwachen und zu steuern. Sie arbeitet mit MPX im Basisband; sie erzeugt und verstärkt kein HF-Signal.

Die von den Knoten gemeinsam genutzte Signalverarbeitung, getrennt von der Produktintegration. Sie enthält die MPX- und die RDS-Engine als Bibliotheken mit einem Python-Referenzmodell und einem Analysator, der das Signal misst. Ein erster Prototyp erzeugt Stereo-MPX mit einfachem RDS und ist nur in der Simulation erprobt. Außerdem enthält es das Modell des Zustands der Audiokette, den ein Knoten veröffentlicht, mit seinem JSON-Text, geprüft gegen den Vertrag des Servers. Es hat einen Rundfunk-Audioprozessor in Software (automatische Verstärkungsregelung, Dreiband-Kompressor, vorausschauender Spitzenbegrenzer, Anzeigen und benannte Profile; ab Werk ist nur der Begrenzer an), nur mit erfundenen Signalen am PC erprobt. Die RDS-Engine nimmt außerdem eine Liste von Sendernamen an, jeder mit seiner Anzahl an Wiederholungen, und kann den RadioText ändern, ohne das A/B-Kennzeichen umzuschalten. Drei Eingänge können ändern, was gesendet wird, alle aus, bis die Einstellungen sie einschalten: ein Teil von UECP über TCP, Zeilen zum laufenden Titel über TCP oder aus einer Datei und ein Programmzeitplan; außerdem sendet die Engine Gruppen im freien Format und kündigt offene Datenanwendungen an (docs/LIVE.md). Nur mit Tests am PC erprobt; nichts davon sendet. Außerdem gibt es Verkehrsmeldungen (TMC) und Notfallwarnungen (EWS), beide ab Werk ausgeschaltet und mit keinem Empfänger erprobt (docs/TMC_EWS.md). Ein Notfallalarm oder Test endet von selbst nach einer einstellbaren Zeit (ab Werk 30 Minuten, höchstens 1440; 0 setzt keine Grenze), gezählt in gesendeten Gruppen; nur mit Tests am PC geprüft, ohne Empfänger.

## Bildschirmfotos

<p align="center">
  <img src="docs/screenshots/audio-dsp-measurements.png" alt="Erste Zeilen der Messungen des vom Generator geschriebenen Multiplexsignals. Simulation am PC: an Geräten wurde nichts gemessen." width="100%">
</p>

<p align="center"><em>Erste Zeilen der Messungen des vom Generator geschriebenen Multiplexsignals. Simulation am PC: an Geräten wurde nichts gemessen.</em></p>

## Projektstatus

🟢 Fertig und geprüft · 🟡 Funktioniert mit bekannten Grenzen · 🟠 Teilweise oder ungeprüft · 🔴 Nicht vorhanden

| Bereich | Stand | Bedeutung |
|---|---|---|
| Software | 🟠 | Prototyp: Stereo-MPX mit Pilotton und einfachem RDS, aus Quellen mit 44,1, 48, 88,2, 96 kHz oder der Composite-Rate. Optionaler Spitzenbegrenzer, standardmäßig aus. Vollständiges RDS fehlt noch. |
| Tests | 🟠 | Unit-Tests und automatische Messungen an synthetischen Signalen; kein fremder Empfänger oder Messgerät. |
| Hardware | 🔴 | Nichts lief auf echter Hardware. |
| Dokumentation | 🟠 | Acht README und Notizen zu Signalkette, Pegeln, Schnittstellen und simulierten Messungen. |

## Was es tut

- Portabler C++17-Kern ohne Plattformabhängigkeiten
- Stereo-MPX mit 19-kHz-Pilotton und RDS (die einzige RDS-Engine des Projekts: Gruppen 0A, 2A, 4A, 14A und 14B, nur mit angenommenen Einstellungen gesendet, vollständiger Basis-Zeichensatz) aus Audioquellen mit 44,1, 48, 88,2, 96 kHz oder der Composite-Rate, mit optionalem Spitzenbegrenzer, der standardmäßig aus ist
- Python-Analysator, der Pilotton und Kanaltrennung misst und das RDS zurückliest

## Architektur

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-AUDIO-DSP - Architektur" width="100%">
</p>

Hauptbestandteile: Level meter, Pre-emphasis and audio low-pass, Stereo MPX generator, RDS groups and modulator, Reference model and analyser.

## Aufbau des Repositorys

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-AUDIO-DSP - Aufbau des Repositorys" width="100%">
</p>

## Erste Schritte

Repository klonen, dann Prüfung und Tests ausführen (Python 3.11 oder neuer; die übrigen Werkzeuge hängen von der Sprache des Repositorys ab):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP.git
cd NEXUSWAVE-AUDIO-DSP
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Grundregeln

- Nichts hier ist auf echter Hardware validiert; Ergebnisse stammen aus Dokumenten, Tests oder Simulatoren.
- Kritische Schutzfunktionen sind physisch oder in einer unabhängigen Steuerung; keine Rolle und kein Befehl setzt sie außer Kraft, und jeder Knoten bleibt eigenständig.
- Am Prüfstand mit Kunstlast oder ohne HF-Stufe arbeiten und die Gesetze des Landes einhalten.

## Verwandte Repositorys

**NEXUSWAVE** besteht aus unabhängigen Repositorys. Jedes hat seine eigene Version, eigene Tests und ein eigenes README; das ist die ganze Familie:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Dokumentation, Marke und README-Generator von NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Gemeinsame Verträge, Modelle und Schemata von NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Versionierter HTTP-, WebSocket- und MQTT-Vertrag von NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Client-Bibliotheken der NEXUSWAVE-API
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulatoren, Konformitätsvektoren und Prüfstände von NEXUSWAVE
* **NEXUSWAVE-AUDIO-DSP** (dieses Repository) - Wiederverwendbare DSP-Algorithmen sowie MPX- und RDS-Engine
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Gemeinsame Embedded-Software der NEXUSWAVE-Knoten
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - IP-Audio zu Stereo-MPX und RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Knoten für die RDS-Erzeugung
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Knoten für Audioverarbeitung und Quellenredundanz
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor und Analysator für Audio, MPX und RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetrie, Alarme und autorisierte Steuerung von Sendern
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - API-Server von NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transport, Erkennung und sichere Kommunikation
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Telemetrie- und Alarmdienst des Servers
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Gemeinsame Web-Komponenten und Designregeln
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Webkonsole von NEXUSWAVE
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - Lokaler Touchscreen zur Bedienung
* **[NEXUSWAVE-HMI-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-HMI-NETWORK)** - Ein eigenständiges Bedienpult für Werkbank oder Wand: ein 10,1-Zoll-Touchbildschirm mit ESP32-P4, der für sich allein arbeitet und den Server über Ethernet oder WLAN erreicht
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Elektronik, Mechanik und analoge MPX-Kette
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Werkzeuge für Test, Diagnose und Wartung
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installiert und aktualisiert NEXUSWAVE auf einem Rechner
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Fernbedienung und Überwachung auf Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Fernbedienung und Überwachung auf dem iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Zustand und Alarme auf einer Wear-OS-Uhr

## 👤 Autor

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Lizenz

GPL-3.0-or-later. Siehe [LICENSE](LICENSE). Lizenzen von Drittcode vor der Wiederverwendung prüfen.
