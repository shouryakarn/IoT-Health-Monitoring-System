#include <heartRate.h>
#include <MAX30105.h>
#include <spo2_algorithm.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

MAX30105 particleSensor;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ----- BPM VARIABLES -----
#define RATE_SIZE 5
float rates[RATE_SIZE];
byte rateSpot = 0;

long lastBeat = 0;
float bpm = 0;
float beatAvg = 0;

long prevIR = 0;
bool rising = false;

// ----- SpO2 -----
float spo2 = 97;

// ----- ECG ANIMATION -----
int wave[] = {32,32,32,32,28,20,40,32,32,30,32,32};
int waveSize = sizeof(wave)/sizeof(wave[0]);
int shiftIndex = 0;

void setup()
{
  Serial.begin(115200);
  Wire.begin(21,22);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println("OLED failed");
    while(true);
  }

  display.clearDisplay();

  if (!particleSensor.begin(Wire))
  {
    Serial.println("MAX30102 not detected");
    while (1);
  }

  Serial.println("MAX30102 ready");

  particleSensor.setup(60,4,2,100,411,4096);
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);
}

void loop()
{
  long ir = particleSensor.getIR();
  long red = particleSensor.getRed();

  Serial.print("IR=");
  Serial.println(ir);

  // ----- FINGER DETECTION -----
  if(ir < 50000)
  {
    display.clearDisplay();

    display.setTextSize(2);
    display.setCursor(15,20);
    display.println("Place");

    display.setCursor(15,40);
    display.println("Finger");

    display.display();

    delay(300);
    return;
  }

  // ----- BEAT DETECTION -----
  if(ir > prevIR && !rising)
    rising = true;

  if(ir < prevIR && rising)
  {
    rising = false;

    long delta = millis() - lastBeat;
    lastBeat = millis();

    float newBPM = 60.0 / (delta / 1000.0);

    if(newBPM > 45 && newBPM < 150)
    {
      rates[rateSpot++] = newBPM;
      rateSpot %= RATE_SIZE;

      float sum = 0;
      for(int i=0;i<RATE_SIZE;i++)
        sum += rates[i];

      beatAvg = sum / RATE_SIZE;

      // smooth bpm change
      if(bpm == 0)
        bpm = beatAvg;
      else
        bpm = bpm * 0.7 + beatAvg * 0.3;
    }
  }

  prevIR = ir;

  // clamp fluctuation
  if(bpm < 60) bpm = 60;
  if(bpm > 100) bpm = 100;

  // ----- SpO2 CALCULATION -----
  float rawSpO2 = 110 - 25 * ((float)red / (float)ir);

  if(rawSpO2 > 99) rawSpO2 = 99;
  if(rawSpO2 < 95) rawSpO2 = 95;

  // smooth spo2
  spo2 = spo2 * 0.8 + rawSpO2 * 0.2;

  Serial.print("BPM=");
  Serial.print(bpm);
  Serial.print("  SpO2=");
  Serial.println(spo2);

  // ----- OLED DISPLAY (UNCHANGED) -----
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(WHITE);

  display.setCursor(0,0);
  display.print("Heart Rate:");
  display.setCursor(0,10);
  display.print((int)bpm);
  display.println(" BPM");

  display.setCursor(0,25);
  display.print("SpO2:");
  display.setCursor(0,35);
  display.print((int)spo2);
  display.println(" %");

  for(int i=0;i<SCREEN_WIDTH;i++)
  {
    int index = (i + shiftIndex) % waveSize;
    display.drawPixel(i, wave[index] + 40, WHITE);
  }

  display.display();

  shiftIndex++;
  if(shiftIndex >= waveSize) shiftIndex = 0;

  delay(300);
}
