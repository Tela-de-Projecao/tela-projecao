#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <WiFiManager.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <time.h>
#include "TelaProjecaoRF.h"



#define NOME_PORTAL "Portal_Tela"
#define SENHA_PORTAL nullptr

const uint8_t QNTD_FALHAS_ABRIR_PORTAL = 3;
const uint32_t TEMPO_PORTAL_SEG = 120;



#define BROKER "d04325922nyruyu4fxm1l-ats.iot.us-east-1.amazonaws.com"
#define PORTA_BROKER 8883
#define CLIENT_ID "senai-grupopeach-tela-projecao"

#define BASE_TOPICO "senai134/tela"



#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/certificate.pem.crt"
#define CERT_CHAVE "/certs/private.pem.key"



#define FUSO_HORARIO "<-03>3"
#define SERVER_NTP_1 "pool.ntp.org"
#define SERVER_NTP_2 "time.google.com"

const time_t TS_MINIMO = 1767225600LL;

const uint32_t INTERVALO_ENVIO_MS = 5000;
const uint32_t INTERVALO_RECONEXAO_MS = 5000;



const char* TOPICO_PUB[] = {
    BASE_TOPICO "/telemetria",
    BASE_TOPICO "/resposta"
};

const char* TOPICO_SUB[] = {
    BASE_TOPICO "/comando"
};

const char* TOPICO_STATUS = BASE_TOPICO "/status";


WiFiManager wifiManager;
WiFiClientSecure clienteTLS;
PubSubClient mqttClient(clienteTLS);

bool certificadosCarregados = false;
bool wifiConectadoAnteriormente = false;
bool mqttConectadoAnteriormente = false;

bool portalAtivo = false;

uint8_t falhasWiFi = 0;

unsigned long inicioPortal = 0;
unsigned long ultimaTentativaWiFi = 0;
unsigned long ultimaTentativaMQTT = 0;


const uint8_t PINO_TX = 7;
const uint8_t PINO_RX = 6;
const uint8_t PINO_LED_VERDE = 15;
const uint8_t PINO_LED_VERMELHO = 16;
const uint8_t PINO_BOTAO = 0;
const uint8_t PINO_BOTAOA = 46;
const uint8_t PINO_BOTAOB = 10;
const uint8_t PINO_LCD_SDA = 8;
const uint8_t PINO_LCD_SCL = 9;

const uint8_t ENDERECO_DA_MINHA_TELA[
    TelaProjecaoRF::TAMANHO_ENDERECO
] = {
    0xCD, 0x4E, 0x0A, 0x01, 0x00
};

LiquidCrystal_I2C lcd(0x27, 16, 2);
TelaProjecaoRF telaRF(PINO_TX, PINO_RX);



enum EstadoTela {
    TELA_NO_TOPO,
    TELA_DESCENDO,
    TELA_EMBAIXO,
    TELA_SUBINDO,
    TELA_PARADA
};

EstadoTela estadoAtual = TELA_NO_TOPO;
EstadoTela proximoMovimento = TELA_DESCENDO;

const unsigned long ATRASO_DEBOUNCE_MS = 50;

unsigned long ultimoPisca = 0;
bool estadoPisca = false;

unsigned long inicioMovimento = 0;

const unsigned long TEMPO_CURSO_MS = 15000;

void iniciarConexao();
bool carregarCertificados();
void atualizarConectividade();
void conectarMQTT();

void aoSalvarPortal();
void aoConectarWifi();
void aoDesconectarWifi();
void aoConectarMQTT();
void aoDesconectarMQTT();

void callbackMQTT(
    char* topico,
    byte* payload,
    unsigned int tamanho
);

void aoReceberMensagemMQTT(
    const char* topico,
    const String& mensagem
);

void escreverLCD(
    const char* linha1,
    const char* linha2
);

void publicarMQTT(
    const char* comando,
    const char* estado
);

void enviarTelemetria();

time_t tempoAgora_posix();

const char* nomeEstado(EstadoTela estado);

bool botaoFoiPressionado(uint8_t indice, uint8_t pino);

void executarComandoRemoto(
    const String& comando
);

void atualizarLEDs();



void setup() {

    Serial.begin(115200);
    delay(500);

    pinMode(PINO_LED_VERDE, OUTPUT);
    pinMode(PINO_LED_VERMELHO, OUTPUT);
    pinMode(PINO_BOTAO, INPUT_PULLUP);
    pinMode(PINO_BOTAOA, INPUT_PULLUP);
    pinMode(PINO_BOTAOB, INPUT_PULLUP);

    Wire.begin(PINO_LCD_SDA, PINO_LCD_SCL);

    lcd.init();
    lcd.backlight();

    escreverLCD(
        "Iniciando",
        "Conectividade..."
    );

    telaRF.begin(&Serial);
    telaRF.setInverterSinal(true);

    iniciarConexao();
}



