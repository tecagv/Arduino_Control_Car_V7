// ============================================
// Arduino_Control_Car_V7
// ============================================

#include <Servo.h>

// ============================================
// Configurações de Pinos
// ============================================
const int PIN_MOTOR_ESQUERDO_A = 5;   // PWM
const int PIN_MOTOR_ESQUERDO_B = 6;   // PWM
const int PIN_MOTOR_DIREITO_A   = 9;   // PWM
const int PIN_MOTOR_DIREITO_B   = 10;  // PWM

const int PIN_SERVO = 11;             // Servo motor

const int PIN_SENSOR_TRIG = 3;        // Trigger do ultrassônico
const int PIN_SENSOR_ECHO = 2;        // Echo do ultrassônico

const int PIN_SENSOR_OBSTACULO = 13; // Sensor de obstáculo (indicador)

const int PIN_SIRENE = 7;             // Sirene

const int PIN_FAROL_ESQUERDO = 4;     // Farol esquerdo
const int PIN_FAROL_DIREITO  = 8;     // Farol direito

const int PIN_LANTERNA_TRASEIRA = 12; // Lanterna traseira

// Pinos dos piscas (array para iterar)
const int PIN_PISCAS[] = {4, 8, 12, 7};

// ============================================
// Configurações de Velocidade e Tempo
// ============================================
const int VELOCIDADE_PADRAO = 150;    // 0-255 (PWM)
const int VELOCIDADE_MINIMA  = 0;
const int VELOCIDADE_MAXIMA  = 255;

const int TEMPO_PISCA = 100;          // ms

const int DISTANCIA_LIMITE_OBSTACULO = 30; // cm (parar/evitar se <= 30)

// ============================================
// Estados e Modos
// ============================================
enum EstadoMovimento {
  PARADO,
  FRENTE,
  TRAS,
  ESQUERDA,
  DIREITA,
  AUTONOMO
};

// ============================================
// Variáveis Globais
// ============================================
Servo servoMotor;
int velocidadeAtual = VELOCIDADE_PADRAO;
EstadoMovimento estadoAtual = PARADO;
bool debugMode = false;

// ============================================
// Funções Auxiliares
// ============================================

int constrainValue(int value, int minVal, int maxVal) {
  if (value < minVal) return minVal;
  if (value > maxVal) return maxVal;
  return value;
}

void debugLog(const String &message) {
  if (debugMode) Serial.println(message);
}

// ============================================
// Controle de Motores
// ============================================

void pararMotores() {
  analogWrite(PIN_MOTOR_ESQUERDO_A, 0);
  analogWrite(PIN_MOTOR_ESQUERDO_B, 0);
  analogWrite(PIN_MOTOR_DIREITO_A, 0);
  analogWrite(PIN_MOTOR_DIREITO_B, 0);
  estadoAtual = PARADO;
  debugLog("Motores parados.");
}

void moverFrente() {
  analogWrite(PIN_MOTOR_DIREITO_B, 0);
  analogWrite(PIN_MOTOR_ESQUERDO_B, 0);

  analogWrite(PIN_MOTOR_DIREITO_A, velocidadeAtual);
  analogWrite(PIN_MOTOR_ESQUERDO_A, velocidadeAtual);

  digitalWrite(PIN_LANTERNA_TRASEIRA, LOW);
  estadoAtual = FRENTE;
  debugLog("Movendo para frente.");
}

void moverTras() {
  analogWrite(PIN_MOTOR_DIREITO_A, 0);
  analogWrite(PIN_MOTOR_ESQUERDO_A, 0);

  analogWrite(PIN_MOTOR_DIREITO_B, velocidadeAtual);
  analogWrite(PIN_MOTOR_ESQUERDO_B, velocidadeAtual);

  digitalWrite(PIN_LANTERNA_TRASEIRA, HIGH);
  estadoAtual = TRAS;
  debugLog("Movendo para trás.");
}

void virarEsquerda() {
  // Ajuste depende do driver: aqui mantive sua lógica original,
  // apenas garantindo desligar o lado "oposto".
  analogWrite(PIN_MOTOR_DIREITO_B, 0);
  analogWrite(PIN_MOTOR_ESQUERDO_B, 0);

  analogWrite(PIN_MOTOR_DIREITO_A, 0);
  analogWrite(PIN_MOTOR_ESQUERDO_A, velocidadeAtual);

  digitalWrite(PIN_LANTERNA_TRASEIRA, LOW);
  estadoAtual = ESQUERDA;
  debugLog("Virando à esquerda.");
}

