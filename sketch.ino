#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"
#include <math.h>

// --- Mesmo circuito que ja funcionou no Wokwi ---
#define PIN_DHT 4
#define PIN_LED 18                 // LED representa o ventilador
#define TIPO_DHT DHT22

const float TEMP_LIGA = 30.0;
const float TEMP_DESLIGA = 28.0;
const unsigned long INTERVALO_LEITURA = 2000;
const unsigned long INTERVALO_WIFI = 15000;
const unsigned long INTERVALO_MQTT = 5000;

// --- Rede Wi-Fi do Wokwi ---
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_SENHA = "";
const int WIFI_CANAL = 6;

// --- Broker MQTT publico (somente para testes!) ---
const char* MQTT_HOST = "test.mosquitto.org";
const uint16_t MQTT_PORTA = 1883;

// Altere este prefixo se houver outro projeto usando os mesmos topicos.
#define BASE "mackenzie/ods3/joaovictor-2026-esp32"
const char* TOPICO_TEMPERATURA = BASE "/temperatura";
const char* TOPICO_UMIDADE      = BASE "/umidade";
const char* TOPICO_ESTADO      = BASE "/ventilador/estado";
const char* TOPICO_MODO        = BASE "/ventilador/modo";
const char* TOPICO_COMANDO     = BASE "/ventilador/comando";
const char* TOPICO_ONLINE      = BASE "/conexao";

DHT dht(PIN_DHT, TIPO_DHT);
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

bool ventiladorLigado = false;
bool modoAutomatico = true;
bool wifiAvisado = false;
float ultimaTemperatura = NAN;
unsigned long ultimaLeitura = 0;
unsigned long ultimaTentativaWifi = 0;
unsigned long ultimaTentativaMQTT = 0;

void publicarEstado() {
  if (!mqtt.connected()) return;
  mqtt.publish(TOPICO_ESTADO, ventiladorLigado ? "ligado" : "desligado", true);
  mqtt.publish(TOPICO_MODO, modoAutomatico ? "automatico" : "manual", true);
}

void definirVentilador(bool ligar) {
  if (ventiladorLigado != ligar) {
    ventiladorLigado = ligar;
    digitalWrite(PIN_LED, ligar ? HIGH : LOW);
    Serial.println(ligar ? "VENTILADOR: LIGADO" : "VENTILADOR: DESLIGADO");
  }
  publicarEstado();
}

void atualizarControleAutomatico(float temperatura) {
  if (!modoAutomatico) return;
  if (!ventiladorLigado && temperatura >= TEMP_LIGA) {
    definirVentilador(true);
  } else if (ventiladorLigado && temperatura <= TEMP_DESLIGA) {
    definirVentilador(false);
  }
}

// Mensagens recebidas pelo MQTT para controlar o LED remotamente.
void aoReceberMQTT(char* topico, byte* dados, unsigned int tamanho) {
  if (strcmp(topico, TOPICO_COMANDO) != 0) return;

  String comando;
  for (unsigned int i = 0; i < tamanho; ++i) comando += (char)dados[i];
  comando.trim();
  comando.toUpperCase();
  Serial.print("MQTT: comando recebido = ");
  Serial.println(comando);

  if (comando == "LIGAR" || comando == "ON") {
    modoAutomatico = false;
    definirVentilador(true);
  } else if (comando == "DESLIGAR" || comando == "OFF") {
    modoAutomatico = false;
    definirVentilador(false);
  } else if (comando == "AUTO") {
    modoAutomatico = true;
    if (!isnan(ultimaTemperatura)) atualizarControleAutomatico(ultimaTemperatura);
    publicarEstado();
  } else {
    Serial.println("MQTT: comando invalido; use LIGAR, DESLIGAR ou AUTO.");
  }
}

void conectarMQTT() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;

  // ID distinto para evitar conflito entre clientes no broker publico.
  String clienteId = "jva-esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX)
                   + "-" + String(millis(), HEX);
  Serial.print("MQTT: conectando a ");
  Serial.print(MQTT_HOST);
  Serial.print(":");
  Serial.println(MQTT_PORTA);

  // Last Will: informa 'offline' se o cliente desconectar inesperadamente.
  bool sucesso = mqtt.connect(clienteId.c_str(), TOPICO_ONLINE, 0, true, "offline");
  if (sucesso) {
    Serial.println("MQTT: CONECTADO!");
    mqtt.publish(TOPICO_ONLINE, "online", true);
    bool inscrito = mqtt.subscribe(TOPICO_COMANDO);
    Serial.println(inscrito ? "MQTT: comando inscrito" : "MQTT: falha ao inscrever comando");
    publicarEstado();
  } else {
    Serial.print("MQTT: FALHA, codigo = ");
    Serial.println(mqtt.state());
  }
}

void lerSensorEControlar() {
  float temperatura = dht.readTemperature();
  float umidade = dht.readHumidity();
  if (isnan(temperatura) || isnan(umidade)) {
    Serial.println("SENSOR: erro de leitura do DHT22");
    return;
  }

  ultimaTemperatura = temperatura;
  atualizarControleAutomatico(temperatura);
  Serial.printf("SENSOR: %.1f C | %.1f %%\n", temperatura, umidade);
  Serial.print("VENTILADOR: ");
  Serial.print(ventiladorLigado ? "LIGADO" : "DESLIGADO");
  Serial.println(modoAutomatico ? " (AUTO)" : " (MANUAL)");

  if (mqtt.connected()) {
    char valor[20];
    snprintf(valor, sizeof(valor), "%.1f", temperatura);
    bool okTemp = mqtt.publish(TOPICO_TEMPERATURA, valor);
    snprintf(valor, sizeof(valor), "%.1f", umidade);
    bool okUmidade = mqtt.publish(TOPICO_UMIDADE, valor);
    Serial.println((okTemp && okUmidade) ? "MQTT: temperatura e umidade publicadas"
                                          : "MQTT: falha ao publicar os dados");
  } else {
    Serial.println("MQTT: sem conexao; sensor e atuador continuam locais");
  }
  Serial.println("---");
}

void iniciarWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA, WIFI_CANAL);
  ultimaTentativaWifi = millis();
  Serial.println("WIFI: conectando ao Wokwi-GUEST...");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  dht.begin();
  delay(2000);  // estabilizacao do DHT22

  mqtt.setServer(MQTT_HOST, MQTT_PORTA);
  mqtt.setCallback(aoReceberMQTT);
  mqtt.setSocketTimeout(3);
  iniciarWifi();
  Serial.println("SISTEMA ODS3: sensor + ventilador + Wi-Fi + MQTT");
}

void loop() {
  unsigned long agora = millis();

  // Sensor e LED nao dependem de rede para funcionar.
  if (agora - ultimaLeitura >= INTERVALO_LEITURA) {
    ultimaLeitura = agora;
    lerSensorEControlar();
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiAvisado) {
      wifiAvisado = true;
      Serial.print("WIFI: CONECTADO, IP = ");
      Serial.println(WiFi.localIP());
    }
    if (mqtt.connected()) {
      mqtt.loop(); // recebe comandos e mantem a conexao MQTT
    } else if (agora - ultimaTentativaMQTT >= INTERVALO_MQTT) {
      ultimaTentativaMQTT = agora;
      conectarMQTT();
    }
  } else {
    if (wifiAvisado) {
      wifiAvisado = false;
      Serial.println("WIFI: conexao perdida");
    }
    if (agora - ultimaTentativaWifi >= INTERVALO_WIFI) {
      Serial.println("WIFI: tentando reconectar...");
      WiFi.disconnect();
      iniciarWifi();
    }
  }
}
