// #include <SoftwareSerial.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

/* ======================= Pines (claros) ======================= */
#define PIN_BUZZER 2
#define PIN_LED_ALARM_RED 4
#define PIN_LED_RGB 5
#define PIN_LED_WHITE_DIM 6
#define PIN_TRIG 7
#define PIN_ECHO 8
#define PIN_FAN_PWM 9
#define PIN_LED_AC_BLUE 3
#define PIN_LED_STATUS_GREEN 12
#define PIN_TMP36 A0

/* ======================= Bluetooth ======================= */
// #define PIN_BT_RX 11
// #define PIN_BT_TX 10
// SoftwareSerial BT(PIN_BT_RX, PIN_BT_TX);
// Enviar línea con \n
// inline void btSend(const String &s)
// {
  // BT.print(s);
  // BT.print('\n');
// }

// Lectores NO bloqueantes (devuelven true si entregan una línea)
bool btReadLine(String &out)
{
  static String buf;
  // while (BT.available())
  {
    // char c = (char)BT.read();
    // if (c == '\r')
      // continue;
    // if (c == '\n')
    // {
      // out = buf;
      // buf = "";
      // return out.length() > 0;
    // }
    // if (buf.length() < 200)
      // buf += c; // límite simple de seguridad
  }
  return false;
}

bool serialReadLine(String &out)
{
  static String buf;
  while (Serial.available())
  {
    char c = (char)Serial.read();
    if (c == '\r')
      continue;
    if (c == '\n')
    {
      out = buf;
      buf = "";
      return out.length() > 0;
    }
    if (buf.length() < 200)
      buf += c;
  }
  return false;
}

void handleCommand(const String &cmdLine);

/* ======================= Estado del sistema ======================= */
// Seguridad
bool securityArmed = false;   // arranque en UNLOCK
int securityThresholdCm = 50; // umbral en centímetros
bool lastAlarmState = false;

/* ------------ Alarm tuning ------------ */
const int SEC_HYST_CM = 5;
const unsigned long SEC_MIN_TOGGLE_MS = 1000;

// Lámpara RGB (PWM en %)
uint8_t ringBrightnessPct = 0; // leds de color apagado al inicio

// Lámpara blanca (PWM en %)
uint8_t whiteLampBrightnessPct = 0; // apagada al inicio

// Servo garage
Servo garageServo;
int garageOpenDeg = 90; // ángulo “abierto”
int garageCloseDeg = 0; // ángulo “cerrado”
int garagePosDeg = 0;   // posición actual

// TEMP TMP
bool tempAutoDisplay = false;            // OFF por defecto
unsigned long TEMP_INTERVAL_MS = 5000UL; // 5 s fijo
unsigned long tempNextMillis = 0;

/* ======================= Helpers ======================= */

inline void lcdWriteLine()
{
  lcd.setCursor(0, 1);
  lcd.print("                "); // 16 espacios
}

void printLCD(const String &tag)
{
  lcdWriteLine();
  lcd.setCursor(0, 1);
  lcd.print(tag);
}

/* ======================= Leer temperatura - TMP ======================= */
void lcdShowTempOnce()
{
  int raw = analogRead(PIN_TMP36);
  float voltage = raw * (5.0f / 1023.0f); // referencia 5V
  float tempC = (voltage - 0.5f) * 100.0f;

  // // Rango razonable TMP36
  if (tempC < -40.0f || tempC > 125.0f)
  {
    return printLCD("Temp: ---");
  };

  printLCD("Temp " + String(tempC, 1) + " C");
}

// startsWith insensible a mayúsculas/minúsculas
static inline bool startsWithNoCase(const String &cmd, const char *prefix)
{
  String u = cmd;
  u.toUpperCase();
  String p(prefix);
  p.toUpperCase();
  return u.startsWith(p);
}

// % (0..100) → 0..255 PWM (con redondeo)
static inline uint8_t pwmFromPct(uint8_t pct)
{
  if (pct > 100)
    pct = 100;
  return (uint8_t)((pct * 255 + 50) / 100);
}

// Parsea porcentaje "NN" o "NN%" → 0..100 con validación
bool parsePercent(const String &cmdLine, int valueStartIndex, uint8_t &outPercent)
{
  String val = cmdLine.substring(valueStartIndex);
  val.trim();
  if (val.endsWith("%"))
    val.remove(val.length() - 1);
  if (val.length() == 0)
    return false;
  long n = val.toInt();
  if (n < 0 || n > 100)
    return false;
  outPercent = (uint8_t)n;
  return true;
}

/* ======================= Salidas físicas ======================= */

// Aplica salidas discretas (lámpara blanca, ventilador y LED azul indicador)
void applyActuatorsOutput()
{
  analogWrite(PIN_LED_WHITE_DIM, pwmFromPct(whiteLampBrightnessPct));
  analogWrite(PIN_LED_RGB, pwmFromPct(ringBrightnessPct));

  // LED azul encendido si la puerta está abierta, apagado si está cerrada
  if (garagePosDeg == garageCloseDeg)
  {
    digitalWrite(PIN_LED_AC_BLUE, LOW); // cerrada → LED OFF
  }
  else
  {
    digitalWrite(PIN_LED_AC_BLUE, HIGH); // abierta (cualquier ángulo) → LED ON
  }
}

