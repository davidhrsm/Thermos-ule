#include <LiquidCrystal.h>
#include <Wire.h>
#include <Adafruit_ADS1X15.h>


Adafruit_ADS1115 ads1115;

// Display
const int rs = 12, en = 11, d4 = 5, d5 = 4, d6 = 3, d7 = 2;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

//Maesured Data
float voltage;
float voltage_corrected;
float power;
float intensity;
float offset;

//Zeitvariablen
unsigned long now;
unsigned  long time;
const unsigned long click_delay = 300;
unsigned long clickPendingTime = 0;

//sample
const int samples = 100;
const unsigned long sampleInterval = 4;
unsigned long lastSampleTime = 0;
int sampleCount = 0;
float sampleSum = 0;

//doppelklick bools
bool measurement;
bool clickPending = false;

//Toggle Button
const int toggle_buttonPin = 7;
bool toggle_ON = false;
bool toggle_last_state = LOW;

//Offset Button
const int offset_buttonPin = 6;
bool offset_ON = false;
bool offset_last_state = HIGH;

void print_start_message(){
  lcd.setCursor(0, 0);
  lcd.print("Thermos\341ule");
  lcd.setCursor(0, 1);
  lcd.print((char) 0b11100100);
  lcd.print("V-Meter");
  delay(2000);
  lcd.clear();
}

void voltage_print(){
  int16_t adc0 = ads1115.readADC_SingleEnded(0); // A0 -A1
  // voltage = adc0 * 0.0625; ; //ohne glättung, mittelwert
  unsigned long now = millis();
  if (now - lastSampleTime >= sampleInterval) {
    lastSampleTime =now;

    sampleSum += ads1115.readADC_SingleEnded(0) * 0.0625;
    sampleCount++;

    if (sampleCount >= samples) {
      voltage = sampleSum / samples;
      voltage_corrected = voltage - offset;

          sampleCount = 0; //reset für nächste Mittelung
          sampleSum = 0;
    }
  }
  lcd.setCursor(0,0);
  lcd.print("U = ");
  lcd.print(voltage_corrected,2);
  lcd.print("mV");
}

void intensity_print(){
  power = (2e-9* voltage_corrected * voltage_corrected +2e-6 * voltage_corrected -0.00004 )*1000;
  lcd.setCursor(0, 1);
  intensity = (power/1000) / 0.0016;
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print("I = ");
  lcd.print(intensity, 3);
  lcd.print("W/m^2");
}

void power_print(){
  power = (2e-9* voltage_corrected * voltage_corrected +2e-6 * voltage_corrected -0.00004 )*1000;
  lcd.setCursor(0, 1);
    lcd.print("                ");
    lcd.setCursor(0, 1);
    lcd.print("P = ");
    lcd.print(power, 5);
    lcd.print((char) 0b11100100);
    lcd.print("W");
}

void read_data() {
  power = 2e-9* voltage_corrected * voltage_corrected +2e-6 * voltage_corrected -0.00004;
  intensity = power / 0.0016;
  Serial.print(voltage_corrected, 3);
  Serial.print(",");
  Serial.print(intensity, 3);
  Serial.print(",");
  Serial.println(power, 3);
  //delay(100); GEÄNDERT
}

// ---------- Setup ----------

void setup() {
  Serial.begin(9600);
  pinMode(toggle_buttonPin, INPUT_PULLUP); //toggle button
  pinMode(offset_buttonPin, INPUT_PULLUP); //offset button
  lcd.begin(16, 2);

  print_start_message();

  ads1115.begin(0x48);
  ads1115.setGain(GAIN_TWO);
  ads1115.setDataRate(RATE_ADS1115_250SPS);

  toggle_last_state = digitalRead(toggle_buttonPin);
  offset_last_state = digitalRead(offset_buttonPin);
}

bool check_doubleclick(){
  now = millis();
  if( now- time < click_delay){
    time = 0;
    return true;
  }
  time = now;
  return false;
}

void update_buttons(){
  //Toggle Button
  int state_toggle = digitalRead(toggle_buttonPin);
  if (state_toggle == HIGH && toggle_last_state == LOW){
    if(check_doubleclick()){
      measurement = !measurement;
      clickPending = false;
      clickPendingTime = 0;
    }
    else{
      clickPending = true;
      clickPendingTime = millis();;
    }
    delay(50);
  }
  toggle_last_state = state_toggle;

  //Offset Button
  int state_offset = digitalRead(offset_buttonPin);
  if (state_offset == LOW && offset_last_state == HIGH){
  float sum = 0;
    for(int i=0; i<50; i++){
      sum += ads1115.readADC_SingleEnded(0) * 0.0625;
      delay(3);
    }
    offset = sum / 50;
    lcd.setCursor(0,1);
    lcd.print("Offset gesetzt! ");
    delay(500);
    lcd.clear();

  }
offset_last_state = state_offset;
}
// ---------- Loop ----------

void loop() {
  lcd.setCursor(0,0);
  
  update_buttons();

  if(clickPending && (millis() - clickPendingTime > click_delay)){
  toggle_ON = !toggle_ON;
  clickPending = false;
  }

  voltage_print();

  if(measurement == true){
    static unsigned long lastSerialTime = 0;
    if(millis() - lastSerialTime > 5000){  //sendet Daten alle 5000ms 
      read_data();
    lastSerialTime = millis();
    }
  }

  if (!toggle_ON){
    intensity_print();

  } else {
    power_print();
  
  }
}