void loop() {

    atualizarConectividade();

    telaRF.update();

    static uint32_t ultimoEnvio_ms = 0;

    if (
        millis() - ultimoEnvio_ms >=
        INTERVALO_ENVIO_MS
    ) {

        ultimoEnvio_ms = millis();

        enviarTelemetria();
    }

    // Botoes independentes: A sobe, B desce e BOOT para.
    if (botaoFoiPressionado(0, PINO_BOTAOA)) {
        executarComandoRemoto("SUBIR");
    }

    if (botaoFoiPressionado(1, PINO_BOTAOB)) {
        executarComandoRemoto("DESCER");
    }

    if (botaoFoiPressionado(2, PINO_BOTAO)) {
        executarComandoRemoto("PARAR");
    }

    atualizarLEDs();
}


bool carregarCertificados() {

    if (!LittleFS.begin(false)) {

        Serial.println(
            "Erro ao montar LittleFS."
        );

        return false;
    }

    File ca = LittleFS.open(CERT_CA, "r");

    File certificado = LittleFS.open(
        CERT_DISPOSITIVO, "r"
    );

    File chave = LittleFS.open(
        CERT_CHAVE, "r"
    );

    if (!ca || !certificado || !chave) {

        Serial.println(
            "Erro ao abrir os certificados."
        );

        return false;
    }

    Serial.printf(
        "Amazon Root CA: %u bytes\n",
        (unsigned int)ca.size()
    );

    Serial.printf(
        "Certificado: %u bytes\n",
        (unsigned int)certificado.size()
    );

    Serial.printf(
        "Chave privada: %u bytes\n",
        (unsigned int)chave.size()
    );

    bool okCA = clienteTLS.loadCACert(
        ca,
        ca.size()
    );

    bool okCertificado = clienteTLS.loadCertificate(
        certificado,
        certificado.size()
    );

    bool okChave = clienteTLS.loadPrivateKey(
        chave,
        chave.size()
    );

    ca.close();
    certificado.close();
    chave.close();

    if (!okCA || !okCertificado || !okChave) {

        Serial.println(
            "Falha no carregamento TLS."
        );

        return false;
    }

    Serial.println(
        "Certificados carregados com sucesso!"
    );

    return true;
}



void iniciarConexao() {

    certificadosCarregados =
        carregarCertificados();

    // Configuracao MQTT

    mqttClient.setServer(
        BROKER,
        PORTA_BROKER
    );

    mqttClient.setCallback(callbackMQTT);

    mqttClient.setKeepAlive(60);

    mqttClient.setSocketTimeout(15);

    mqttClient.setBufferSize(1024);

    clienteTLS.setHandshakeTimeout(15);

    // Configuracao WiFi

    WiFi.mode(WIFI_STA);

    wifiManager.setConfigPortalBlocking(false);

    wifiManager.setConnectTimeout(10);

    wifiManager.setSaveConfigCallback(
        aoSalvarPortal
    );

    // Tenta conectar utilizando a rede salva.

    WiFi.begin();

    ultimaTentativaWiFi = millis();

    Serial.println(
        "Conectando a rede Wi-Fi salva..."
    );
}



