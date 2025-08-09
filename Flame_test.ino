/*
 * Flame Sensor Module Test
 * Tests infrared flame detection sensor
 * 
 * Connections:
 * Flame Sensor VCC -> 5V
 * Flame Sensor GND -> GND
 * Flame Sensor Digital Out -> Pin 12
 * Flame Sensor Analog Out -> Pin A8
 */

#define FLAME_SENSOR_DIGITAL 12
#define FLAME_SENSOR_ANALOG A8
#define LED_PIN 13
#define BUZZER_PIN 9

// Flame detection variables
bool flameDetectedDigital = false;
int flameIntensityAnalog = 0;
int flameThreshold = 300;          // Analog threshold for flame detection
bool lastFlameState = false;

// Statistics
int totalFlameDetections = 0;
int maxFlameIntensity = 0;
unsigned long totalFlameTime = 0;
unsigned long flameStartTime = 0;
unsigned long longestFlameDetection = 0;

// Alert system
bool alertActive = false;
unsigned long lastAlertTime = 0;
unsigned long alertInterval = 2000;   // Alert every 2 seconds during flame detection

void setup() {
  Serial.begin(9600);
  Serial.println("Flame Sensor Test Starting...");
  
  pinMode(FLAME_SENSOR_DIGITAL, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  
  Serial.println("=== Flame Detection Sensor Test ===");
  Serial.println("SAFETY WARNING: Use only controlled flame sources!");
  Serial.println("Do not use near flammable materials!");
  Serial.println();
  Serial.println("Test with a lighter or candle at various distances...");
  Serial.println();
  Serial.println("Digital | Analog | Intensity | Status      | Detections | Max | Duration");
  Serial.println("--------|--------|-----------|-------------|------------|-----|----------");
  
  delay(2000);
}

void loop() {
  // Read both digital and analog outputs
  flameDetectedDigital = !digitalRead(FLAME_SENSOR_DIGITAL); // Inverted logic (LOW = flame detected)
  flameIntensityAnalog = analogRead(FLAME_SENSOR_ANALOG);
  
  // Determine flame detection based on both sensors
  bool flamePresent = flameDetectedDigital || (flameIntensityAnalog > flameThreshold);
  
  // Handle flame detection events
  handleFlameDetection(flamePresent);
  
  // Update visual and audio alerts
  updateAlerts(flamePresent);
  
  // Display readings
  displayFlameData();
  
  // Update statistics
  updateStatistics(flamePresent);
  
  delay(200);  // Update every 200ms
}

// Function to handle flame detection logic
void handleFlameDetection(bool flamePresent) {
  // Flame started
  if (flamePresent && !lastFlameState) {
    totalFlameDetections++;
    flameStartTime = millis();
    alertActive = true;
    
    Serial.println("*** FLAME DETECTED! ***");
    
    // Immediate alert
    triggerFlameAlert();
  }
  
  // Flame ended
  if (!flamePresent && lastFlameState) {
    unsigned long flameDuration = millis() - flameStartTime;
    totalFlameTime += flameDuration;
    
    if (flameDuration > longestFlameDetection) {
      longestFlameDetection = flameDuration;
    }
    
    alertActive = false;
    Serial.print("Flame extinguished. Duration: ");
    Serial.print(flameDuration);
    Serial.println("ms");
    
    // Turn off alerts
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }
  
  lastFlameState = flamePresent;
}

// Function to update alerts during flame detection
void updateAlerts(bool flamePresent) {
  if (!flamePresent) {
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    return;
  }
  
  // Visual alert - LED intensity based on flame intensity
  int ledBrightness = map(flameIntensityAnalog, flameThreshold, 1023, 50, 255);
  ledBrightness = constrain(ledBrightness, 0, 255);
  
  // Fast blink for flame detection
  static unsigned long lastBlink = 0;
  if (millis() - lastBlink > 200) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    lastBlink = millis();
  }
  
  // Audio alert every few seconds
  if (millis() - lastAlertTime > alertInterval) {
    triggerFlameAlert();
    lastAlertTime = millis();
  }
}

