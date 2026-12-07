#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <ArduinoJson.h>
#include <time.h

#define NOME_PORTAL "Tela de Projeção"
#define SENHA_PORTAL nullptr

const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint32_t TEMPO_PORTAL_SEG = 120;

#define BROKER
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32_telaProjecao"
#define BASE_TOPICO "tlProjecao/telemetria"
#define CERT_CA ""
#define CERT_DISPOSITIVO
#define CERT_CHAVE

const uint32_t INTERVALO_ENVIO_MS = 5000;

#define FUSO_HORARIO "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"
const time_t TS_MINIMO = 1767225600LL;

const char* TOPICO_PUB[] = {
  BASE_TOPICO "/telemetria",
  BASE_TOPICO "/resposta"
};

const char* TOPICO_SUB[] = {
  BASE_TOPICO "/comando"
};

ConfigTopicos topicos = { TOPICO_PUB, 2, TOPICO_SUB, 1};

const int PINO_BOTAO = 5;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;

void setup() {
  Serial.begin(115200);
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  iniciarConexao();
}

void loop() {
  
}

void iniciarConexao(){
  conectividade.definirPortalAutomatico(true, NOME_PORTAL, SENHA_PORTAL, QNT_FALHAS_ABRIR_PORTAL);
  conectividade.registrarCallbackPortalSalvo(aoSalvarPortal);
  conectividade.registrarCallbackWiFiConectado(aoConectarWiFi);
  conectividade.registrarCallbackWiFiDesconectado(aoDesconectarWiFi);
  conectividade.registrarCallbackMQTTConectado(aoConectarMQTT);
  conectividade.registrarCallbackMQTTDesconectado(aoDesconectarMQTT);
  conectividade.configurarStatus(BASE_TOPICO "/status");
  conectividade.registrarCallbackMensagem(aoReceberMensagemMQTT);

  ConfigAWS configuracaoAWS = {BROKER, PORTAL_BROKER, CLIENT_ID, CERT_CA, CERT_DISPOSITIVO, CERT_CHAVE};
  conectividade.beginAWS(WIFI_SALVO, configuracaoAWS, topicos);
}

void aoSalvarPortal(const String& ssid){
  Serial.printf("\n\r Rede selecionada: %s\n\r", ssid.c_str());
}

void aoConectarWiFi(){
  Serial.printf("Conectado a %s - IP %s \n\r", conectividade.ssidAtual().c_str(), WiFi.localIP().toString().c_str());
  configTzTime(FUSO_HORARIO, SERVIDOR_NTP_1, SERVIDOR_NTP_2);
}

void aoDesconectarWiFi(){
  Serial.printf("\n\r")
}