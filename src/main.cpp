#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "secrets.h"

void conectarWiFi();

void setup(){
  Serial.begin(115200);
  Serial.println();

  //passar essa parte para o LCD
  Serial.println("=-=-=-==-=-=-=-=");
  Serial.println("CONTROLE DE TELA DE PROJEÇÃO");
  Serial.println("=-=-=-==-=-=-=-=");

  conectarWiFi();
}

void loop(){
  if(WiFi.status() != WL_CONNECTED){
    Serial.println("WiFi desconectado!");
    WiFi.reconnect();
  }
  delay(5000);
}

void conectarWiFi(){
  Serial.println("Conectando ao WiFi...);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);

  while(WiFi.stats() != WL_CONNECTED()){
    Serial.print(".");
    delay(500);
  }
  Serial.printf("\n\rWiFi conectado!");
}
