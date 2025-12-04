// Teste com Mqtt em 09/11/2025
// Publicar e assinar no MQTT Broker EMQX
// Biblioteca PubSubClient, versão 2.8.0
// Biblioteca DHT Sensor Library da Adafruit, versão  1.4.6
// Biblioteca Adafruit Unified Sensor, versão 1.1.15

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define DHTTYPE DHT11       // modelo do sensor DHT11
#define DHTPIN 18            // pino do sensor DHT11
DHT dht(DHTPIN, DHTTYPE);   // variável para leitura

// Credenciais WiFi
const char *ssid = "ssid"; // Enter your Wi-Fi name
const char *password = "pass";  // Enter Wi-Fi password

// MQTT Broker
const char *mqtt_broker = "broker.emqx.io";
const int mqtt_port = 1883;
const char *topic = "emqx/esp32";
const char *mqtt_username = "emqx";
const char *mqtt_password = "public";

WiFiClient espClient;
PubSubClient client(espClient);
unsigned long lastMsg = 0;
#define MSG_BUFFER_SIZE (50)
char msg[MSG_BUFFER_SIZE];

char pinLED;
char pinSensor;

void setup_wifi(){
    delay(10);
    // iniciar a conexão com a rede wifi
    Serial.println();
    Serial.print("Conectando com ");
    Serial.print(ssid);

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED){
        delay(500);
        Serial.print(".");
    }

randomSeed(micros());

Serial.println("");
Serial.println("WiFi conectado");
Serial.println("Endereço IP");
Serial.println(WiFi.localIP());
}

void callback(char *topic, byte *payload, unsigned int length) {
    Serial.print("Mensagem recebida: ");
    Serial.println(topic);
    Serial.print("Mensagem:");
    for (int i = 0; i < length; i++) {
        Serial.print((char) payload[i]);
    }
    Serial.println();

    if((char)payload[0] == 'H'){            
        digitalWrite(pinLED, HIGH);
        snprintf (msg, MSG_BUFFER_SIZE, "O LED está aceso");
        Serial.print("Publica mensagem: ");
        Serial.println(msg);
        client.publish("emqx/led", msg);        
    }

    if((char)payload[0] == 'L'){            
        digitalWrite(pinLED, LOW);
        snprintf (msg, MSG_BUFFER_SIZE, "O LED está apagado");
        Serial.print("Publica mensagem: ");
        Serial.println(msg);
        client.publish("emqx/led", msg);        
    }
}

void reconnect(){
    while (!client.connected()) {
        String client_id = "esp32-client-";
        client_id += String(WiFi.macAddress());
        Serial.printf("O cliente %s conecta com o MQTT broker público\n", client_id.c_str());
        if (client.connect(client_id.c_str(), mqtt_username, mqtt_password)) {
            Serial.println("Conectado com o MQTT broker público EMQX ");
            client.subscribe("emqx/esp32");
        } else {
            Serial.print("falhou a conexão com MQTT broker");
            Serial.print(client.state());
            Serial.println("Tente novamente em 5 segundos");
            // Espere 5 segundos antes de tentar novamente           
            delay(5000);
        }
    }
}

void setup(){
    pinLED = 5;
    pinSensor = 15;        // Sensor de porta magnético MC-38

    pinMode(pinLED,OUTPUT);
    pinMode(pinSensor,INPUT);

    Serial.begin(115200);
    setup_wifi();
    client.setServer(mqtt_broker, mqtt_port);
    client.setCallback(callback);

    dht.begin();
}

void loop() {
    float t = dht.readTemperature();
    float h = dht.readHumidity();

    int sensorState = digitalRead(pinSensor);       // Leitura do Sensor de porta magnético MC-38 

// Sensor MC-38 é configuração NA (Normal Aberto)
    if (sensorState== LOW){
        Serial.println("Sensor de Porta Fechada");
        snprintf (msg, MSG_BUFFER_SIZE, "Porta Fechada");
        client.publish("emqx/porta",msg);
    }else{
        Serial.println("Sensor de Porta Aberta");
        snprintf (msg, MSG_BUFFER_SIZE, "Porta Aberta"); 
        client.publish("emqx/porta",msg);       
    }

    Serial.print("Temperatura: ");
    Serial.print(t);
    Serial.println(F("°C"));
    sprintf(msg, "%f", t);
    client.publish("emqx/temperatura",msg);  

    Serial.print("Umidade: ");
    Serial.print(h);
    Serial.println(F("%"));
    sprintf(msg, "%f", h);
    client.publish("emqx/umidade",msg);

    delay(1000);

    if (!client.connected()){
        reconnect();

    }
    client.loop();
}
