#include <Wire.h>
#include <SoftWire.h>
#include "MAX30105.h"      // Biblioteca original (Hardware I2C)
#include "MAX30105_Soft.h" // Biblioteca cópia (SoftWire)

// Sensor 1: SoftWire nos pinos 0 e 1
SoftWire sw1(0, 1);
uint8_t sw1Tx[32], sw1Rx[32];
MAX30105_Soft sensor1;

// Sensor 2: Wire padrão nos pinos 8 e 9
MAX30105 sensor2;

void setup() {
  Serial.begin(115200);
  delay(3000); // Tempo extra para abrir o Monitor Serial
  Serial.println("\n--- INICIANDO TESTE ---");

  sw1.setTxBuffer(sw1Tx, sizeof(sw1Tx));
  sw1.setRxBuffer(sw1Rx, sizeof(sw1Rx));
  sw1.setDelay_us(10);
  sw1.setTimeout_ms(100);
  sw1.enablePullups(true);

  byte ledBrightness = 0x2F; // Brilho moderado (evita ruído de energia nos 3.3V)
  byte sampleAverage = 8;    // Média interna de 8 amostras (suaviza o sinal)
  byte ledMode = 2;          // 2 = Red + IR
  int sampleRate = 100;      // 100 Hz (ideal para 2 sensores)
  int pulseWidth = 411;      // Maior resolução (18-bit)
  int adcRange = 4096;       // Faixa do conversor

  Serial.println("1. Testando Sensor 1 (SoftWire 0, 1)...");
  if (!sensor1.begin(sw1)) {
    Serial.println("ERRO: Sensor 1 nao respondeu.");
  } else {
    Serial.println("OK: Sensor 1 encontrado!");
    sensor1.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);
  }

  Serial.println("2. Testando Sensor 2 (Wire 8, 9)...");
  Wire.begin(8, 9);
  if (!sensor2.begin(Wire, I2C_SPEED_STANDARD)) {
    Serial.println("ERRO: Sensor 2 nao respondeu.");
  } else {
    Serial.println("OK: Sensor 2 encontrado!");
    sensor2.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);
  }
}

void loop() {
  Serial.print("IR1:");
  Serial.print(sensor1.getIR());
  Serial.print(", IR2:");
  Serial.println(sensor2.getIR());
}