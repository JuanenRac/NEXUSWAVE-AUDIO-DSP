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
  <img src="https://img.shields.io/badge/Version-0.0.1-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**Stand:** Version 0.0.1. Es gibt einen ersten Prototyp der Erzeugung, Stereo-MPX mit Pilotton und einfachem RDS, nur in der Simulation am PC gemessen. Nichts wurde auf echter Hardware erprobt.

## Überblick

NEXUSWAVE ist eine modulare Plattform aus Knoten, Teilsystemen und Werkzeugen, um analogen UKW-Rundfunk zu erzeugen, zu verarbeiten, zu verteilen, zu überwachen und zu steuern. Sie arbeitet mit MPX im Basisband; sie erzeugt und verstärkt kein HF-Signal.

Die von den Knoten gemeinsam genutzte Signalverarbeitung, getrennt von der Produktintegration. Sie enthält die MPX- und die RDS-Engine als Bibliotheken mit einem Python-Referenzmodell und einem Analysator, der das Signal misst. Ein erster Prototyp erzeugt Stereo-MPX mit einfachem RDS und ist nur in der Simulation erprobt.

## Projektstatus

🟢 Fertig und geprüft · 🟡 Funktioniert mit bekannten Grenzen · 🟠 Teilweise oder ungeprüft · 🔴 Nicht vorhanden

| Bereich | Stand | Bedeutung |
|---|---|---|
| Software | 🟠 | Prototyp: Stereo-MPX mit Pilotton und einfachem RDS, aus Quellen mit 44,1, 48 kHz oder der Composite-Rate. Noch ohne Spitzenbegrenzer und vollständiges RDS. |
| Tests | 🟠 | Unit-Tests und automatische Messungen an synthetischen Signalen; kein fremder Empfänger oder Messgerät. |
| Hardware | 🔴 | Nichts lief auf echter Hardware. |
| Dokumentation | 🟠 | Acht README und Notizen zu Signalkette, Pegeln, Schnittstellen und simulierten Messungen. |

## Was es tut

- Portabler C++17-Kern ohne Plattformabhängigkeiten
- Stereo-MPX mit 19-kHz-Pilotton und einfachem RDS (Gruppen 0A und 2A), mit Schnittstelle für die Audioquelle
- Python-Analysator, der Pilotton und Kanaltrennung misst und das RDS zurückliest
- Abtastratenwandlung von 44,1- und 48-kHz-Quellen auf die Composite-Rate
- PS und RadioText mit dem vollständigen Basis-Zeichensatz von RDS, einschließlich Akzentbuchstaben und ñ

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

[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE) · [NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API) · [NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK) · [NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE) · [NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)

## Lizenz

GPL-3.0-or-later. Siehe [LICENSE](LICENSE). Lizenzen von Drittcode vor der Wiederverwendung prüfen.
