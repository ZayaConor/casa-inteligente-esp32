/*
  Casa inteligente com ESP32
  - Lê temperatura e umidade de um sensor DHT22
  - Liga e desliga um relé (ex.: lâmpada ou ventilador)
  - Mostra tudo numa página web acessível pelo Wi-Fi da casa
  - Modo automático: liga o relé quando a temperatura passa do limite

  Bibliotecas (Arduino IDE > Gerenciador de Bibliotecas):
  - "DHT sensor library" (Adafruit) e "Adafruit Unified Sensor"
  Placa: "ESP32 Dev Module" (pacote esp32 da Espressif)
*/

#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

// ---------- Configuração ----------
const char* WIFI_SSID  = "NOME_DA_SUA_REDE";
const char* WIFI_SENHA = "SENHA_DA_SUA_REDE";

const int PINO_DHT  = 4;   // dados do DHT22
const int PINO_RELE = 26;  // entrada IN do módulo relé
const bool RELE_ATIVO_EM_LOW = true;  // a maioria dos módulos relé liga com LOW

const unsigned long INTERVALO_LEITURA_MS = 5000;
// ----------------------------------

DHT dht(PINO_DHT, DHT22);
WebServer servidor(80);

float temperatura = NAN;
float umidade = NAN;
bool releLigado = false;
bool modoAutomatico = false;
float limiteTemperatura = 28.0;
unsigned long ultimaLeitura = 0;

void aplicarRele(bool ligar) {
  releLigado = ligar;
  bool nivel = RELE_ATIVO_EM_LOW ? !ligar : ligar;
  digitalWrite(PINO_RELE, nivel ? HIGH : LOW);
}

void lerSensor() {
  float t = dht.readTemperature();
  float u = dht.readHumidity();
  if (!isnan(t) && !isnan(u)) {
    temperatura = t;
    umidade = u;
  } else {
    Serial.println("Falha ao ler o DHT22");
  }
  if (modoAutomatico && !isnan(temperatura)) {
    // histerese de 1 grau para o relé não ficar ligando e desligando
    if (!releLigado && temperatura >= limiteTemperatura) aplicarRele(true);
    if (releLigado && temperatura <= limiteTemperatura - 1.0) aplicarRele(false);
  }
}

String textoNumero(float valor) {
  return isnan(valor) ? String("null") : String(valor, 1);
}

String jsonEstado() {
  String json = "{";
  json += "\"temperatura\":" + textoNumero(temperatura) + ",";
  json += "\"umidade\":" + textoNumero(umidade) + ",";
  json += "\"rele\":" + String(releLigado ? "true" : "false") + ",";
  json += "\"automatico\":" + String(modoAutomatico ? "true" : "false") + ",";
  json += "\"limite\":" + String(limiteTemperatura, 1);
  json += "}";
  return json;
}

const char PAGINA[] PROGMEM = R"HTML(
<!doctype html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Casa inteligente</title>
<style>
 body{font-family:sans-serif;max-width:420px;margin:24px auto;padding:0 16px}
 .card{border:1px solid #ccc;border-radius:10px;padding:16px;margin-bottom:12px}
 .valor{font-size:2em;font-weight:bold}
 button{padding:10px 16px;font-size:1em;margin-right:8px}
</style></head><body>
<h1>Casa inteligente</h1>
<div class="card">Temperatura<div class="valor" id="t">--</div></div>
<div class="card">Umidade<div class="valor" id="u">--</div></div>
<div class="card">Relé: <b id="r">--</b><br><br>
 <button onclick="enviar('/rele?estado=on')">Ligar</button>
 <button onclick="enviar('/rele?estado=off')">Desligar</button></div>
<div class="card">Modo automático: <b id="a">--</b> (liga acima de <span id="l">--</span> °C)<br><br>
 <button onclick="enviar('/auto?ativo=1')">Ativar</button>
 <button onclick="enviar('/auto?ativo=0')">Desativar</button></div>
<script>
async function atualizar(){
  const d = await (await fetch('/dados')).json();
  document.getElementById('t').textContent = d.temperatura === null ? '--' : d.temperatura + ' °C';
  document.getElementById('u').textContent = d.umidade === null ? '--' : d.umidade + ' %';
  document.getElementById('r').textContent = d.rele ? 'LIGADO' : 'DESLIGADO';
  document.getElementById('a').textContent = d.automatico ? 'ATIVO' : 'INATIVO';
  document.getElementById('l').textContent = d.limite;
}
async function enviar(url){ await fetch(url); atualizar(); }
atualizar(); setInterval(atualizar, 5000);
</script></body></html>
)HTML";

void rotaPagina() { servidor.send_P(200, "text/html; charset=utf-8", PAGINA); }

void rotaDados() { servidor.send(200, "application/json", jsonEstado()); }

void rotaRele() {
  String estado = servidor.arg("estado");
  if (estado == "on" || estado == "off") {
    modoAutomatico = false;  // comando manual desliga o modo automático
    aplicarRele(estado == "on");
    servidor.send(200, "application/json", jsonEstado());
  } else {
    servidor.send(400, "text/plain", "Use estado=on ou estado=off");
  }
}

void rotaAuto() {
  modoAutomatico = servidor.arg("ativo") == "1";
  if (servidor.hasArg("limite")) limiteTemperatura = servidor.arg("limite").toFloat();
  lerSensor();
  servidor.send(200, "application/json", jsonEstado());
}

void conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Conectado! Abra no navegador: http://");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  pinMode(PINO_RELE, OUTPUT);
  aplicarRele(false);
  dht.begin();
  conectarWiFi();

  servidor.on("/", rotaPagina);
  servidor.on("/dados", rotaDados);
  servidor.on("/rele", rotaRele);
  servidor.on("/auto", rotaAuto);
  servidor.begin();
  lerSensor();
}

void loop() {
  servidor.handleClient();
  if (WiFi.status() != WL_CONNECTED) conectarWiFi();
  if (millis() - ultimaLeitura >= INTERVALO_LEITURA_MS) {
    ultimaLeitura = millis();
    lerSensor();
  }
}
