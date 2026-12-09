#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "TelaProjecaoRF.h"

// ── Pinos mapeados conforme a sua montagem na ESP32-S3-DevKitC-1-N16R8 ──
const uint8_t PINO_TX = 42; // Fio verde do transmissor RF (ATAD) - lado direito
const uint8_t PINO_RX = 15; // Pino livre reservado apenas para inicialização da biblioteca

const uint8_t PINO_LED_AMARELO  = 4;  // LED Amarelo (Descendo / Final da descida) - lado esquerdo
const uint8_t PINO_LED_VERMELHO = 17; // LED Vermelho (Subindo / Final da subida) - lado direito
const uint8_t PINO_BOTAO        = 0;  // Botão físico (fio vermelho) - lado esquerdo

// ── Pinos do Display LCD 16x2 I2C ───────────────────────────────────────
const uint8_t PINO_LCD_SDA = 8; // Pino SDA do LCD
const uint8_t PINO_LCD_SCL = 9; // Pino SCL do LCD

// Endereço I2C padrão (se a tela acender sem texto, troque 0x27 por 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ── Endereço do controle original (CD 4E 0A 01 00) ──────────────────────
const uint8_t ENDERECO_DA_MINHA_TELA[TelaProjecaoRF::TAMANHO_ENDERECO] = {
    0xCD, 0x4E, 0x0A, 0x01, 0x00
};

TelaProjecaoRF telaRF(PINO_TX, PINO_RX);

enum EstadoTela {
    TELA_NO_TOPO,   // Final da subida: LED Vermelho aceso fixo
    TELA_DESCENDO,  // Em movimento (descendo): LED Amarelo piscando
    TELA_EMBAIXO,   // Final da descida: LED Amarelo aceso fixo
    TELA_SUBINDO,   // Em movimento (subindo): LED Vermelho piscando
    TELA_PARADA     // Parada no meio do curso pelo botão: ambos apagados
};

EstadoTela estadoAtual = TELA_NO_TOPO;
EstadoTela proximoMovimento = TELA_DESCENDO;

bool ultimoEstadoBotao = HIGH;
unsigned long ultimoTempoDebounce = 0;
const unsigned long ATRASO_DEBOUNCE_MS = 50;

unsigned long ultimoPisca = 0;
bool estadoPisca = false;
unsigned long inicioMovimento = 0;
const unsigned long TEMPO_CURSO_MS = 15000;

// Função auxiliar para atualizar as duas linhas do LCD (máx. 16 caracteres cada)
void escreverLCD(const char* linha1, const char* linha2) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(linha1);
    lcd.setCursor(0, 1);
    lcd.print(linha2);
}

void executarAcaoBotao() {
    switch (estadoAtual) {
        case TELA_NO_TOPO:
            escreverLCD("Tela de Projecao", "Descendo tela...");
            telaRF.enviarBaixo(ENDERECO_DA_MINHA_TELA);
            estadoAtual = TELA_DESCENDO;
            proximoMovimento = TELA_SUBINDO;
            inicioMovimento = millis();
            break;

        case TELA_DESCENDO:
            escreverLCD("Tela de Projecao", "Tela parada");
            telaRF.enviarParar(ENDERECO_DA_MINHA_TELA);
            estadoAtual = TELA_PARADA;
            break;

        case TELA_EMBAIXO:
            escreverLCD("Tela de Projecao", "Subindo tela...");
            telaRF.enviarCima(ENDERECO_DA_MINHA_TELA);
            estadoAtual = TELA_SUBINDO;
            proximoMovimento = TELA_DESCENDO;
            inicioMovimento = millis();
            break;

        case TELA_SUBINDO:
            escreverLCD("Tela de Projecao", "Tela parada");
            telaRF.enviarParar(ENDERECO_DA_MINHA_TELA);
            estadoAtual = TELA_PARADA;
            break;

        case TELA_PARADA:
            if (proximoMovimento == TELA_SUBINDO) {
                escreverLCD("Tela de Projecao", "Subindo tela...");
                telaRF.enviarCima(ENDERECO_DA_MINHA_TELA);
                estadoAtual = TELA_SUBINDO;
                proximoMovimento = TELA_DESCENDO;
                inicioMovimento = millis();
            } else {
                escreverLCD("Tela de Projecao", "Descendo tela...");
                telaRF.enviarBaixo(ENDERECO_DA_MINHA_TELA);
                estadoAtual = TELA_DESCENDO;
                proximoMovimento = TELA_SUBINDO;
                inicioMovimento = millis();
            }
            break;
    }
}

