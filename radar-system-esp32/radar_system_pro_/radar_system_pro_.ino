#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Servo.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define TRIG_PIN 23
#define ECHO_PIN 18
#define BUZZER_PIN 21
#define SERVO_PIN 13

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

Servo servo;

const char* ssid = "3M_2Ghz";
const char* password = "SENHA_REMOVIDA";

WebServer server(80);
String scanData = "";

#define MAX_POINTS 50
struct RadarPoint {
  int angle;
  float distance;
};
RadarPoint points[MAX_POINTS];
int pointIndex = 0;

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  servo.attach(SERVO_PIN);

  Wire.begin(19, 22); // SDA, SCL
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Erro ao iniciar OLED");
    while (true);
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Radar Rotativo");
  display.display();
  delay(1000);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado: " + WiFi.localIP().toString());

  server.on("/", []() {
    String html = R"rawliteral(
    <html>
    <head>
      <title>Radar Rotativo</title>
      <style>
        body { background:#111; color:white; font-family:sans-serif; text-align:center; }
        canvas { background:#000; display:block; margin:auto; }
      </style>
    </head>
    <body>
      <h2>Radar Rotativo com Varredura</h2>
      <canvas id="radar" width="400" height="400"></canvas>
      <div id="info">
        <p>Última leitura: <span id="dist">--</span> cm @ <span id="ang">--</span>°</p>
      </div>
      <script>
        const canvas = document.getElementById('radar');
        const ctx = canvas.getContext('2d');
        const centerX = canvas.width / 2;
        const centerY = canvas.height / 2;
        const maxRadius = centerX;
        const maxDistance = 200;

        function drawRadar(points) {
          ctx.clearRect(0, 0, canvas.width, canvas.height);
          ctx.fillStyle = '#111';
          ctx.fillRect(0, 0, canvas.width, canvas.height);

          // Grade concêntrica
          ctx.strokeStyle = 'lime';
          for (let r = 40; r <= maxRadius; r += 40) {
            ctx.beginPath();
            ctx.arc(centerX, centerY, r, 0, 2 * Math.PI);
            ctx.stroke();
          }

          // Grade radial
          for (let angle = 0; angle < 360; angle += 22.5) {
            let rad = angle * Math.PI / 180;
            let x = centerX + maxRadius * Math.cos(rad);
            let y = centerY + maxRadius * Math.sin(rad);
            ctx.beginPath();
            ctx.moveTo(centerX, centerY);
            ctx.lineTo(x, y);
            ctx.stroke();
          }

          // Pontos
          points.forEach(p => {
            let r = (p.distance / maxDistance) * maxRadius;
            let rad = p.angle * Math.PI / 180;
            let x = centerX + r * Math.cos(rad);
            let y = centerY + r * Math.sin(rad);
            ctx.fillStyle = 'lime';
            ctx.beginPath();
            ctx.arc(x, y, 4, 0, 2 * Math.PI);
            ctx.fill();
          });

          if (points.length > 0) {
            const last = points[points.length - 1];
            document.getElementById('dist').innerText = last.distance.toFixed(1);
            document.getElementById('ang').innerText = last.angle;
          }
        }

        async function fetchData() {
          const res = await fetch('/data');
          const json = await res.json();
          drawRadar(json);
        }

        setInterval(fetchData, 1000);
      </script>
    </body>
    </html>
    )rawliteral";
    server.send(200, "text/html", html);
  });

  server.on("/data", []() {
    String json = "[";
    for (int i = 0; i < pointIndex; i++) {
      json += "{\"angle\":" + String(points[i].angle) + ",\"distance\":" + String(points[i].distance) + "}";
      if (i < pointIndex - 1) json += ",";
    }
    json += "]";
    server.send(200, "application/json", json);
  });

  server.begin();
}

float medirDistancia() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duracao = pulseIn(ECHO_PIN, HIGH, 30000);
  float distancia = (duracao * 0.0343 / 2) + 2.0;
  if (distancia < 0) distancia = 0;
  return distancia;
}

void loop() {
  for (int angulo = 0; angulo <= 180; angulo += 5) {
    servo.write(angulo);
    delay(200);
    float distancia = medirDistancia();
    Serial.printf("Angulo: %d°, Distância: %.1f cm\n", angulo, distancia);

    // Buzzer passivo com tom crescente
    if (distancia > 0 && distancia < 100) {
      int frequencia = map(distancia, 100, 1, 200, 2000);
      tone(BUZZER_PIN, frequencia);
    } else {
      noTone(BUZZER_PIN);
    }

    points[pointIndex].angle = angulo;
    points[pointIndex].distance = distancia;
    pointIndex = (pointIndex + 1) % MAX_POINTS;

    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print("Ang:");
    display.print(angulo);
    display.print(" Dist:");
    display.print(distancia, 1);
    display.println(" cm");
    display.display();

    server.handleClient();
  }
}