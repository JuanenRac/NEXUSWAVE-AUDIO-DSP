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
  <b>Français</b> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Algorithmes DSP réutilisables et moteurs MPX et RDS

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.6-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**Où en est le projet :** version 0.0.6. Il existe un premier prototype de génération, MPX stéréo avec pilote et RDS de base, mesuré uniquement en simulation sur PC. Rien n'a été essayé sur du matériel réel.

| | |
|---|---|
| Tests | 75 (`ctest`, `unittest`) |

## Vue d'ensemble

NEXUSWAVE est une plateforme modulaire de nœuds, de sous-systèmes et d'outils pour générer, traiter, distribuer, surveiller et contrôler la radiodiffusion FM analogique. Elle travaille en MPX bande de base ; elle ne génère ni n'amplifie de RF.

Le traitement du signal partagé par les nœuds, séparé de l'intégration des produits. Il contient les moteurs MPX et RDS sous forme de bibliothèques, avec un modèle de référence et un analyseur en Python qui mesure le signal. Un premier prototype génère du MPX stéréo avec RDS de base, essayé uniquement en simulation. Il contient aussi le modèle de l'état de la chaîne audio qu'un nœud publie, avec son texte JSON, vérifié par rapport au contrat du serveur. Il contient un processeur audio de radiodiffusion logiciel (contrôle automatique de gain, compresseur à trois bandes, limiteur de crêtes à anticipation, indicateurs et profils nommés ; par défaut seul le limiteur agit), essayé uniquement avec des signaux inventés sur PC. Le moteur RDS accepte aussi une liste de noms de station, chacun envoyé un certain nombre de fois, et peut changer le RadioText sans basculer son drapeau A/B. Trois entrées peuvent changer ce qui passe à l'antenne, toutes désactivées tant que les réglages ne les activent pas : une partie d'UECP sur TCP, des lignes du titre en cours sur TCP ou depuis un fichier et une grille des programmes ; le moteur envoie aussi des groupes au format libre et annonce des applications de données ouvertes (docs/LIVE.md). Essayé uniquement avec des tests sur PC ; rien ici n'émet. Il a aussi les messages routiers (TMC) et les alertes d’urgence (EWS), tous deux désactivés d’origine et essayés avec aucun récepteur (docs/TMC_EWS.md). Une alarme ou un test d'urgence se termine seul après une durée réglable (30 minutes d'usine, jusqu'à 1440 ; 0 ne fixe aucune limite), comptée en groupes émis ; vérifié uniquement par des tests sur PC, sans récepteur.

## Captures d'écran

<p align="center">
  <img src="docs/screenshots/audio-dsp-measurements.png" alt="Premières lignes des mesures du signal composite écrit par le générateur. Simulation sur PC : rien n'a été mesuré sur du matériel." width="100%">
</p>

<p align="center"><em>Premières lignes des mesures du signal composite écrit par le générateur. Simulation sur PC : rien n'a été mesuré sur du matériel.</em></p>

## État du projet

🟢 Fait et vérifié · 🟡 Fonctionne avec des limites connues · 🟠 Partiel ou non vérifié · 🔴 Pas fait

| Domaine | État | Signification |
|---|---|---|
| Logiciel | 🟠 | Prototype : MPX stéréo avec pilote et RDS de base, à partir de sources à 44,1, 48, 88,2, 96 kHz ou à la fréquence du composite. Limiteur de crêtes optionnel, désactivé par défaut. Pas encore de RDS complet. |
| Tests | 🟠 | Tests unitaires et mesures automatiques sur des signaux synthétiques ; aucun récepteur ni instrument tiers. |
| Matériel | 🔴 | Rien n'a tourné sur du matériel réel. |
| Documentation | 🟠 | Huit README et des notes sur la chaîne, les niveaux, les interfaces et les mesures simulées. |

## Ce qu'il fait

- Cœur C++17 portable sans dépendances de plateforme
- MPX stéréo avec pilote 19 kHz et RDS (le moteur RDS unique du projet : groupes 0A, 2A, 4A, 14A et 14B, émis seulement avec des réglages acceptés, tout le jeu de caractères de base) à partir de sources audio à 44,1, 48, 88,2, 96 kHz ou à la fréquence du composite, avec un limiteur de crêtes optionnel désactivé par défaut
- Analyseur Python qui mesure le pilote et la séparation et relit le RDS

## Architecture

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-AUDIO-DSP - Architecture" width="100%">
</p>

Parties principales: Level meter, Pre-emphasis and audio low-pass, Stereo MPX generator, RDS groups and modulator, Reference model and analyser.

## Structure du dépôt

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-AUDIO-DSP - Structure du dépôt" width="100%">
</p>

## Démarrage

Clonez le dépôt puis lancez le contrôle et les tests (Python 3.11 ou plus récent ; les autres outils dépendent du langage du dépôt) :

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP.git
cd NEXUSWAVE-AUDIO-DSP
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Règles de base

- Rien ici n'est validé sur du matériel réel ; les résultats viennent de documents, de tests ou de simulateurs.
- Les protections critiques sont physiques ou dans un contrôleur indépendant ; aucun rôle ni commande ne les annule, et chaque nœud reste autonome.
- Au banc, utilisez une charge fictive ou aucun étage RF et respectez la loi de votre pays.

## Dépôts liés

**NEXUSWAVE** est composé de dépôts indépendants. Chacun a sa version, ses tests et son README ; voici toute la famille :

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentation, marque et générateur de README de NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contrats, modèles et schémas partagés de NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contrat HTTP, WebSocket et MQTT versionné de NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Bibliothèques clientes de l'API NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simulateurs, vecteurs de conformité et bancs de NEXUSWAVE
* **NEXUSWAVE-AUDIO-DSP** (ce dépôt) - Algorithmes DSP réutilisables et moteurs MPX et RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Logiciel embarqué commun des nœuds NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Audio IP vers MPX stéréo et RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Nœud de génération RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nœud de traitement audio et de redondance des sources
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Moniteur et analyseur audio, MPX et RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Télémétrie, alarmes et contrôle autorisé d'émetteurs
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Serveur d'API de NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transport, découverte et communication sécurisée
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Service de télémétrie et d'alarmes du serveur
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Composants web partagés et règles de design
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Console web de NEXUSWAVE
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - Écran tactile local d'exploitation
* **[NEXUSWAVE-HMI-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-HMI-NETWORK)** - Un panneau autonome pour l'établi ou le mur : un écran tactile ESP32-P4 de 10,1 pouces qui fonctionne seul et joint le serveur par Ethernet ou Wi-Fi
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Électronique, mécanique et chaîne MPX analogique
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilitaires de test, de diagnostic et de maintenance
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Installe et met à jour NEXUSWAVE sur un ordinateur
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Exploitation et supervision à distance sur Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Exploitation et supervision à distance sur iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - État et alarmes sur une montre Wear OS

## 👤 Auteur

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licence

GPL-3.0-or-later. Voir [LICENSE](LICENSE). Vérifiez les licences du code tiers avant de le réutiliser.