// Function to trigger flame detection alert
void triggerFlameAlert() {
  // Determine alert urgency based on intensity
  if (flameIntensityAnalog > 800) {
    // High intensity - urgent alert
    for(int i = 0; i < 5; i++) {
      digitalWrite(BUZZER_PIN, HIGH);
      delay(100);
      digitalWrite(BUZZER_PIN, LOW);
      delay(50);
    }
  } else if (flameIntensityAnalog > 600) {
    // Medium intensity - moderate alert
    for(int i = 0; i < 3; i++) {
      digitalWrite(BUZZER_PIN, HIGH);
      delay(200);
      digitalWrite(BUZZER_PIN, LOW);
      delay(100);
    }
  } else {
    // Low intensity - gentle alert
    digitalWrite(BUZZER_PIN, HIGH);
    delay(300);
    digitalWrite(BUZZER_PIN, LOW);
  }
}

// Function to display flame sensor data
void displayFlameData() {
  static unsigned long lastDisplay = 0;
  
  if (millis() - lastDisplay >= 1000) {  // Update every second
    
    // Digital reading
    Serial.print("   ");
    Serial.print(flameDetectedDigital ? "YES" : "NO ");
    Serial.print("   | ");
    
    // Analog reading
    Serial.print("  ");
    if (flameIntensityAnalog < 100) Serial.print(" ");
    if (flameIntensityAnalog < 10) Serial.print(" ");
    Serial.print(flameIntensityAnalog);
    Serial.print("   | ");
    
    // Intensity level
    String intensity;
    if (flameIntensityAnalog < 200) {
      intensity = "NONE     ";
    } else if (flameIntensityAnalog < 400) {
      intensity = "VERY LOW ";
    } else if (flameIntensityAnalog < 600) {
      intensity = "LOW      ";
    } else if (flameIntensityAnalog < 800) {
      intensity = "MEDIUM   ";
    } else {
      intensity = "HIGH     ";
    }
    Serial.print(intensity);
    Serial.print(" | ");
    
    // Status
    String status;
    if (flameDetectedDigital || (flameIntensityAnalog > flameThreshold)) {
      status = "FLAME ALERT ";
    } else {
      status = "MONITORING  ";
    }
    Serial.print(status);
    Serial.print(" | ");
    
    // Statistics
    Serial.print("     ");
    if (totalFlameDetections < 10) Serial.print(" ");
    Serial.print(totalFlameDetections);
    Serial.print("   | ");
    
    Serial.print(maxFlameIntensity);
    if (maxFlameIntensity < 100) Serial.print(" ");
    if (maxFlameIntensity < 10) Serial.print(" ");
    Serial.print(" | ");
    
    // Current flame duration if active
    if (lastFlameState && flameStartTime > 0) {
      unsigned long currentDuration = millis() - flameStartTime;
      Serial.print(currentDuration / 1000.0, 1);
      Serial.println("s");
    } else {
      Serial.print(longestFlameDetection / 1000.0, 1);
      Serial.println("s (max)");
    }
    
    lastDisplay = millis();
  }
}

// Function to update flame detection statistics
void updateStatistics(bool flamePresent) {
  // Update maximum intensity
  if (flameIntensityAnalog > maxFlameIntensity) {
    maxFlameIntensity = flameIntensityAnalog;
  }
  
  // Display detailed statistics every 50 detections
  static int lastStatCount = 0;
  if (totalFlameDetections > 0 && totalFlameDetections % 10 == 0 && 
      totalFlameDetections != lastStatCount) {
    displayDetailedStatistics();
    lastStatCount = totalFlameDetections;
  }
}

// Function to display detailed statistics
void displayDetailedStatistics() {
  Serial.println();
  Serial.println("=== FLAME SENSOR STATISTICS ===");
  Serial.print("Total flame detections: ");
  Serial.println(totalFlameDetections);
  Serial.print("Maximum intensity recorded: ");
  Serial.println(maxFlameIntensity);
  Serial.print("Total flame detection time: ");
  Serial.print(totalFlameTime / 1000.0, 1);
  Serial.println(" seconds");
  
  if (totalFlameDetections > 0) {
    Serial.print("Average flame duration: ");
    Serial.print((totalFlameTime / totalFlameDetections) / 1000.0, 1);
    Serial.println(" seconds");
    Serial.print("Longest flame detection: ");
    Serial.print(longestFlameDetection / 1000.0, 1);
    Serial.println(" seconds");
  }
  
  Serial.print("Current threshold setting: ");
  Serial.println(flameThreshold);
  Serial.println("================================");
  Serial.println();
}