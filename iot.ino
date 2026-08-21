#include <SPI.h>
#include <Ethernet.h>
#include <SD.h>
#include <DHT.h>

// --- تنظیمات شبکه ---
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED }; 
IPAddress ip(192, 168, 1, 177);  
EthernetServer server(80); 

// --- تنظیمات سخت‌افزار ---
const int SD_CS_PIN = 4; 
const int IR_SEND_PIN = 3; 

const int DHT_PIN = 5; 
#define DHT_TYPE DHT22 
DHT dht(DHT_PIN, DHT_TYPE); 

const int RELAY1_PIN = 6; 
const int RELAY2_PIN = 7; 

// =========================================================
// آرایه‌های کولر گازی (4 حالت مجزا)
uint16_t acColdOnRawCode[] = {
  3140, 1536, 549, 1037, 548, 1033, 550, 214, 602, 241, 575, 216, 601, 1033, 550, 214, 603, 214, 601, 1034, 548, 1031, 551, 216, 599, 1033, 549, 217, 601, 214, 
  552
};

// ۲. خاموش شدن در حالت سرما
uint16_t acColdOffRawCode[] =  {
  3072, 1605, 543, 1039, 478, 1103, 540, 309, 509, 270, 
  539
};

// ۳. روشن شدن در حالت گرما (کد کپچر شده جدیدت را اینجا جایگزین کن)
uint16_t acHotOnRawCode[] = {
  3127, 1548, 538, 1048, 534, 1046, 537, 292, 525, 260, 
  536
 
};

// ۴. خاموش شدن در حالت گرما (کد کپچر شده جدیدت را اینجا جایگزین کن)
uint16_t acHotOffRawCode[] = {
  3119, 1553, 536, 1045, 537, 1047, 536, 289, 526, 288, 
  533
};

// =========================================================

void sendCustomIR(const uint16_t buf[], uint16_t len) {
  for (uint16_t i = 0; i < len; i++) { 
    if (i % 2 == 0) { 
      uint32_t numPulses = (buf[i] * 38) / 1000; 
      for (uint32_t p = 0; p < numPulses; p++) { 
        digitalWrite(IR_SEND_PIN, HIGH); 
        delayMicroseconds(11); 
        digitalWrite(IR_SEND_PIN, LOW); 
        delayMicroseconds(11); 
      }
    } else {
      digitalWrite(IR_SEND_PIN, LOW); 
      delayMicroseconds(buf[i]);
    }
  }
  digitalWrite(IR_SEND_PIN, LOW); 
}

void serveFile(EthernetClient &client, const char* filename, const char* contentType) {
  File dataFile = SD.open(filename); 
  if (dataFile) { 
    client.println("HTTP/1.1 200 OK");
    client.print("Content-Type: "); 
    client.println(contentType); 
    client.println("Connection: close"); 
    client.println(); 

    byte buffer[256]; 
    while (dataFile.available()) { 
      int bytesRead = dataFile.read(buffer, sizeof(buffer)); 
      client.write(buffer, bytesRead); 
    }
    dataFile.close(); 
  } else { 
    client.println("HTTP/1.1 404 Not Found"); 
    client.println("Connection: close"); 
    client.println(); 
  } 
}

void sendActionOK(EthernetClient &client) {
  client.println("HTTP/1.1 200 OK"); 
  client.println("Content-Type: text/plain"); 
  client.println("Connection: close"); 
  client.println(); 
  client.println("OK"); 
} 

void setup() {
  Serial.begin(115200); 
  while (!Serial); 

  pinMode(IR_SEND_PIN, OUTPUT); 
  digitalWrite(IR_SEND_PIN, LOW); 

  pinMode(RELAY1_PIN, OUTPUT);
  digitalWrite(RELAY1_PIN, HIGH); 
  pinMode(RELAY2_PIN, OUTPUT); 
  digitalWrite(RELAY2_PIN, HIGH); 

  dht.begin(); 
  Serial.println("=== Booting osi's home Hub ==="); 

  pinMode(10, OUTPUT); 
  digitalWrite(10, HIGH); 

  if (!SD.begin(SD_CS_PIN)) { 
    Serial.println("SD Card FAILED!"); 
    while (true); 
  } 

  Ethernet.init(10); 
  delay(500); 
  Ethernet.begin(mac, ip); 
  if (Ethernet.hardwareStatus() == EthernetNoHardware) { 
    Serial.println("Ethernet shield not found!"); 
    while (true); 
  }

  server.begin(); 
  Serial.print("System LIVE at: http://"); 
  Serial.println(Ethernet.localIP()); 
}