// LED de estado (verde encendido cuando UNLOCK)
void updateStatusLed(bool isUnlocked)
{
  digitalWrite(PIN_LED_STATUS_GREEN, isUnlocked ? HIGH : LOW);
}

/* ======================= Entradas (sensor) ======================= */

// Medición robusta de distancia con HC-SR04 (cm)
long measureDistanceCm()
{
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long durationUs = pulseIn(PIN_ECHO, HIGH, 30000UL); // timeout ~30 ms
  if (durationUs <= 0)
    return 500; // sin lectura -> lejos
  long cm = durationUs / 58;
  if (cm < 2 || cm > 400)
    return 500; // fuera de rango útil
  return cm;
}

/* ======================= Setup ======================= */
void setup()
{
  Serial.begin(9600);
  // BT.begin(9600); // HC-05 default

  lcd.init();      // inicia LCD I²C
  lcd.backlight(); // enciende backlight
  lcd.setCursor(0, 0);
  lcd.print("Casa inteligente");
  lcd.setCursor(0, 1);
  lcd.print("Bienvenido jefe");

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_ALARM_RED, OUTPUT);
  pinMode(PIN_LED_STATUS_GREEN, OUTPUT);
  pinMode(PIN_LED_WHITE_DIM, OUTPUT);
  pinMode(PIN_LED_RGB, OUTPUT);
  pinMode(PIN_LED_AC_BLUE, OUTPUT);
  garageServo.attach(PIN_FAN_PWM);
  garagePosDeg = garageCloseDeg;
  garageServo.write(garagePosDeg);

  applyActuatorsOutput();
  updateStatusLed(true); // UNLOCK visible al inicio (LED verde)

  // Sin impresiones en setup (silencioso)
}

/* ======================= Loop ======================= */
void loop()
{
  String cmdLine;
  // if (btReadLine(cmdLine))
  // {
    // char c = (char)BT.read();
    // Serial.write(c);
    // cmdLine.trim();
    // if (cmdLine.length())
      // handleCommand(cmdLine);
  // }
  // Serial -> BT
  // if (serialReadLine(cmdLine))
  // {
    // char c = (char)Serial.read();
    // Serial.write(c)
    // BT.write(c);
    // cmdLine.trim();
    // if (cmdLine.length())
      // handleCommand(cmdLine);
  // }
  
  if (Serial.available())
  {
  	String cmdLine = Serial.readStringUntil('\n');
	cmdLine.trim();
	if (cmdLine.length())
		handleCommand(cmdLine);
  }

  /* ------------ Lógica de alarma en continuo ------------ */
  if (securityArmed)
  {
    static bool lastAlarmState = false;    // igual que usabas
    static unsigned long lastToggleMs = 0; // para anti-rebote por tiempo

    long distanceCm = measureDistanceCm();

    // umbrales con histéresis
    int lowTh = max(2, securityThresholdCm - SEC_HYST_CM);
    int highTh = securityThresholdCm + SEC_HYST_CM;

    bool alarmNow = lastAlarmState
                        ? (distanceCm < highTh) // si estaba ON, solo se apaga al pasar del alto
                        : (distanceCm < lowTh); // si estaba OFF, solo se enciende al pasar del bajo

    // ¿cambió el estado y ya pasó el tiempo mínimo?
    unsigned long now = millis();
    if (alarmNow != lastAlarmState && (now - lastToggleMs) >= SEC_MIN_TOGGLE_MS)
    {
      lastToggleMs = now;
      lastAlarmState = alarmNow;

      if (alarmNow)
      {
        digitalWrite(PIN_LED_ALARM_RED, HIGH);
        tone(PIN_BUZZER, 2000);
        printLCD("Intruso detectado");
      }
      else
      {
        digitalWrite(PIN_LED_ALARM_RED, LOW);
        noTone(PIN_BUZZER);
        printLCD("Seguridad activa");
      }
    }
  }

  /* ------------ Reforzar indicadores cada ciclo ------------ */
  // Verde encendido si NO está armado (UNLOCK)
  digitalWrite(PIN_LED_STATUS_GREEN, securityArmed ? LOW : HIGH);

  // Si no está armado, asegúrate de que la alarma esté callada
  if (!securityArmed)
  {
    digitalWrite(PIN_LED_ALARM_RED, LOW);
    noTone(PIN_BUZZER);
  }

  // -- -Refresco periódico de temperatura en LCD(si está activo)-- -
  if (tempAutoDisplay && (long)(millis() - tempNextMillis) >= 0)
  {
    lcdShowTempOnce();
    tempNextMillis = millis() + TEMP_INTERVAL_MS;
  }
}