void virarDireita() {
  analogWrite(PIN_MOTOR_DIREITO_B, 0);
  analogWrite(PIN_MOTOR_ESQUERDO_B, 0);

  analogWrite(PIN_MOTOR_ESQUERDO_A, 0);
  analogWrite(PIN_MOTOR_DIREITO_A, velocidadeAtual);

  digitalWrite(PIN_LANTERNA_TRASEIRA, LOW);
  estadoAtual = DIREITA;
  debugLog("Virando à direita.");
}

// ============================================
// Luzes
// ============================================

void ligarFarois() {
  digitalWrite(PIN_FAROL_ESQUERDO, HIGH);
  digitalWrite(PIN_FAROL_DIREITO, HIGH);
  debugLog("Faróis ligados.");
}

void desligarFarois() {
  digitalWrite(PIN_FAROL_ESQUERDO, LOW);
  digitalWrite(PIN_FAROL_DIREITO, LOW);
  debugLog("Faróis desligados.");
}

void ligarSirene() {
  digitalWrite(PIN_SIRENE, HIGH);
  debugLog("Sirene ligada.");
}

void desligarSirene() {
  digitalWrite(PIN_SIRENE, LOW);
  debugLog("Sirene desligada.");
}

void piscarLuzes() {
  for (int i = 0; i < 4; i++) {
    digitalWrite(PIN_PISCAS[i], HIGH);
    delay(TEMPO_PISCA);
    digitalWrite(PIN_PISCAS[i], LOW);
    delay(TEMPO_PISCA);
  }
  debugLog("Piscando luzes.");
}

// ============================================
// Servo
// ============================================

void centralizarServo() {
  servoMotor.write(90);
  debugLog("Servo centralizado.");
}

void varrerServo() {
  servoMotor.write(30);  // Esquerda
  delay(1000);
  servoMotor.write(90);  // Centro
  delay(700);
  servoMotor.write(150); // Direita
  delay(700);
  centralizarServo();
  debugLog("Varredura do servo concluída.");
}

// ============================================
// Sensor ultrassônico
// ============================================

