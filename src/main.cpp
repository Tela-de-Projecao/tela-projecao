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
const uint8_t PINO_BOTAOMODO = 11;
const uint8_t PINO_LCD_SDA = 8;
const uint8_t PINO_LCD_SCL = 9;

const uint8_t ENDERECO_DA_TELA_UM[
    TelaProjecaoRF::TAMANHO_ENDERECO
] =
{
    0xCD, 0x4B, 0xF6, 0x01, 0x00
};

const uint8_t ENDERECO_DA_TELA_DOIS[
    TelaProjecaoRF::TAMANHO_ENDERECO
] = {
    0xCD, 0x4E, 0x0A, 0x01, 0x00
};

//* ENDEREÇOS DAS TELAS 
//* TELA 1 - 0xCD, 0x4B, 0xF6, 0x01, 0x00
//* TELA 2 - 0xCD, 0x4E, 0x0A, 0x01, 0x00
//? É possível escolher controlar apenas uma das telas comentando o trecho em que a tela não usada aparece

LiquidCrystal_I2C lcd(0x27, 16, 2);
TelaProjecaoRF telaRF(PINO_TX, PINO_RX);



enum EstadoTela {
    TELA_NO_TOPO,
    TELA_DESCENDO,
    TELA_EMBAIXO,
    TELA_SUBINDO,
    TELA_PARADA
};

// Cada tela possui estado e temporizador proprios.
EstadoTela estadoTela[2] = { TELA_NO_TOPO, TELA_NO_TOPO };
unsigned long inicioMovimentoTela[2] = { 0, 0 };

enum ModoOperacao { MODO_CONJUNTO = 0, MODO_TELA1 = 1, MODO_TELA2 = 2 };
ModoOperacao modoAtual = MODO_CONJUNTO;

const unsigned long ATRASO_DEBOUNCE_MS = 50;

unsigned long ultimoPisca = 0;
bool estadoPisca = false;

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
const char* nomeModo(ModoOperacao modo);
void atualizarLCDModo(const char* status = "Sistema pronto");
void definirModo(ModoOperacao novoModo);
void alterarModo();
void enviarComandoParaTela(uint8_t indice, const char* comando);
bool telaSelecionada(uint8_t indice);
void atualizarEstadoResumo();



void setup() {

    Serial.begin(115200);
    delay(500);

    pinMode(PINO_LED_VERDE, OUTPUT);
    pinMode(PINO_LED_VERMELHO, OUTPUT);
    pinMode(PINO_BOTAO, INPUT_PULLUP);
    pinMode(PINO_BOTAOA, INPUT_PULLUP);
    pinMode(PINO_BOTAOB, INPUT_PULLUP);
    pinMode(PINO_BOTAOMODO, INPUT_PULLUP);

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

    if (botaoFoiPressionado(3, PINO_BOTAOMODO)) {
        alterarModo();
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
    // A primeira linha fica reservada para mostrar sempre o modo ativo.
    (void)linha1;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("MODO: ");
    lcd.print(nomeModo(modoAtual));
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
    doc["modo"] = nomeModo(modoAtual);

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
    doc["estado_tela1"] = nomeEstado(estadoTela[0]);
    doc["estado_tela2"] = nomeEstado(estadoTela[1]);
    doc["estado"] = (estadoTela[0] == estadoTela[1]) ? nomeEstado(estadoTela[0]) : "ESTADOS_DIFERENTES";
    doc["modo"] = nomeModo(modoAtual);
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
    Serial.printf("Recebido em %s: %s\n", topico, mensagem.c_str());
    if (strcmp(topico, TOPICO_SUB[0]) != 0) return;

    JsonDocument doc;
    DeserializationError erro = deserializeJson(doc, mensagem);
    if (erro) {
        Serial.println("Erro ao interpretar JSON recebido.");
        return;
    }

    const char* comando = doc["comando"] | "";
    if (strlen(comando) == 0) {
        Serial.println("Comando nao informado.");
        return;
    }

    if (strcmp(comando, "MODO") == 0) {
        const char* modo = doc["modo"] | "";
        if (strcmp(modo, "CONJUNTO") == 0) definirModo(MODO_CONJUNTO);
        else if (strcmp(modo, "TELA1") == 0 || strcmp(modo, "TELA 1") == 0) definirModo(MODO_TELA1);
        else if (strcmp(modo, "TELA2") == 0 || strcmp(modo, "TELA 2") == 0) definirModo(MODO_TELA2);
        else if (strlen(modo) == 0) alterarModo();
        else {
            Serial.println("Modo MQTT desconhecido.");
            publicarMQTT("ERRO", "MODO_INVALIDO");
        }
        return;
    }

    executarComandoRemoto(String(comando));
}

const char* nomeModo(ModoOperacao modo) {
    switch (modo) {
        case MODO_CONJUNTO: return "CONJUNTO";
        case MODO_TELA1: return "TELA 1";
        case MODO_TELA2: return "TELA 2";
        default: return "DESCONHECIDO";
    }
}

bool telaSelecionada(uint8_t indice) {
    return modoAtual == MODO_CONJUNTO ||
           (modoAtual == MODO_TELA1 && indice == 0) ||
           (modoAtual == MODO_TELA2 && indice == 1);
}

void atualizarLCDModo(const char* status) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("MODO: ");
    lcd.print(nomeModo(modoAtual));
    lcd.setCursor(0, 1);
    lcd.print(status);
}

void definirModo(ModoOperacao novoModo) {
    modoAtual = novoModo;
    Serial.printf("Modo selecionado: %s\n", nomeModo(modoAtual));
    atualizarLCDModo("Sistema pronto");
    publicarMQTT("MODO", nomeModo(modoAtual));
}