void handleCommand(const String &cmdLine)
{
  if (cmdLine.equalsIgnoreCase("PING"))
  {
    // btSend("OK:PONG");
  }
  // ---------- Seguridad ----------
  if (startsWithNoCase(cmdLine, "SEC:LOCK"))
  {
    securityArmed = true;
    updateStatusLed(false);
    noTone(PIN_BUZZER);
    digitalWrite(PIN_LED_ALARM_RED, LOW);
    printLCD("Seguridad activa");
  }
  else if (startsWithNoCase(cmdLine, "SEC:UNLOCK"))
  {
    securityArmed = false;
    updateStatusLed(true);
    noTone(PIN_BUZZER);
    digitalWrite(PIN_LED_ALARM_RED, LOW);
    printLCD("Seguridad desact");
  }
  else if (startsWithNoCase(cmdLine, "SEC:RANGE:"))
  {
    int valueCm = cmdLine.substring(10).toInt();
    if (valueCm >= 5 && valueCm <= 400)
    {
      securityThresholdCm = valueCm;
      printLCD("Umbral: " + String(securityThresholdCm) + "cm");
    }
    else
    {
      printLCD("Rango invalido");
    }
  }
  // ---------- Luces RGB - NO controladas ----------
  else if (startsWithNoCase(cmdLine, "LIGHTS:BRIGHT:"))
  {
    uint8_t valuePercent;
    if (parsePercent(cmdLine, 14, valuePercent))
    { // 14 = len("LIGHTS:BRIGHT:")
      ringBrightnessPct = valuePercent;
      applyActuatorsOutput();
      printLCD("Luces " + String(valuePercent) + "%");
    }
    else
    {
      printLCD("Brillo invalido");
    }
  }

  // ---------- Luz blanca ----------
  else if (startsWithNoCase(cmdLine, "WHITE:BRIGHT:"))
  {
    uint8_t valuePercent;
    if (parsePercent(cmdLine, 13, valuePercent))
    { // 13 = len("WHITE:BRIGHT:")
      whiteLampBrightnessPct = valuePercent;
      applyActuatorsOutput();
      printLCD("Luz blanca " + String(valuePercent) + "%");
    }
    else
    {
      printLCD("Brillo invalido");
    }
  }

  // ---------- Cochera ----------
  else if (startsWithNoCase(cmdLine, "GARAGE:OPEN"))
  {
    garagePosDeg = garageOpenDeg;
    garageServo.write(garagePosDeg);
    applyActuatorsOutput();
    printLCD("Cochera abierta");
  }
  else if (startsWithNoCase(cmdLine, "GARAGE:CLOSE"))
  {
    garagePosDeg = garageCloseDeg;
    garageServo.write(garagePosDeg);
    applyActuatorsOutput();
    printLCD("Cochera cerrada");
  }
  else if (startsWithNoCase(cmdLine, "GARAGE:POS:"))
  {
    String v = cmdLine.substring(11); // 11 = len("GARAGE:POS:")
    v.trim();

    // Acepta solo números y valida rango
    if (v.length() == 0 || v.indexOf('-') >= 0)
    {
      printLCD("Angulo invalido");
    }
    else
    {
      int deg = v.toInt();
      if (deg >= 0 && deg <= 180)
      {
        garagePosDeg = deg;
        garageServo.write(garagePosDeg);
        applyActuatorsOutput();
        printLCD("Garage a " + String(garagePosDeg) + "deg");
      }
      else
      {
        printLCD("Angulo invalido");
      }
    }
  }
  else if (startsWithNoCase(cmdLine, "GARAGE:STATUS"))
  {
    bool isOpen = (garagePosDeg != garageCloseDeg); // tu regla del LED azul
    Serial.print(F("GARAGE:POS="));
    Serial.print(garagePosDeg);
    Serial.print(F(",GARAGE:OPEN="));
    Serial.println(isOpen ? 1 : 0);
    if (isOpen)
      printLCD("Cochera abierta");
    else
      printLCD("Cochera cerrada");
  }
  // ---------- Temperatura manual ----------
  else if (startsWithNoCase(cmdLine, "TEMP:READ"))
  {
    lcdShowTempOnce();
  }
  // ---------- Auto display ON/OFF cada 5 s ----------
  else if (startsWithNoCase(cmdLine, "TEMP:AUTO:ON:"))
  {
    int seconds = 5; // valor por defecto
    int lastColon = cmdLine.lastIndexOf(':');
    if (lastColon > 0 && lastColon + 1 < (int)cmdLine.length())
    {
      String tail = cmdLine.substring(lastColon + 1);
      tail.trim();
      if (tail.length() > 0)
      {
        int v = tail.toInt();
        if (v >= 1 && v <= 600)
          seconds = v;
      }
    }
    tempAutoDisplay = true;
    TEMP_INTERVAL_MS = (unsigned long)seconds * 1000UL;
    tempNextMillis = millis();
    printLCD(String("Temp auto ") + seconds + "s");
  }
  else if (startsWithNoCase(cmdLine, "TEMP:AUTO:OFF"))
  {
    tempAutoDisplay = false;
    printLCD("Temp auto OFF");
  }
  // ---------- Comando inválido ----------
  else
  {
    printLCD("CMD");
  }
}