int lerDistancia() {
  digitalWrite(PIN_SENSOR_TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(PIN_SENSOR_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_SENSOR_TRIG, LOW);

  long duracao = pulseIn(PIN_SENSOR_ECHO, HIGH, 30000UL); // timeout ~30ms
  if (duracao == 0) return 999; // se falhar, retorna algo alto

  int distancia = (duracao / 2) / 29; // cm
  debugLog("Distância: " + String(distancia) + " cm");
  return distancia;
}

// ============================================
// Modo Autônomo
// ============================================

void modoAutonomoTick() {
  int distancia = lerDistancia();

  if (distancia <= DISTANCIA_LIMITE_OBSTACULO) {
    debugLog("Obstáculo detectado! Distância: " + String(distancia) + " cm");
    digitalWrite(PIN_SENSOR_OBSTACULO, HIGH);

    pararMotores();
    delay(200);

    moverTras();
    delay(500);

    virarEsquerda();
    delay(600);

    digitalWrite(PIN_SENSOR_OBSTACULO, LOW);
  } else {
    moverFrente();
  }
}

// wrapper para ativar o modo
void ativarModoAutonomo() {
  estadoAtual = AUTONOMO;
  debugLog("Modo AUTONOMO ativado.");
}

// ============================================
// Processamento de Comandos
// ============================================

void processarComando(char comando) {
  switch (comando) {
    case 'a': // Frente
      if (estadoAtual == AUTONOMO) estadoAtual = PARADO;
      moverFrente();
      break;

    case 'b': // Esquerda
      if (estadoAtual == AUTONOMO) estadoAtual = PARADO;
      virarEsquerda();
      break;

    case 'c': // Parar
      pararMotores();
      desligarSirene();
      desligarFarois();
      digitalWrite(PIN_LANTERNA_TRASEIRA, HIGH);
      centralizarServo();
      estadoAtual = PARADO;
      break;

    case 'd': // Direita
      if (estadoAtual == AUTONOMO) estadoAtual = PARADO;
      virarDireita();
      break;

    case 'e': // Trás
      if (estadoAtual == AUTONOMO) estadoAtual = PARADO;
      moverTras();
      break;

    case 'f': // Modo autônomo (deve ficar ativo)
      ativarModoAutonomo();
      break;

    case 'g': // Varredura do servo
      varrerServo();
      break;

    case 'h': // Ligar faróis
      ligarFarois();
      break;

    case 'i': // Ligar sirene
      ligarSirene();
      break;

    // Observação: os comandos j/k/l/n/o/p são manuais e dependem MUITO do seu driver.
    // Mantive a lógica original, mas isso pode ser incorreto para pinos PWM.
    case 'j': // Ligar farol direito
      digitalWrite(PIN_FAROL_DIREITO, HIGH);
      break;

    case 'k': // Ligar motor esquerdo B (manual - potencialmente problemático)
      analogWrite(PIN_MOTOR_ESQUERDO_B, velocidadeAtual);
      break;

    case 'l': // Ligar motor esquerdo A (manual - potencialmente problemático)
      analogWrite(PIN_MOTOR_ESQUERDO_A, velocidadeAtual);
      break;

    case 'm': // Desligar sensor de obstáculo
      digitalWrite(PIN_SENSOR_OBSTACULO, LOW);
      break;

    case 'n': // Desligar motor direito B
      analogWrite(PIN_MOTOR_DIREITO_B, 0);
      break;

    case 'o': // Desligar motor direito A
      analogWrite(PIN_MOTOR_DIREITO_A, 0);
      break;

    case 'p': // Desligar motor esquerdo B
      analogWrite(PIN_MOTOR_ESQUERDO_B, 0);
      break;

    case 'q': // Pisca-pisca
      piscarLuzes();
      break;

    case '+': // Aumentar velocidade
      velocidadeAtual = constrainValue(velocidadeAtual + 10, VELOCIDADE_MINIMA, VELOCIDADE_MAXIMA);
      debugLog("Velocidade aumentada para: " + String(velocidadeAtual));
      break;

    case '-': // Diminuir velocidade
      velocidadeAtual = constrainValue(velocidadeAtual - 10, VELOCIDADE_MINIMA, VELOCIDADE_MAXIMA);
      debugLog("Velocidade diminuída para: " + String(velocidadeAtual));
      break;

    case 'D': // Ativar/desativar modo debug
      debugMode = !debugMode;
      debugLog("Modo debug " + String(debugMode ? "ativado" : "desativado"));
      break;

    default:
      debugLog("Comando desconhecido: " + String(comando));
      break;
  }
}

// ============================================
// Arduino
// ============================================

void setup() {
  Serial.begin(9600);
  debugLog("Sistema inicializado.");

  pinMode(PIN_MOTOR_ESQUERDO_A, OUTPUT);
  pinMode(PIN_MOTOR_ESQUERDO_B, OUTPUT);
  pinMode(PIN_MOTOR_DIREITO_A, OUTPUT);
  pinMode(PIN_MOTOR_DIREITO_B, OUTPUT);

  pinMode(PIN_SENSOR_ECHO, INPUT);
  pinMode(PIN_SENSOR_TRIG, OUTPUT);

  pinMode(PIN_SENSOR_OBSTACULO, OUTPUT);
  pinMode(PIN_SIRENE, OUTPUT);
  pinMode(PIN_FAROL_ESQUERDO, OUTPUT);
  pinMode(PIN_FAROL_DIREITO, OUTPUT);
  pinMode(PIN_LANTERNA_TRASEIRA, OUTPUT);

  for (int i = 0; i < 4; i++) {
    pinMode(PIN_PISCAS[i], OUTPUT);
  }

  servoMotor.attach(PIN_SERVO);
  centralizarServo();

  pararMotores();
  digitalWrite(PIN_LANTERNA_TRASEIRA, HIGH);
  debugLog("Setup concluído. Pronto para receber comandos.");
}

void loop() {
  if (Serial.available() > 0) {
    char comando = Serial.read();
    processarComando(comando);
  }

  if (estadoAtual == AUTONOMO) {
    modoAutonomoTick();
  }
}