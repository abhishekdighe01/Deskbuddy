#define IN1 16
#define IN2 17
#define IN3 19
#define IN4 21

#define ENA 18
#define ENB 22

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT); 

  ledcAttach(ENA, 1000, 8);
  ledcAttach(ENB, 1000, 8);
}

void loop() {

  // FORWARD
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, 120);
  ledcWrite(ENB, 120);

  delay(1000);   // 1 second forward


  // STOP
  ledcWrite(ENA, 0);
  ledcWrite(ENB, 0);

  delay(500);


  // BACKWARD
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  ledcWrite(ENA, 120);
  ledcWrite(ENB, 120);

  delay(1000);   // 1 second backward


  // STOP
  ledcWrite(ENA, 0);
  ledcWrite(ENB, 0);

  delay(500);
}