#include <Arduino.h>

const int IR_PIN = 11;
// استفاده از ظرفیت 32 بیتی برای پردازش اولیه تا هیچ سکوت طولانی‌ای از دست نرود
uint32_t pulses[600]; 

void setup() {
  Serial.begin(115200);
  pinMode(IR_PIN, INPUT);
  while(!Serial); 
  
  Serial.println("=== DUE Ultimate AC Sniffer ===");
  Serial.println("System Ready! Point your AC remote and press POWER...");
}

void loop() {
  int currentState = digitalRead(IR_PIN);
  
  if (currentState == LOW) { 
    unsigned long lastEdgeTime = micros();
    int pulseCount = 0;
    bool hasHugeGap = false;
    
    // زمان گوش دادن به 400 هزار میکروثانیه افزایش یافت تا پکیج‌های دوتایی کولر کامل ضبط شوند
    while(micros() - lastEdgeTime < 400000) { 
      int newState = digitalRead(IR_PIN);
      
      if (newState != currentState) {
        unsigned long delta = micros() - lastEdgeTime;
        
        // بررسی هوشمند برای احتمال سرریز داده‌ها
        if (delta > 65535) hasHugeGap = true;
        
        if (pulseCount < 600) {
          pulses[pulseCount] = delta;
          pulseCount++;
        }
        
        lastEdgeTime = micros();
        currentState = newState;
      }
    }
    
    // فیلتر کردن نویزها (کولر گازی همیشه بالای 50 پالس دارد)
    if (pulseCount > 50) {
      Serial.println("\n-----------------------------------------");
      Serial.print("-> [SUCCESS] AC Signal Captured!\n");
      Serial.print("Number of pulses: ");
      Serial.println(pulseCount);
      Serial.println();
      
      // اگر سکوت طولانی داشتیم، نوع آرایه را هوشمندانه تغییر می‌دهیم
      if (hasHugeGap) {
        Serial.println("uint32_t acRawCode[] = {");
      } else {
        Serial.println("uint16_t acRawCode[] = {");
      }
      
      Serial.print("  ");
      for(int i = 0; i < pulseCount; i++) {
         Serial.print(pulses[i]);
         if(i < pulseCount - 1) {
            Serial.print(", ");
            // هر 10 عدد یک خط جدید (برای اینکه کپی کردن راحت‌تر باشد)
            if ((i + 1) % 10 == 0) Serial.print("\n  "); 
         }
      }
      Serial.println("\n};");
      Serial.println("-----------------------------------------");
    }
    
    delay(2000); // تاخیر برای جلوگیری از کپچرهای تکراری و پشت سر هم
  }
}
