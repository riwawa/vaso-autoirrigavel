# Vaso Auto-Irrigável
Sistema de irrigação automática para vaso, feito com Arduino, alimentado por energia solar. Monitora a umidade do solo com um sensor capacitivo e liga uma mini bomba d'água quando necessário, sem precisar trocar bateria manualmente.

Projeto pessoal, feito pra cuidar de uma Adenium obesum (rosa do deserto).

## Como funciona

1. Um sensor capacitivo de umidade mede o solo do vaso.
2. O Arduino acorda de tempos em tempos (deep sleep entre checagens), lê o sensor e calcula a umidade em %.
3. Se estiver abaixo do limiar configurado, aciona um relé que liga a mini bomba por um tempo fixo, regando a planta através de uma mangueira de silicone.
4. Depois de regar, o sistema entra em "cooldown" por um período — evita regar de novo cedo demais e encharcar a planta.
5. Toda a energia vem de um painel solar que carrega uma bateria de Li-íon recarregável — sem pilha descartável, sem fio de tomada.

## Hardware

| Componente | Função |
|---|---|
| Arduino Uno (ATmega328 + CH340) | Cérebro do sistema |
| Sensor capacitivo de umidade do solo | Mede a umidade |
| Módulo relé 1 canal 5V | Liga/desliga a bomba |
| Mini bomba d'água submersível 3-6V (IP68) | Bombeia a água |
| Mangueira de silicone 4mm | Leva a água até a planta |
| Painel solar 5V / 2W / 400mA | Gera energia |
| Módulo carregador TP4056 (USB-C) | Carrega a bateria via energia solar |
| Bateria Li-Ion 18650 3,7V (~2550mAh) | Armazena energia |
| Módulo boost MT3608 | Eleva a tensão da bateria pra 5V estável |
| Suporte/case para 1 bateria 18650 | Aloja a bateria |
| Jumpers (macho-macho, macho-fêmea, fêmea-fêmea) | Conexões entre módulos |

## Arquitetura de energia

```
Painel Solar → TP4056 (carregador) → Bateria 18650 → MT3608 (boost 5V)
                                                          │
                                    ┌─────────────────────┴─────────────────────┐
                                    ▼                                           ▼
                                Arduino Uno                                   Relé (COM)
```

O mesmo boost de 5V alimenta tanto o Arduino quanto o relé — uma única fonte de energia faz os dois trabalhos.

## Software

O código (`vaso_autoirrigavel.ino`) inclui:

- **Deep sleep** via Watchdog Timer (`SLEEP_MODE_PWR_DOWN`), em vez de `delay()` contínuo — reduz drasticamente o consumo de energia entre checagens.
- **Estrutura escalável**: cada planta tem seus próprios pinos, calibração, limiar de umidade, tempo de rega e cooldown, guardados em arrays. Adicionar uma nova planta é só adicionar uma posição em cada array.
- **Cooldown por planta**: depois de regar, a planta fica um tempo sem poder regar de novo, evitando encharcar o solo.
- **Sensor ligado por pino digital**: o sensor só é energizado por uma fração de segundo antes de cada leitura, em vez de ficar ligado o tempo todo — mais economia de bateria.

## Calibração

Antes de usar, é preciso calibrar o sensor pro seu solo específico:

1. Sensor ao ar livre (seco) → anota o valor lido → `VALOR_SECO`.
2. Sensor mergulhado em água (até a linha marcada na placa) → anota o valor → `VALOR_UMIDO`.
3. Testa a polaridade do relé (ativo em HIGH ou LOW) antes de conectar a bomba de verdade.

