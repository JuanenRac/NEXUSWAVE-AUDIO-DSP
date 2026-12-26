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
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <b>Italiano</b> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Algoritmi DSP riutilizzabili e motori MPX e RDS

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.6-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**A che punto è:** versione 0.0.6. Esiste un primo prototipo di generazione, MPX stereo con pilota e RDS di base, misurato solo in simulazione su PC. Nulla è stato provato su hardware reale.

| | |
|---|---|
| Test | 75 (`ctest`, `unittest`) |

## Panoramica

NEXUSWAVE è una piattaforma modulare di nodi, sottosistemi e strumenti per generare, elaborare, distribuire, sorvegliare e controllare la radiodiffusione FM analogica. Lavora con MPX in banda base; non genera né amplifica RF.

L'elaborazione del segnale condivisa dai nodi, separata dall'integrazione dei prodotti. Contiene i motori MPX e RDS come librerie, con un modello di riferimento e un analizzatore in Python che misura il segnale. Un primo prototipo genera MPX stereo con RDS di base, provato solo in simulazione. Contiene anche il modello dello stato della catena audio che un nodo pubblica, con il suo testo JSON, verificato rispetto al contratto del server. Ha un processore audio software per radiodiffusione (controllo automatico del guadagno, compressore a tre bande, limitatore di picco con anticipo, indicatori e profili con nome; in origine agisce solo il limitatore), provato solo con segnali inventati su PC. Il motore RDS accetta anche un elenco di nomi dell'emittente, ciascuno inviato un certo numero di volte, e può cambiare il RadioText senza invertire il flag A/B. Tre ingressi possono cambiare ciò che va in onda, tutti spenti finché le impostazioni non li accendono: una parte di UECP su TCP, righe del brano in corso su TCP o da un file e un orario dei programmi; invia inoltre gruppi a formato libero e annuncia applicazioni di dati aperti (docs/LIVE.md). Provato solo con test su PC; nulla qui trasmette. Ha anche i messaggi sul traffico (TMC) e gli avvisi di emergenza (EWS), entrambi spenti di fabbrica e non provati con alcun ricevitore (docs/TMC_EWS.md). Un allarme o una prova di emergenza termina da sé dopo un tempo configurabile (30 minuti di fabbrica, fino a 1440; 0 non pone limiti), contato in gruppi trasmessi; verificato solo con test su PC, senza ricevitore.

## Schermate

<p align="center">
  <img src="docs/screenshots/audio-dsp-measurements.png" alt="Prime righe delle misure del segnale composito scritto dal generatore. Simulazione su PC: nulla è stato misurato su apparecchi." width="100%">
</p>

<p align="center"><em>Prime righe delle misure del segnale composito scritto dal generatore. Simulazione su PC: nulla è stato misurato su apparecchi.</em></p>

## Stato del progetto

🟢 Fatto e verificato · 🟡 Funziona con limiti noti · 🟠 Parziale o non verificato · 🔴 Non fatto

| Area | Stato | Cosa significa |
|---|---|---|
| Software | 🟠 | Prototipo: MPX stereo con pilota e RDS di base, da sorgenti a 44,1, 48, 88,2, 96 kHz o alla frequenza del composito. Limitatore di picco opzionale, spento per impostazione predefinita. Manca l'RDS completo. |
| Test | 🟠 | Test unitari e misure automatiche su segnali sintetici; nessun ricevitore o strumento di terzi. |
| Hardware | 🔴 | Nulla è stato eseguito su hardware reale. |
| Documentazione | 🟠 | Otto README e note sulla catena, i livelli, le interfacce e le misure simulate. |

## Cosa fa

- Nucleo C++17 portabile senza dipendenze di piattaforma
- MPX stereo con pilota a 19 kHz e RDS (l'unico motore RDS del progetto: gruppi 0A, 2A, 4A, 14A e 14B, inviato solo con impostazioni accettate, l'intero set di caratteri di base) da sorgenti audio a 44,1, 48, 88,2, 96 kHz o alla frequenza del composito, con un limitatore di picco opzionale spento per impostazione predefinita
- Analizzatore Python che misura pilota e separazione e rilegge l'RDS

## Architettura

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-AUDIO-DSP - Architettura" width="100%">
</p>

Parti principali: Level meter, Pre-emphasis and audio low-pass, Stereo MPX generator, RDS groups and modulator, Reference model and analyser.

## Struttura del repository

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-AUDIO-DSP - Struttura del repository" width="100%">
</p>

## Per iniziare

Clona il repository ed esegui il controllo e i test (Python 3.11 o superiore; gli altri strumenti dipendono dal linguaggio del repository):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP.git
cd NEXUSWAVE-AUDIO-DSP
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Regole di base

- Qui nulla è validato su hardware reale; i risultati vengono da documenti, test o simulatori.
- Le protezioni critiche sono fisiche o in un controllore indipendente; nessun ruolo o comando le esclude e ogni nodo resta autonomo.
- Al banco usa un carico fittizio o nessuno stadio RF e rispetta la legge del tuo paese.

## Repository collegati

**NEXUSWAVE** è formato da repository indipendenti. Ognuno ha la sua versione, i suoi test e il suo README; questa è l'intera famiglia:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentazione, marchio e generatore di README di NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contratti, modelli e schemi condivisi di NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contratto HTTP, WebSocket e MQTT versionato di NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Librerie client dell'API di NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulatori, vettori di conformità e banchi di NEXUSWAVE
* **NEXUSWAVE-AUDIO-DSP** (questo repository) - Algoritmi DSP riutilizzabili e motori MPX e RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Software embedded comune dei nodi NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Audio IP in MPX stereo e RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Nodo di generazione RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nodo di elaborazione audio e ridondanza delle sorgenti
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor e analizzatore di audio, MPX e RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetria, allarmi e controllo autorizzato dei trasmettitori
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Server API di NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Trasporto, rilevamento e comunicazione sicura
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Servizio di telemetria e allarmi del server
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Componenti web condivisi e regole di design
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Console web di NEXUSWAVE
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - Schermo tattile locale di esercizio
* **[NEXUSWAVE-HMI-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-HMI-NETWORK)** - Un pannello autonomo per il banco o la parete: uno schermo touch ESP32-P4 da 10,1 pollici che funziona da solo e raggiunge il server via Ethernet o Wi-Fi
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Elettronica, meccanica e catena MPX analogica
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilità di prova, diagnostica e manutenzione
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installa e aggiorna NEXUSWAVE su un computer
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Controllo remoto e supervisione su Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Gestione e monitoraggio remoti su iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Stato e allarmi su un orologio Wear OS

## 👤 Autore

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licenza

GPL-3.0-or-later. Vedi [LICENSE](LICENSE). Controlla le licenze del codice di terzi prima di riutilizzarlo.
