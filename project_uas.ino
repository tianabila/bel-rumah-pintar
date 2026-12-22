#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "Tiana";
const char* password = "GANTI_PASSWORD";

#define TOUCH_PIN 4
#define BUZZER_PIN 25
#define NYALA LOW
#define MATI  HIGH

WebServer server(80);

unsigned long jumlahTamu = 0;
int batas = 0;
bool sebelumnya = false;

const char HALAMAN[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Bel Rumah Pintar</title>
  <style>
    body { font-family: Arial; background: #f2f4f8; text-align: center; padding: 30px; }
    .box { background: white; padding: 30px; border-radius: 15px; max-width: 400px; margin: auto; }
    #status { font-size: 25px; font-weight: bold; color: #2e7d32; }
  </style>
</head>
<body>
  <div class="box">
    <h1>BEL RUMAH PINTAR</h1>
    <div id="status">Menunggu tamu...</div>
    <p>Total bel ditekan: <b id="jumlah">0</b></p>
<button onclick="fetch('/reset')">Reset</button>
  </div>
  <script>
    let terakhir = null, timer;
    const s = document.getElementById('status');

    async function cek() {
      try {
        const res = await fetch('/status', { cache: 'no-store' });
        const n = Number(await res.text());
        document.getElementById('jumlah').textContent = n;
        if (terakhir !== null && n > terakhir) {
          s.textContent = 'Ada tamu!';
          s.style.color = '#e53935';
          clearTimeout(timer);
          timer = setTimeout(() => {
            s.textContent = 'Menunggu tamu...';
            s.style.color = '#2e7d32';
          }, 5000);
        }
        terakhir = n;
      } catch (e) {}
      setTimeout(cek, 1000);
    }
    cek();
  </script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, MATI);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.print("\nAlamat IP: ");
  Serial.println(WiFi.localIP());

  // Kalibrasi: jangan sentuh kabelnya dulu
  long total = 0;
  for (int i = 0; i < 20; i++) {
    total += touchRead(TOUCH_PIN);
    delay(50);
  }
  batas = (total / 20) * 0.7;

  server.on("/", []() { server.send_P(200, "text/html", HALAMAN); });
  server.on("/status", []() { server.send(200, "text/plain", String(jumlahTamu)); });
  server.on("/reset", []() { jumlahTamu = 0; server.send(200, "text/plain", "OK"); });
  server.begin();
  Serial.println("Bel siap!");
}

void loop() {
  server.handleClient();

  bool disentuh = touchRead(TOUCH_PIN) < batas;

  if (disentuh && !sebelumnya) {
    jumlahTamu++;
    Serial.println("Ada tamu!");
    digitalWrite(BUZZER_PIN, NYALA);
    delay(400);
    digitalWrite(BUZZER_PIN, MATI);
    delay(100);
    digitalWrite(BUZZER_PIN, NYALA);
    delay(150);
    digitalWrite(BUZZER_PIN, MATI);
  }
  sebelumnya = disentuh;
  delay(50);
}
