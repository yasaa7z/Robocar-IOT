#include <ESP8266WiFi.h>
#include <ESPAsyncWebServer.h>

// Pin definitions
#define EN_A  D0 
#define EN_B  D5
#define IN_1  D1
#define IN_2  D2
#define IN_3  D3
#define IN_4  D4

// WiFi credentials - ganti dengan WiFi Anda
const char* ssid = "IOT RoboCar";
const char* password = "12345678";

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

// HTML web page
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <title>Robocar Control</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    * {
      margin: 0;
      padding: 0;
      box-sizing: border-box;
    }
    
    body {
      font-family: Arial, sans-serif;
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      min-height: 100vh;
      display: flex;
      justify-content: center;
      align-items: center;
      padding: 20px;
    }
    
    .container {
      background: white;
      border-radius: 20px;
      padding: 30px;
      box-shadow: 0 20px 60px rgba(0,0,0,0.3);
      max-width: 400px;
      width: 100%;
    }
    
    h1 {
      text-align: center;
      color: #333;
      margin-bottom: 10px;
      font-size: 28px;
    }
    
    .subtitle {
      text-align: center;
      color: #666;
      margin-bottom: 30px;
      font-size: 14px;
    }
    
    .control-panel {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 15px;
      margin-bottom: 20px;
    }
    
    .btn {
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      border: none;
      color: white;
      padding: 20px;
      border-radius: 15px;
      font-size: 24px;
      cursor: pointer;
      transition: all 0.3s;
      box-shadow: 0 5px 15px rgba(102, 126, 234, 0.4);
      user-select: none;
      -webkit-user-select: none;
      touch-action: manipulation;
    }
    
    .btn:active {
      transform: scale(0.95);
      box-shadow: 0 2px 8px rgba(102, 126, 234, 0.4);
    }
    
    .btn:hover {
      box-shadow: 0 8px 20px rgba(102, 126, 234, 0.6);
    }
    
    .btn-stop {
      background: linear-gradient(135deg, #f093fb 0%, #f5576c 100%);
      box-shadow: 0 5px 15px rgba(245, 87, 108, 0.4);
      grid-column: 2;
      font-size: 20px;
    }
    
    .btn-stop:hover {
      box-shadow: 0 8px 20px rgba(245, 87, 108, 0.6);
    }
    
    .empty {
      grid-column: 1;
    }
    
    .btn-forward {
      grid-column: 2;
    }
    
    .btn-left {
      grid-column: 1;
      grid-row: 2;
    }
    
    .btn-backward {
      grid-column: 2;
      grid-row: 3;
    }
    
    .btn-right {
      grid-column: 3;
      grid-row: 2;
    }
    
    .status {
      text-align: center;
      padding: 15px;
      background: #f5f5f5;
      border-radius: 10px;
      margin-top: 20px;
    }
    
    .status-text {
      color: #333;
      font-weight: bold;
      font-size: 16px;
    }
    
    .connection-status {
      display: inline-block;
      width: 10px;
      height: 10px;
      border-radius: 50%;
      background: #4CAF50;
      margin-right: 8px;
      animation: pulse 2s infinite;
    }
    
    @keyframes pulse {
      0%, 100% { opacity: 1; }
      50% { opacity: 0.5; }
    }
  </style>
</head>
<body>
  <div class="container">
    <h1>Robocar Control</h1>
    <p class="subtitle">ESP8266 WiFi Controller</p>
    
    <div class="control-panel">
      <div class="empty"></div>
      <button class="btn btn-forward" 
              ontouchstart="sendCommand('forward')" 
              ontouchend="sendCommand('stop')"
              onmousedown="sendCommand('forward')" 
              onmouseup="sendCommand('stop')">
        /\
      </button>
      <div class="empty"></div>
      
      <button class="btn btn-left" 
              ontouchstart="sendCommand('left')" 
              ontouchend="sendCommand('stop')"
              onmousedown="sendCommand('left')" 
              onmouseup="sendCommand('stop')">
        <
      </button>
      <button class="btn btn-stop" onclick="sendCommand('stop')">
        STOP
      </button>
      <button class="btn btn-right" 
              ontouchstart="sendCommand('right')" 
              ontouchend="sendCommand('stop')"
              onmousedown="sendCommand('right')" 
              onmouseup="sendCommand('stop')">
        >
      </button>
      
      <div class="empty"></div>
      <button class="btn btn-backward" 
              ontouchstart="sendCommand('backward')" 
              ontouchend="sendCommand('stop')"
              onmousedown="sendCommand('backward')" 
              onmouseup="sendCommand('stop')">
        V
      </button>
      <div class="empty"></div>
    </div>
    
    <div class="status">
      <span class="connection-status"></span>
      <span class="status-text" id="status">Ready</span>
    </div>
  </div>

  <script>
    function sendCommand(command) {
      var xhr = new XMLHttpRequest();
      xhr.open("GET", "/" + command, true);
      xhr.onload = function() {
        if (xhr.status === 200) {
          updateStatus(command);
        }
      };
      xhr.send();
    }
    
    function updateStatus(command) {
      var statusText = document.getElementById('status');
      var statusMap = {
        'forward': 'Moving Forward ▲',
        'backward': 'Moving Backward ▼',
        'left': 'Turning Left ◄',
        'right': 'Turning Right ►',
        'stop': 'Stopped'
      };
      statusText.textContent = statusMap[command] || 'Ready';
    }
    
    // Prevent context menu on long press
    document.addEventListener('contextmenu', function(e) {
      e.preventDefault();
    });
  </script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  
  // Initialize motor pins
  pinMode(EN_A, OUTPUT);
  pinMode(EN_B, OUTPUT);
  pinMode(IN_1, OUTPUT);
  pinMode(IN_2, OUTPUT);
  pinMode(IN_3, OUTPUT);
  pinMode(IN_4, OUTPUT);
  
  // Set all pins to LOW initially
  digitalWrite(EN_A, LOW);
  digitalWrite(EN_B, LOW);
  digitalWrite(IN_1, LOW);
  digitalWrite(IN_2, LOW);
  digitalWrite(IN_3, LOW);
  digitalWrite(IN_4, LOW);

  // Buat akses poin
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);
  
  // Connect to WiFi
  // Serial.println();
  // Serial.print("Connecting to ");
  // Serial.println(ssid);
  
  // WiFi.begin(ssid, password);
  // while (WiFi.status() != WL_CONNECTED) {
  //   delay(500);
  //   Serial.print(".");
  // }
  
  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  
  // Route for root / web page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });
  
  // Route for forward
  server.on("/forward", HTTP_GET, [](AsyncWebServerRequest *request){
    maju();
    request->send(200, "text/plain", "Moving Forward");
  });
  
  // Route for backward
  server.on("/backward", HTTP_GET, [](AsyncWebServerRequest *request){
    mundur();
    request->send(200, "text/plain", "Moving Backward");
  });
  
  // Route for left
  server.on("/left", HTTP_GET, [](AsyncWebServerRequest *request){
    kiri();
    request->send(200, "text/plain", "Turning Left");
  });
  
  // Route for right
  server.on("/right", HTTP_GET, [](AsyncWebServerRequest *request){
    kanan();
    request->send(200, "text/plain", "Turning Right");
  });
  
  // Route for stop
  server.on("/stop", HTTP_GET, [](AsyncWebServerRequest *request){
    berhenti();
    request->send(200, "text/plain", "Stopped");
  });
  
  // Start server
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  // Nothing here - async server handles everything
}

