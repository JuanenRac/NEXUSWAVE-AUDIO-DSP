<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-AUDIO-DSP banner" width="100%">
</p>

# NEXUSWAVE-AUDIO-DSP

<p align="center">
  <a href="README.md">English</a> |
  <a href="README_spa.md">Español</a> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <b>Português</b>
</p>

### Algoritmos DSP reutilizáveis e motores MPX e RDS

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.1-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**Ponto da situação:** versão 0.0.1. Existe um primeiro protótipo de geração, MPX estéreo com piloto e RDS básico, medido apenas em simulação num PC. Nada foi experimentado em hardware real.

## Resumo

O NEXUSWAVE é uma plataforma modular de nós, subsistemas e ferramentas para gerar, processar, distribuir, supervisionar e controlar a radiodifusão FM analógica. Trabalha com MPX em banda base; não gera nem amplifica RF.

O processamento de sinal partilhado pelos nós, separado da integração de cada produto. Contém os motores MPX e RDS como bibliotecas, com um modelo de referência e um analisador em Python que mede o sinal. Um primeiro protótipo gera MPX estéreo com RDS básico, experimentado apenas em simulação.

## Estado do projeto

🟢 Feito e verificado · 🟡 Funciona, com limites conhecidos · 🟠 Feito em parte ou por verificar · 🔴 Por fazer

| Área | Estado | O que significa aqui |
|---|---|---|
| Software | 🟠 | Protótipo: MPX estéreo com piloto e RDS básico, a partir de fontes a 44,1, 48 kHz ou à frequência do composto. Faltam o limitador de picos e o RDS completo. |
| Testes | 🟠 | Testes unitários e medições automáticas com sinais sintéticos; sem recetor nem instrumento de terceiros. |
| Hardware | 🔴 | Nada correu em hardware real. |
| Documentação | 🟠 | Oito README e notas sobre a cadeia, os níveis, as interfaces e as medições simuladas. |

## O que faz

- Núcleo C++17 portátil sem dependências de plataforma
- MPX estéreo com piloto de 19 kHz e RDS básico (grupos 0A e 2A), com uma interface para a fonte de áudio
- Analisador em Python que mede o piloto e a separação e volta a ler o RDS
- Conversão de fontes a 44,1 e 48 kHz para a frequência do composto
- PS e RadioText com todo o conjunto básico de caracteres RDS, incluindo letras acentuadas e ñ

## Arquitetura

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-AUDIO-DSP - Arquitetura" width="100%">
</p>

Partes principais: Level meter, Pre-emphasis and audio low-pass, Stereo MPX generator, RDS groups and modulator, Reference model and analyser.

## Estrutura do repositório

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-AUDIO-DSP - Estrutura do repositório" width="100%">
</p>

## Primeiros passos

Clone o repositório e execute a verificação e os testes (Python 3.11 ou superior; as restantes ferramentas dependem da linguagem do repositório):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP.git
cd NEXUSWAVE-AUDIO-DSP
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Regras básicas

- Nada aqui está validado em hardware real; os resultados vêm de documentos, testes ou simuladores.
- As proteções críticas são físicas ou de um controlador independente; nenhuma função ou comando as anula e cada nó mantém autonomia local.
- Na bancada, use carga fictícia ou nenhum andar de RF e cumpra a lei do seu país.

## Repositórios relacionados

[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE) · [NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API) · [NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK) · [NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE) · [NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)

## Licença

GPL-3.0-or-later. Ver [LICENSE](LICENSE). Verifique as licenças do código de terceiros antes de o reutilizar.