void atualizarConectividade() {

    unsigned long agora = millis();

    wifiManager.process();

    bool wifiConectado =
        WiFi.status() == WL_CONNECTED;

    // Detecta conexao WiFi

    if (
        wifiConectado &&
        !wifiConectadoAnteriormente
    ) {

        wifiConectadoAnteriormente = true;

        falhasWiFi = 0;

        if (portalAtivo) {

            wifiManager.stopConfigPortal();

            portalAtivo = false;
        }

        aoConectarWifi();
    }

    // Detecta desconexao WiFi

    if (
        !wifiConectado &&
        wifiConectadoAnteriormente
    ) {

        wifiConectadoAnteriormente = false;

        clienteTLS.stop();

        aoDesconectarWifi();
    }

    // Reconexao WiFi

    if (!wifiConectado) {

        if (mqttConectadoAnteriormente) {

            mqttConectadoAnteriormente = false;

            aoDesconectarMQTT();
        }

        if (portalAtivo) {

            if (
                agora - inicioPortal >=
                TEMPO_PORTAL_SEG * 1000UL
            ) {

                wifiManager.stopConfigPortal();

                portalAtivo = false;

                falhasWiFi = 0;

                ultimaTentativaWiFi = agora;

                WiFi.begin();
            }

            return;
        }

        if (
            agora - ultimaTentativaWiFi >=
            INTERVALO_RECONEXAO_MS
        ) {

            ultimaTentativaWiFi = agora;

            falhasWiFi++;

            Serial.printf(
                "Tentativa Wi-Fi: %u\n",
                falhasWiFi
            );

            if (
                falhasWiFi >=
                QNTD_FALHAS_ABRIR_PORTAL
            ) {

                Serial.println(
                    "Abrindo portal Wi-Fi..."
                );

                escreverLCD(
                    "Portal Wi-Fi",
                    NOME_PORTAL
                );

                portalAtivo = true;
                inicioPortal = millis();

                wifiManager.startConfigPortal(
                    NOME_PORTAL,
                    SENHA_PORTAL
                );

            } else {

                WiFi.reconnect();
            }
        }

        return;
    }

    // Nao conecta sem certificados

    if (!certificadosCarregados) {
        return;
    }

    // Aguarda sincronizacao NTP

    if (time(nullptr) < TS_MINIMO) {

        static unsigned long ultimoAvisoNTP = 0;

        if (
            agora - ultimoAvisoNTP >= 5000
        ) {

            ultimoAvisoNTP = agora;

            Serial.println(
                "Aguardando sincronizacao NTP..."
            );
        }

        return;
    }

    // Mantem a conexao MQTT ativa

    if (mqttClient.connected()) {

        mqttClient.loop();
    }

    // Detecta desconexao MQTT

    if (
        !mqttClient.connected() &&
        mqttConectadoAnteriormente
    ) {

        mqttConectadoAnteriormente = false;

        aoDesconectarMQTT();
    }

    // Reconexao MQTT

    if (!mqttClient.connected()) {

        if (
            agora - ultimaTentativaMQTT >=
            INTERVALO_RECONEXAO_MS
        ) {

            ultimaTentativaMQTT = agora;

            conectarMQTT();
        }
    }
}



void conectarMQTT() {

    Serial.printf(
        "Conectando ao broker: %s:%d\n",
        BROKER,
        PORTA_BROKER
    );

    Serial.printf(
        "Client ID: %s\n",
        CLIENT_ID
    );

    Serial.printf(
        "Timestamp: %lld\n",
        (long long)time(nullptr)
    );

   

    bool conectado = mqttClient.connect(
        CLIENT_ID,
        TOPICO_STATUS,
        1,
        false,
        "OFFLINE"
    );

    if (conectado) {

        mqttConectadoAnteriormente = true;

        aoConectarMQTT();

    } else {

        Serial.printf(
            "Falha MQTT. Codigo: %d\n",
            mqttClient.state()
        );

        char erroTLS[256] = {};

        int codigoTLS = clienteTLS.lastError(
            erroTLS,
            sizeof(erroTLS)
        );

        if (codigoTLS != 0) {

            Serial.printf(
                "Erro TLS: %d - %s\n",
                codigoTLS,
                erroTLS
            );
        }

        clienteTLS.stop();
    }
}



void aoSalvarPortal() {

    Serial.println(
        "Configuracao Wi-Fi salva."
    );
}

void aoConectarWifi() {

    Serial.printf(
        "Wi-Fi conectado: %s - IP: %s\n",
        WiFi.SSID().c_str(),
        WiFi.localIP().toString().c_str()
    );

    configTzTime(
        FUSO_HORARIO,
        SERVER_NTP_1,
        SERVER_NTP_2
    );

    escreverLCD(
        "Wi-Fi conectado",
        "Sincronizando..."
    );
}

void aoDesconectarWifi() {

    Serial.println(
        "Wi-Fi desconectado. Tentando reconectar."
    );

    escreverLCD(
        "Wi-Fi desconect.",
        "Reconectando..."
    );
}

void aoConectarMQTT() {

    Serial.printf(
        "Conectado ao broker: %s:%d como %s\n",
        BROKER,
        PORTA_BROKER,
        CLIENT_ID
    );

    bool inscrito = mqttClient.subscribe(
        TOPICO_SUB[0],
        1
    );

    Serial.printf(
        "Inscricao enviada: %s - %s\n",
        TOPICO_SUB[0],
        inscrito ? "OK" : "FALHA"
    );

    mqttClient.publish(
        TOPICO_STATUS,
        "ONLINE",
        false
    );

    escreverLCD(
        "AWS conectada!",
        "Sistema pronto!"
    );
}

