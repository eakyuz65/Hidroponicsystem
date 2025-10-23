#define TdsSensorPin 2        // TDS sensör çıkışı, ESP32-S3 GPIO2 (ADC1_CHANNEL_1)
#define VREF 3.3              // ESP32-S3 analog referans gerilimi (3.3V)
#define SCOUNT 100             // Örnekleme noktası sayısı

int analogBuffer[SCOUNT];     // ADC'den okunan analog değerleri saklar
int analogBufferTemp[SCOUNT];
int analogBufferIndex = 0;
int copyIndex = 0;

float averageVoltage = 0;
float tdsValue = 0;
float temperature = 16;       // Kompanzasyon için mevcut sıcaklık

// Medyan filtreleme algoritması
int getMedianNum(int bArray[], int iFilterLen) {
  int bTab[iFilterLen];
  for (byte i = 0; i < iFilterLen; i++) {
    bTab[i] = bArray[i];
  }
  int i, j, bTemp;
  for (j = 0; j < iFilterLen - 1; j++) {
    for (i = 0; i < iFilterLen - j - 1; i++) {
      if (bTab[i] > bTab[i + 1]) {
        bTemp = bTab[i];
        bTab[i] = bTab[i + 1];
        bTab[i + 1] = bTemp;
      }
    }
  }
  if ((iFilterLen & 1) > 0) {
    bTemp = bTab[(iFilterLen - 1) / 2];
  } else {
    bTemp = (bTab[iFilterLen / 2] + bTab[iFilterLen / 2 - 1]) / 2;
  }
  return bTemp;
}

void setup() {
  Serial.begin(115200);       // ESP32 için yüksek baud rate
  pinMode(TdsSensorPin, INPUT);
  analogReadResolution(12);   // ESP32-S3 için 12-bit ADC çözünürlüğü
}

void loop() {
  static unsigned long analogSampleTimepoint = millis();
  if (millis() - analogSampleTimepoint > 40U) { // Her 40ms'de bir ADC oku
    analogSampleTimepoint = millis();
    analogBuffer[analogBufferIndex] = analogRead(TdsSensorPin); // Analog değeri oku
    analogBufferIndex++;
    if (analogBufferIndex == SCOUNT) {
      analogBufferIndex = 0;
    }
  }

  static unsigned long printTimepoint = millis();
  if (millis() - printTimepoint > 800U) {
    printTimepoint = millis();
    for (copyIndex = 0; copyIndex < SCOUNT; copyIndex++) {
      analogBufferTemp[copyIndex] = analogBuffer[copyIndex];

      // Medyan filtreleme ile daha kararlı okuma, gerilim dönüşümü (12-bit ADC)
      averageVoltage = getMedianNum(analogBufferTemp, SCOUNT) * (float)VREF / 4096.0;

      // Sıcaklık kompanzasyon formülü: fFinalResult(25^C) = fFinalResult(current)/(1.0+0.02*(fTP-25.0))
      float compensationCoefficient = 1.0 + 0.02 * (temperature - 25.0);
      // Sıcaklık kompanzasyonu
      float compensationVoltage = averageVoltage / compensationCoefficient;

      // Gerilimden TDS değerine dönüşüm
      tdsValue = (133.42 * compensationVoltage * compensationVoltage * compensationVoltage 
                 - 255.86 * compensationVoltage * compensationVoltage 
                 + 857.39 * compensationVoltage) * 0.5;

      Serial.print("TDS Value:");
      Serial.print(tdsValue, 0);
      Serial.println(" ppm");
    }
  }
}