void atualizarLEDs() {
    unsigned long agora = millis();

    // Alterna o estado do pisca a cada 300 ms
    if (agora - ultimoPisca >= 300) {
        ultimoPisca = agora;
        estadoPisca = !estadoPisca;
    }

    // Verifica se chegou ao final do tempo de curso (15 s)
    if (estadoAtual == TELA_DESCENDO && (agora - inicioMovimento >= TEMPO_CURSO_MS)) {
        escreverLCD("Tela de Projecao", "Fim da descida");
        estadoAtual = TELA_EMBAIXO;
        proximoMovimento = TELA_SUBINDO;
    } else if (estadoAtual == TELA_SUBINDO && (agora - inicioMovimento >= TEMPO_CURSO_MS)) {
        escreverLCD("Tela de Projecao", "Fim da subida");
        estadoAtual = TELA_NO_TOPO;
        proximoMovimento = TELA_DESCENDO;
    }

    // Atualiza os LEDs conforme o estado atual
    switch (estadoAtual) {
        case TELA_SUBINDO:
            digitalWrite(PINO_LED_VERMELHO, estadoPisca); // Vermelho piscando
            digitalWrite(PINO_LED_AMARELO, LOW);
            break;

        case TELA_DESCENDO:
            digitalWrite(PINO_LED_VERMELHO, LOW);
            digitalWrite(PINO_LED_AMARELO, estadoPisca);  // Amarelo piscando
            break;

        case TELA_PARADA:
            digitalWrite(PINO_LED_VERMELHO, LOW);         // Ambos apagados ao parar
            digitalWrite(PINO_LED_AMARELO, LOW);
            break;

        case TELA_NO_TOPO:
            digitalWrite(PINO_LED_VERMELHO, HIGH);        // Vermelho aceso fixo (fim da subida)
            digitalWrite(PINO_LED_AMARELO, LOW);
            break;

        case TELA_EMBAIXO:
            digitalWrite(PINO_LED_VERMELHO, LOW);
            digitalWrite(PINO_LED_AMARELO, HIGH);         // Amarelo aceso fixo (fim da descida)
            break;
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    pinMode(PINO_LED_AMARELO, OUTPUT);
    pinMode(PINO_LED_VERMELHO, OUTPUT);
    pinMode(PINO_BOTAO, INPUT_PULLUP);

    // Inicializa o barramento I2C e o display LCD 16x2
    Wire.begin(PINO_LCD_SDA, PINO_LCD_SCL);
    lcd.init();
    lcd.backlight();
    escreverLCD("Tela de Projecao", "Sistema pronto!");

    telaRF.begin(&Serial);
    telaRF.setInverterSinal(true); // Se a tela não responder ao apertar o botão, mude para false
}

void loop() {
    telaRF.update();

    bool leituraAtual = digitalRead(PINO_BOTAO);
    if (leituraAtual != ultimoEstadoBotao) {
        ultimoTempoDebounce = millis();
    }

    if ((millis() - ultimoTempoDebounce) > ATRASO_DEBOUNCE_MS) {
        static bool estadoConfirmado = HIGH;
        if (leituraAtual != estadoConfirmado) {
            estadoConfirmado = leituraAtual;
            if (estadoConfirmado == LOW) {
                executarAcaoBotao();
            }
        }
    }
    ultimoEstadoBotao = leituraAtual;

    atualizarLEDs();
}