void loop() {
  EthernetClient client = server.available(); 
  if (client) { 
    String request = ""; 
    boolean currentLineIsBlank = true; 
    
    while (client.connected()) { 
      if (client.available()) { 
        char c = client.read(); 
        
        if (request.length() < 100) { 
          request += c; 
        } 
        
        if (c == '\n' && currentLineIsBlank) { 
          
          // --- دکمه‌های حالت سرما ---
          if (request.indexOf("GET /cold_on") >= 0) { 
            Serial.println("[ACTION] COLD Mode ON"); 
            sendCustomIR(acColdOnRawCode, sizeof(acColdOnRawCode) / sizeof(acColdOnRawCode[0])); 
            sendActionOK(client); 
          } 
          else if (request.indexOf("GET /cold_off") >= 0) {
            Serial.println("[ACTION] COLD Mode OFF");
            sendCustomIR(acColdOffRawCode, sizeof(acColdOffRawCode) / sizeof(acColdOffRawCode[0]));
            sendActionOK(client);
          }
          
          // --- دکمه‌های حالت گرما ---
          else if (request.indexOf("GET /hot_on") >= 0) { 
            Serial.println("[ACTION] HOT Mode ON"); 
            sendCustomIR(acHotOnRawCode, sizeof(acHotOnRawCode) / sizeof(acHotOnRawCode[0])); 
            sendActionOK(client); 
          } 
          else if (request.indexOf("GET /hot_off") >= 0) {
            Serial.println("[ACTION] HOT Mode OFF");
            sendCustomIR(acHotOffRawCode, sizeof(acHotOffRawCode) / sizeof(acHotOffRawCode[0]));
            sendActionOK(client);
          }

          // --- رله‌ها ---
          else if (request.indexOf("GET /r1_on") >= 0) { 
            digitalWrite(RELAY1_PIN, LOW); 
            sendActionOK(client); 
          }
          else if (request.indexOf("GET /r1_off") >= 0) { 
            digitalWrite(RELAY1_PIN, HIGH); 
            sendActionOK(client); 
          }
          else if (request.indexOf("GET /r2_on") >= 0) { 
            digitalWrite(RELAY2_PIN, LOW); 
            sendActionOK(client); 
          }
          else if (request.indexOf("GET /r2_off") >= 0) { 
            digitalWrite(RELAY2_PIN, HIGH); 
            sendActionOK(client); 
          }
          
          // --- سنسورها ---
          else if (request.indexOf("GET /api_sensors") >= 0) { 
            float h = dht.readHumidity(); 
            float t = dht.readTemperature(); 
            
            client.println("HTTP/1.1 200 OK"); 
            client.println("Content-Type: application/json"); 
            client.println("Connection: close"); 
            client.println(); 
            
            client.print("{\"t\":"); 
            if(isnan(t)) client.print(0); else client.print(t); 
            client.print(", \"h\":"); 
            if(isnan(h)) client.print(0); else client.print(h); 
            client.println("}"); 
          }
          
          // --- فایل‌های مموری ---
          else if (request.indexOf("GET /cd.gif") >= 0) { 
            serveFile(client, "cd.gif", "image/gif"); 
          } 
          else {
            serveFile(client, "index.htm", "text/html"); 
          } 
          
          break; 
        } 
        
        if (c == '\n') { 
          currentLineIsBlank = true; 
        } else if (c != '\r') { 
          currentLineIsBlank = false;
        } 
      }
    }
    delay(1);
    client.stop(); 
  }
}