void aoDesconectarMQTT() {

    Serial.printf(
        "MQTT desconectado. Estado: %d\n",
        mqttClient.state()
    );

    escreverLCD(
        "MQTT desconect.",
        "Reconectando..."
    );
}



void callbackMQTT(
    char* topico,
    byte* payload,
    unsigned int tamanho
) {

    String mensagem;

    mensagem.reserve(tamanho);

    for (
        unsigned int i = 0;
        i < tamanho;
        i++
    ) {

        mensagem += (char)payload[i];
    }

    aoReceberMensagemMQTT(
        topico,
        mensagem
    );
}


void escreverLCD(
    const char* linha1,
    const char* linha2
) {

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print(linha1);

    lcd.setCursor(0, 1);
    lcd.print(linha2);
}



time_t tempoAgora_posix() {

    time_t agora = time(nullptr);

    if (agora < TS_MINIMO) {
        return 0;
    }

    return agora;
}



const char* nomeEstado(EstadoTela estado) {

    switch (estado) {

        case TELA_NO_TOPO:
            return "NO_TOPO";

        case TELA_DESCENDO:
            return "DESCENDO";

        case TELA_EMBAIXO:
            return "EMBAIXO";

        case TELA_SUBINDO:
            return "SUBINDO";

        case TELA_PARADA:
            return "PARADA";

        default:
            return "DESCONHECIDO";
    }
}



void publicarMQTT(
    const char* comando,
    const char* estado
) {

    JsonDocument doc;

    doc["dispositivo"] = CLIENT_ID;
    doc["comando"] = comando;
    doc["estado"] = estado;

    doc["timestamp"] =
        (uint32_t)tempoAgora_posix();

    String mensagem;

    serializeJson(doc, mensagem);

    bool enviou = false;

    if (mqttClient.connected()) {

        enviou = mqttClient.publish(
            TOPICO_PUB[1],
            mensagem.c_str()
        );
    }

    Serial.printf(
        "Resposta %s: %s\n",
        enviou ? "enviada" : "nao enviada",
        mensagem.c_str()
    );
}



void enviarTelemetria() {

    if (!mqttClient.connected()) {
        return;
    }

    static uint16_t sequencia = 0;

    JsonDocument doc;

    doc["dispositivo"] = CLIENT_ID;
    doc["seq"] = sequencia++;
    doc["estado"] = nomeEstado(estadoAtual);
    doc["rssi"] = WiFi.RSSI();

    doc["timestamp"] =
        (uint32_t)tempoAgora_posix();

    String mensagem;

    serializeJson(doc, mensagem);

    bool enviou = mqttClient.publish(
        TOPICO_PUB[0],
        mensagem.c_str()
    );

    Serial.printf(
        "Telemetria %s: %s\n",
        enviou ? "enviada" : "nao enviada",
        mensagem.c_str()
    );
}


void aoReceberMensagemMQTT(
    const char* topico,
    const String& mensagem
) {

    Serial.printf(
        "Recebido em %s: %s\n",
        topico,
        mensagem.c_str()
    );

    if (strcmp(topico, TOPICO_SUB[0]) != 0) {
        return;
    }

    JsonDocument doc;

    DeserializationError erro =
        deserializeJson(doc, mensagem);

    if (erro) {

        Serial.println(
            "Erro ao interpretar JSON recebido."
        );

        return;
    }

    const char* comando =
        doc["comando"] | "";

    if (strlen(comando) == 0) {

        Serial.println(
            "Comando nao informado."
        );

        return;
    }

    executarComandoRemoto(
        String(comando)
    );
}



