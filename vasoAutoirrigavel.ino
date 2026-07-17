/*
  Vaso Auto-Irrigável 
  ------=======-------
  ESCALANDO PRA MAIS PLANTAS:
    - NUM_PLANTAS, pinoRele[], pinoSensor[], VALOR_SECO[], VALOR_UMIDO[],
      LIMIAR_UMIDADE[], TEMPO_REGA_MS[] e CHECAGENS_COOLDOWN[] são todos
      por planta -> só adiciona mais um valor em cada array.
    - CICLOS_SONO_ENTRE_CHECAGENS é COMPARTILHADO entre todas as
      plantas (um Arduino só, um loop só, dorme uma vez por volta).
      Se mudar esse valor, recalcule o CHECAGENS_COOLDOWN de cada
      planta, porque ele depende desse intervalo.

  ============================================================
*/

#include <avr/sleep.h>
#include <avr/wdt.h>

// ===================== CONFIGURAÇÃO POR PLANTA =====================

const int NUM_PLANTAS = 1;

const int pinoRele[NUM_PLANTAS]   = {7};
const int pinoSensor[NUM_PLANTAS] = {A0};

const int pinoPowerSensor[NUM_PLANTAS] = {6};
const unsigned long LIGA_SENSOR_MS = 50; // tempo pra sensor estabilizar

const int VALOR_SECO[NUM_PLANTAS]  = {620};  // leitura do sensor no ar/seco
const int VALOR_UMIDO[NUM_PLANTAS] = {290};  // leitura do sensor na água

const int LIMIAR_UMIDADE[NUM_PLANTAS]      = {20};   // % abaixo disso, rega
const unsigned long TEMPO_REGA_MS[NUM_PLANTAS] = {5000}; // bomba ligada (ms)
const int CHECAGENS_COOLDOWN[NUM_PLANTAS]  = {24};   // ver guia acima

int cooldownRestante[NUM_PLANTAS] = {0};

const int RELE_LIGADO   = LOW;
const int RELE_DESLIGADO = HIGH;

const int CICLOS_SONO_ENTRE_CHECAGENS = 450; // ~1h (450 x 8s)

// ===================== WATCHDOG (DEEP SLEEP) =====================

ISR(WDT_vect) {}

void configuraWatchdog() {
  MCUSR &= ~(1 << WDRF);
  WDTCSR |= (1 << WDCE) | (1 << WDE);
  WDTCSR = (1 << WDP0) | (1 << WDP3); // 8s por ciclo
  WDTCSR |= (1 << WDIE);              // interrompe, não reseta
}

void dormirUmCiclo() {
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();
  sleep_mode();
  sleep_disable();
}

void dormirCiclos(int n) {
  for (int i = 0; i < n; i++) dormirUmCiclo();
}

// ===================== SETUP =====================

void setup() {
  Serial.begin(9600);
  for (int i = 0; i < NUM_PLANTAS; i++) {
    pinMode(pinoRele[i], OUTPUT);
    digitalWrite(pinoRele[i], RELE_DESLIGADO);
    pinMode(pinoSensor[i], INPUT);
    pinMode(pinoPowerSensor[i], OUTPUT);
    digitalWrite(pinoPowerSensor[i], LOW); // sensor começa desligado
  }
  configuraWatchdog();
}

// ===================== LOOP =====================

void loop() {
  for (int i = 0; i < NUM_PLANTAS; i++) {
    digitalWrite(pinoPowerSensor[i], HIGH); // liga o sensor só agora
    delay(LIGA_SENSOR_MS);                  // espera estabilizar
    int leitura = analogRead(pinoSensor[i]);
    digitalWrite(pinoPowerSensor[i], LOW);  // desliga de novo, já leu

    int umidade = map(leitura, VALOR_SECO[i], VALOR_UMIDO[i], 0, 100);
    umidade = constrain(umidade, 0, 100);

    Serial.print("Planta ");
    Serial.print(i);
    Serial.print(" - Umidade: ");
    Serial.print(umidade);
    Serial.println("%");

    if (cooldownRestante[i] > 0) {
      cooldownRestante[i]--;
      Serial.println("  (em cooldown, aguardando)");
      continue;
    }

    if (umidade < LIMIAR_UMIDADE[i]) {
      Serial.print("Planta ");
      Serial.print(i);
      Serial.println(": solo seco, regando...");

      digitalWrite(pinoRele[i], RELE_LIGADO);
      delay(TEMPO_REGA_MS[i]);
      digitalWrite(pinoRele[i], RELE_DESLIGADO);

      cooldownRestante[i] = CHECAGENS_COOLDOWN[i];
    }
  }

  dormirCiclos(CICLOS_SONO_ENTRE_CHECAGENS);
}