// Motor control functions
void maju() {
  Serial.println("Maju");
  digitalWrite(EN_A, HIGH);
  digitalWrite(EN_B, HIGH);
  digitalWrite(IN_1, HIGH);
  digitalWrite(IN_2, LOW);
  digitalWrite(IN_3, HIGH);
  digitalWrite(IN_4, LOW);
}

void mundur() {
  Serial.println("Mundur");
  digitalWrite(EN_A, HIGH);
  digitalWrite(EN_B, HIGH);
  digitalWrite(IN_1, LOW);
  digitalWrite(IN_2, HIGH);
  digitalWrite(IN_3, LOW);
  digitalWrite(IN_4, HIGH);
}

void kiri() {
  Serial.println("Belok Kiri");
  digitalWrite(EN_A, HIGH);
  digitalWrite(EN_B, HIGH);
  digitalWrite(IN_1, LOW);
  digitalWrite(IN_2, HIGH);
  digitalWrite(IN_3, HIGH);
  digitalWrite(IN_4, LOW);
}

void kanan() {
  Serial.println("Belok Kanan");
  digitalWrite(EN_A, HIGH);
  digitalWrite(EN_B, HIGH);
  digitalWrite(IN_1, HIGH);
  digitalWrite(IN_2, LOW);
  digitalWrite(IN_3, LOW);
  digitalWrite(IN_4, HIGH);
}

void berhenti() {
  Serial.println("Berhenti");
  digitalWrite(EN_A, HIGH);
  digitalWrite(EN_B, HIGH);
  digitalWrite(IN_1, LOW);
  digitalWrite(IN_2, LOW);
  digitalWrite(IN_3, LOW);
  digitalWrite(IN_4, LOW);
}