void executarComandoRemoto(
    const String& comando
) {

// Intertravamento: bloqueia a inversao durante o movimento.
// O comando PARAR permanece disponivel.


if ((comando == "SUBIR" && estadoAtual == TELA_DESCENDO) ||
    (comando == "DESCER" && estadoAtual == TELA_SUBINDO)) {


    Serial.println("Comando bloqueado: pare a tela antes de inverter o sentido.");
    return;
}


    if (comando == "DESCER") {

        if (
            estadoAtual == TELA_DESCENDO ||
            estadoAtual == TELA_EMBAIXO
        ) {
            return;
        }

        escreverLCD(
            "Tela de Projecao",
            "Descendo tela..."
        );

        telaRF.enviarBaixo(
            ENDERECO_DA_MINHA_TELA
        );

        estadoAtual = TELA_DESCENDO;
        proximoMovimento = TELA_SUBINDO;

        inicioMovimento = millis();

        publicarMQTT(
            "DESCER",
            "DESCENDO"
        );
    }

    else if (comando == "SUBIR") {

        if (
            estadoAtual == TELA_SUBINDO ||
            estadoAtual == TELA_NO_TOPO
        ) {
            return;
        }

        escreverLCD(
            "Tela de Projecao",
            "Subindo tela..."
        );

        telaRF.enviarCima(
            ENDERECO_DA_MINHA_TELA
        );

        estadoAtual = TELA_SUBINDO;
        proximoMovimento = TELA_DESCENDO;

        inicioMovimento = millis();

        publicarMQTT(
            "SUBIR",
            "SUBINDO"
        );
    }

    else if (comando == "PARAR") {

        escreverLCD(
            "Tela de Projecao",
            "Tela parada"
        );

        telaRF.enviarParar(
            ENDERECO_DA_MINHA_TELA
        );

        estadoAtual = TELA_PARADA;

        publicarMQTT(
            "PARAR",
            "PARADA"
        );
    }

    else {

        Serial.println(
            "Comando MQTT desconhecido."
        );
    }
}



bool botaoFoiPressionado(uint8_t indice, uint8_t pino) {
    static bool ultimaLeitura[3] = {HIGH, HIGH, HIGH};
    static bool estadoEstavel[3] = {HIGH, HIGH, HIGH};
    static unsigned long ultimoDebounce[3] = {0, 0, 0};

    bool leitura = digitalRead(pino);

    if (leitura != ultimaLeitura[indice]) {
        ultimoDebounce[indice] = millis();
        ultimaLeitura[indice] = leitura;
    }

    if (millis() - ultimoDebounce[indice] > ATRASO_DEBOUNCE_MS) {
        if (leitura != estadoEstavel[indice]) {
            estadoEstavel[indice] = leitura;

            // Dispara somente uma vez, no momento em que o botao e pressionado.
            if (estadoEstavel[indice] == LOW) {
                return true;
            }
        }
    }

    return false;
}


void atualizarLEDs() {

    unsigned long agora = millis();

    if (agora - ultimoPisca >= 300) {

        ultimoPisca = agora;

        estadoPisca = !estadoPisca;
    }

    if (
        estadoAtual == TELA_DESCENDO &&
        agora - inicioMovimento >= TEMPO_CURSO_MS
    ) {

        escreverLCD(
            "Tela de Projecao",
            "Fim da descida"
        );

        telaRF.enviarParar(
            ENDERECO_DA_MINHA_TELA
        );

        estadoAtual = TELA_EMBAIXO;
        proximoMovimento = TELA_SUBINDO;

        publicarMQTT(
            "PARAR",
            "EMBAIXO"
        );
    }

    else if (
        estadoAtual == TELA_SUBINDO &&
        agora - inicioMovimento >= TEMPO_CURSO_MS
    ) {

        escreverLCD(
            "Tela de Projecao",
            "Fim da subida"
        );

        telaRF.enviarParar(
            ENDERECO_DA_MINHA_TELA
        );

        estadoAtual = TELA_NO_TOPO;
        proximoMovimento = TELA_DESCENDO;

        publicarMQTT(
            "PARAR",
            "NO_TOPO"
        );
    }

    switch (estadoAtual) {

        case TELA_SUBINDO:

            digitalWrite(
                PINO_LED_VERMELHO,
                estadoPisca
            );

            digitalWrite(
                PINO_LED_VERDE,
                LOW
            );

            break;

        case TELA_DESCENDO:

            digitalWrite(
                PINO_LED_VERMELHO,
                LOW
            );

            digitalWrite(
                PINO_LED_VERDE,
                estadoPisca
            );

            break;

        case TELA_PARADA:

            digitalWrite(
                PINO_LED_VERMELHO,
                LOW
            );

            digitalWrite(
                PINO_LED_VERDE,
                LOW
            );

            break;

        case TELA_NO_TOPO:

            digitalWrite(
                PINO_LED_VERMELHO,
                HIGH
            );

            digitalWrite(
                PINO_LED_VERDE,
                LOW
            );

            break;

        case TELA_EMBAIXO:

            digitalWrite(
                PINO_LED_VERMELHO,
                LOW
            );

            digitalWrite(
                PINO_LED_VERDE,
                HIGH
            );

            break;
    }
}