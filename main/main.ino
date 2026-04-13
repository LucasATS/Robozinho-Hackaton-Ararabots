#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <Dabble.h>
#include <SoftwareSerial.h>


// --- PINOS MOTORES (L298N) ---
const int IN1 = 2;
const int IN2 = 4;
const int IN3 = 8;
const int IN4 = 7;
const int ENA = 5;
const int ENB = 3;


// --- PINOS LDR ---
const int LDR_ESQ = A2;
const int LDR_DIR = A4;
const int LIMIAR_LUZ = 400;  // Valor mínimo para o robô começar a andar (0 a 1023)
const int TOLERANCIA = 50;   // Diferença entre LDRs para decidir a direção


// --- CONTROLE DE ESTADO ---
int velocidade = 200;
bool modoSeguidor = false;
bool trancaBotao = false;


SoftwareSerial myBT(10, 11);

void setup() {
  Serial.begin(9600);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  stopMotors();

  myBT.begin(9600);
  Serial.println("Configurando OneBitBot...");

  myBT.print("AT+NAMEonebitbot");
  delay(500);
  myBT.print("AT+TYPE0");
  delay(500);
  myBT.print("AT+IMME0");
  delay(500);
  myBT.print("AT+START");
  delay(500);

  Dabble.begin(myBT);
  Serial.println("Iniciado no modo: CONTROLE REMOTO");
}

void loop() {
  Dabble.processInput();

  // --- LÓGICA DE TROCA DE MODO (SELECT) ---
  if (GamePad.isSelectPressed()) {
    if (!trancaBotao) {
      modoSeguidor = !modoSeguidor;
      trancaBotao = true;  // Trava para mudar apenas uma vez
      stopMotors();
      Serial.print("Mudando para modo: ");
      Serial.println(modoSeguidor ? "SEGUIDOR DE LUZ" : "CONTROLE REMOTO");
    }
  } else {
    trancaBotao = false;  // Destrava quando solta o botão
  }

  // --- EXECUÇÃO DO MODO ATIVO ---
  if (modoSeguidor) {
    seguirLuz();
  } else {
    controleManual();
  }
}


// --- MODO: CONTROLE REMOTO ---
void controleManual() {
  if (GamePad.isUpPressed()) forward(velocidade);
  else if (GamePad.isDownPressed()) backward(velocidade);
  else if (GamePad.isLeftPressed()) turnLeft(velocidade);
  else if (GamePad.isRightPressed()) turnRight(velocidade);
  else stopMotors();
}


// --- MODO: SEGUIDOR DE LUZ ---
void seguirLuz() {
  int valEsq = analogRead(LDR_ESQ);
  int valDir = analogRead(LDR_DIR);

  // Se houver pouca luz em ambos, para o robô
  if (valEsq < LIMIAR_LUZ && valDir < LIMIAR_LUZ) { stopMotors(); }
  // Luz muito mais forte na direita com a velocidade reduzida para maior precisão
  else if (valDir > valEsq + TOLERANCIA) { turnRight(velocidade - 50); }
  // Luz muito mais forte na esquerda
  else if (valEsq > valDir + TOLERANCIA) { turnLeft(velocidade - 50); }
  // Luz equilibrada (anda em frente)
  else { forward(velocidade - 50); }
}

// --- FUNÇÕES DE MOVIMENTO (CORRIGIDAS) ---
void forward(int speed) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  applySpeed(speed, speed);
}

void backward(int speed) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  applySpeed(speed, speed);
}

void turnLeft(int speed) {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  applySpeed(speed, speed);
}

void turnRight(int speed) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  applySpeed(speed, speed);
}

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  applySpeed(0, 0);
}

void applySpeed(int leftSpeed, int rightSpeed) {
  analogWrite(ENA, constrain(leftSpeed, 0, 255));
  analogWrite(ENB, constrain(rightSpeed, 0, 255));
}