void alterarModo() {
    modoAtual = (ModoOperacao)(((uint8_t)modoAtual + 1) % 3);
    definirModo(modoAtual);
}

void enviarComandoParaTela(uint8_t indice, const char* comando) {
    const uint8_t* endereco = (indice == 0) ? ENDERECO_DA_TELA_UM : ENDERECO_DA_TELA_DOIS;
    if (strcmp(comando, "SUBIR") == 0) telaRF.enviarCima(endereco);
    else if (strcmp(comando, "DESCER") == 0) telaRF.enviarBaixo(endereco);
    else if (strcmp(comando, "PARAR") == 0) telaRF.enviarParar(endereco);
}

void executarComandoRemoto(const String& comando) {
    if (comando != "SUBIR" && comando != "DESCER" && comando != "PARAR") {
        Serial.println("Comando MQTT desconhecido.");
        publicarMQTT("ERRO", "COMANDO_INVALIDO");
        return;
    }

    bool executou = false;
    for (uint8_t i = 0; i < 2; i++) {
        if (!telaSelecionada(i)) continue;
        EstadoTela estado = estadoTela[i];

        if (comando == "PARAR") {
            enviarComandoParaTela(i, "PARAR");
            estadoTela[i] = TELA_PARADA;
            executou = true;
        } else if (comando == "SUBIR") {
            if (estado == TELA_DESCENDO) {
                Serial.printf("Tela %u: inversao bloqueada; pare antes.\n", i + 1);
                continue;
            }
            if (estado == TELA_SUBINDO || estado == TELA_NO_TOPO) continue;
            enviarComandoParaTela(i, "SUBIR");
            estadoTela[i] = TELA_SUBINDO;
            inicioMovimentoTela[i] = millis();
            executou = true;
        } else if (comando == "DESCER") {
            if (estado == TELA_SUBINDO) {
                Serial.printf("Tela %u: inversao bloqueada; pare antes.\n", i + 1);
                continue;
            }
            if (estado == TELA_DESCENDO || estado == TELA_EMBAIXO) continue;
            enviarComandoParaTela(i, "DESCER");
            estadoTela[i] = TELA_DESCENDO;
            inicioMovimentoTela[i] = millis();
            executou = true;
        }
    }

    if (!executou) {
        Serial.println("Comando nao executado: telas ja estao nesse estado ou intertravamento ativo.");
        return;
    }

    if (comando == "SUBIR") atualizarLCDModo("Subindo tela(s)...");
    else if (comando == "DESCER") atualizarLCDModo("Descendo tela(s)...");
    else atualizarLCDModo("Tela(s) parada(s)");

    atualizarEstadoResumo();
    publicarMQTT(comando.c_str(), comando == "PARAR" ? "PARADA" : comando.c_str());
}

void atualizarEstadoResumo() {
    Serial.printf("Estado tela 1: %s | tela 2: %s\n", nomeEstado(estadoTela[0]), nomeEstado(estadoTela[1]));
}

bool botaoFoiPressionado(uint8_t indice, uint8_t pino) {
    static bool ultimaLeitura[4] = {HIGH, HIGH, HIGH, HIGH};
    static bool estadoEstavel[4] = {HIGH, HIGH, HIGH, HIGH};
    static unsigned long ultimoDebounce[4] = {0, 0, 0, 0};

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

    // Temporizador individual: uma tela pode terminar antes da outra.
    for (uint8_t i = 0; i < 2; i++) {
        if ((estadoTela[i] == TELA_DESCENDO || estadoTela[i] == TELA_SUBINDO) &&
            agora - inicioMovimentoTela[i] >= TEMPO_CURSO_MS) {
            bool estavaDescendo = (estadoTela[i] == TELA_DESCENDO);
            enviarComandoParaTela(i, "PARAR");
            estadoTela[i] = estavaDescendo ? TELA_EMBAIXO : TELA_NO_TOPO;
            Serial.printf("Tempo de curso concluido na tela %u: %s\n", i + 1, nomeEstado(estadoTela[i]));
            publicarMQTT("PARAR", nomeEstado(estadoTela[i]));
        }
    }

    bool subindo = false, descendo = false;
    bool todasNoTopo = true, todasEmbaixo = true;
    for (uint8_t i = 0; i < 2; i++) {
        if (!telaSelecionada(i)) continue;
        subindo |= (estadoTela[i] == TELA_SUBINDO);
        descendo |= (estadoTela[i] == TELA_DESCENDO);
        todasNoTopo &= (estadoTela[i] == TELA_NO_TOPO);
        todasEmbaixo &= (estadoTela[i] == TELA_EMBAIXO);
    }

    if (subindo) {
        digitalWrite(PINO_LED_VERMELHO, estadoPisca);
        digitalWrite(PINO_LED_VERDE, LOW);
    } else if (descendo) {
        digitalWrite(PINO_LED_VERMELHO, LOW);
        digitalWrite(PINO_LED_VERDE, estadoPisca);
    } else if (todasNoTopo) {
        digitalWrite(PINO_LED_VERMELHO, HIGH);
        digitalWrite(PINO_LED_VERDE, LOW);
    } else if (todasEmbaixo) {
        digitalWrite(PINO_LED_VERMELHO, LOW);
        digitalWrite(PINO_LED_VERDE, HIGH);
    } else {
        digitalWrite(PINO_LED_VERMELHO, LOW);
        digitalWrite(PINO_LED_VERDE, LOW);
    }
}
