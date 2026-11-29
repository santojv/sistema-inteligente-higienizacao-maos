// SISTEMA INTELIGENTE DE HIGIENIZACAO DE MAOS
// ODS 3 - Saude e Bem-Estar
// Prototipo integrado com Wi-Fi e MQTT

#include <WiFi.h>
#include <PubSubClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/event_groups.h>

// ========================================
// CONFIGURACOES DO WI-FI
// ========================================

const char* ssid = "SSID";
const char* senha = "SENHA";

// ========================================
// CONFIGURACOES MQTT
// ========================================

const char* broker = "broker.hivemq.com";
const int porta = 1883;

const char* topicoInicio =
    "higienizacao/esp32-a7f29c/inicio";

const char* topicoFim =
    "higienizacao/esp32-a7f29c/fim";

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

// ========================================
// PINOS DOS COMPONENTES
// ========================================

const int TRIG = 25;
const int ECHO = 26;
const int LED = 23;
const int BUZZER = 27;

// Buzzer ativo em nivel logico baixo
const int BUZZER_LIGADO = LOW;
const int BUZZER_DESLIGADO = HIGH;

// ========================================
// PARAMETROS DE FUNCIONAMENTO
// ========================================

const float DISTANCIA_MIN = 5.0;
const float DISTANCIA_MAX = 15.0;
const float DISTANCIA_REARME = 17.0;

const unsigned long TEMPO_LAVAGEM = 20000;
const unsigned long TEMPO_BUZZER = 300;
const unsigned long INTERVALO_SENSOR = 100;

// ========================================
// ESTADOS DO SISTEMA
// ========================================

enum Estado {
  AGUARDANDO,
  CONTAGEM,
  AVISO_SONORO,
  AGUARDANDO_RETIRADA
};

Estado estado = AGUARDANDO;

unsigned long inicioContagem = 0;
unsigned long inicioBuzzer = 0;
unsigned long ultimaLeitura = 0;

int ultimoSegundo = -1;
int leiturasPresenca = 0;
int leiturasAusencia = 0;

unsigned long ciclosConcluidos = 0;
unsigned long numeroCiclo = 0;

// ========================================
// FILA DE EVENTOS MQTT
// ========================================

struct EventoMQTT {
  bool inicio;
  unsigned long ciclo;
  unsigned long instante;
  float distancia;
};

QueueHandle_t filaMQTT = NULL;
EventGroupHandle_t statusRede = NULL;

const EventBits_t MQTT_ONLINE = BIT0;

// ========================================
// LEITURA DO SENSOR ULTRASSONICO
// ========================================

float medirDistancia() {

  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  unsigned long duracao =
      pulseIn(ECHO, HIGH, 30000);

  if (duracao == 0) {
    return -1;
  }

  return duracao * 0.0343 / 2.0;
}

// ========================================
// REGISTRO DOS EVENTOS
// ========================================

void registrarEvento(bool inicio,
                     float distancia) {

  if (filaMQTT == NULL ||
      statusRede == NULL ||
      !(xEventGroupGetBits(statusRede)
        & MQTT_ONLINE)) {

    Serial.println(
      "MQTT indisponivel. Evento apenas local."
    );

    return;
  }

  EventoMQTT evento;

  evento.inicio = inicio;
  evento.ciclo = numeroCiclo;
  evento.instante = millis();
  evento.distancia = distancia;

  if (xQueueSend(filaMQTT, &evento, 0) != pdTRUE) {
    Serial.println("Fila MQTT cheia. Evento descartado.");
  }
}

// ========================================
// ROTINA INDEPENDENTE DE COMUNICACAO
// ========================================

void tarefaComunicacao(void* parametro) {

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, senha);

  mqtt.setServer(broker, porta);
  mqtt.setSocketTimeout(3);

  unsigned long ultimaTentativaMQTT = 0;
  unsigned long ultimaTentativaWiFi = millis();

  bool wifiAnterior = false;

  String clientId = "Higiene-";
  clientId += String(
    (uint32_t)ESP.getEfuseMac(), HEX
  );

  Serial.println("Conectando ao Wi-Fi...");

  for (;;) {

    // Verificar Wi-Fi

    if (WiFi.status() != WL_CONNECTED) {

      xEventGroupClearBits(
        statusRede, MQTT_ONLINE
      );

      xQueueReset(filaMQTT);

      if (wifiAnterior) {
        Serial.println("Wi-Fi desconectado.");
      }

      wifiAnterior = false;

      if (millis() - ultimaTentativaWiFi >= 10000) {

        ultimaTentativaWiFi = millis();

        Serial.println("Reconectando ao Wi-Fi...");
        WiFi.reconnect();
      }

      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }

    if (!wifiAnterior) {

      wifiAnterior = true;

      Serial.println("Wi-Fi conectado!");

      Serial.print("Endereco IP: ");
      Serial.println(WiFi.localIP());

      Serial.print("Sinal Wi-Fi: ");
      Serial.println(WiFi.RSSI());
    }

    // Verificar MQTT

    if (!mqtt.connected()) {

      xEventGroupClearBits(
        statusRede, MQTT_ONLINE
      );

      xQueueReset(filaMQTT);

      if (millis() - ultimaTentativaMQTT >= 5000 ||
          ultimaTentativaMQTT == 0) {

        ultimaTentativaMQTT = millis();

        Serial.println("Conectando ao HiveMQ...");

        if (mqtt.connect(clientId.c_str())) {

          Serial.println("MQTT conectado!");

          xEventGroupSetBits(
            statusRede, MQTT_ONLINE
          );

        } else {

          Serial.print("Falha MQTT. Codigo: ");
          Serial.println(mqtt.state());
        }
      }

    } else {

      if (mqtt.loop()) {

        xEventGroupSetBits(
          statusRede, MQTT_ONLINE
        );

        EventoMQTT evento;

        while (xQueueReceive(
            filaMQTT, &evento, 0) == pdTRUE) {

          char mensagem[180];

          const char* topico;

          if (evento.inicio) {

            topico = topicoInicio;

            snprintf(
              mensagem,
              sizeof(mensagem),
              "{\"evento\":\"inicio\","
              "\"ciclo\":%lu,"
              "\"distancia_cm\":%.2f,"
              "\"instante_ms\":%lu}",
              evento.ciclo,
              evento.distancia,
              evento.instante
            );

          } else {

            topico = topicoFim;

            snprintf(
              mensagem,
              sizeof(mensagem),
              "{\"evento\":\"fim\","
              "\"ciclo\":%lu,"
              "\"duracao_segundos\":20,"
              "\"instante_ms\":%lu}",
              evento.ciclo,
              evento.instante
            );
          }

          if (mqtt.publish(topico, mensagem)) {

            Serial.print("MQTT publicado: ");
            Serial.println(topico);
            Serial.println(mensagem);

          } else {

            Serial.println(
              "Falha na publicacao MQTT."
            );
          }
        }

      } else {

        xEventGroupClearBits(
          statusRede, MQTT_ONLINE
        );
      }
    }

    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// ========================================
// CONFIGURACAO INICIAL
// ========================================

void setup() {

  Serial.begin(115200);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(TRIG, LOW);
  digitalWrite(LED, LOW);
  digitalWrite(BUZZER, BUZZER_DESLIGADO);

  Serial.println();
  Serial.println("================================");
  Serial.println("SISTEMA INTELIGENTE DE HIGIENE");
  Serial.println("ODS 3 - SAUDE E BEM-ESTAR");
  Serial.println("================================");

  filaMQTT = xQueueCreate(
    8, sizeof(EventoMQTT)
  );

  statusRede = xEventGroupCreate();

  if (filaMQTT != NULL && statusRede != NULL) {

    if (xTaskCreatePinnedToCore(
        tarefaComunicacao,
        "ComunicacaoMQTT",
        8192,
        NULL,
        1,
        NULL,
        0) != pdPASS) {

      Serial.println(
        "Falha ao iniciar tarefa de comunicacao."
      );
    }

  } else {

    Serial.println(
      "Falha ao configurar recursos MQTT."
    );
  }

  Serial.println("Sistema iniciado!");
  Serial.println("Aguardando aproximacao das maos...");
}

// ========================================
// FUNCIONAMENTO PRINCIPAL
// ========================================

void loop() {

  unsigned long agora = millis();

  // ESTADO 1 - AGUARDANDO APROXIMACAO

  if (estado == AGUARDANDO) {

    if (agora - ultimaLeitura >= INTERVALO_SENSOR) {

      ultimaLeitura = agora;

      float distancia = medirDistancia();

      if (distancia >= DISTANCIA_MIN &&
          distancia <= DISTANCIA_MAX) {

        leiturasPresenca++;

      } else {

        leiturasPresenca = 0;
      }

      if (leiturasPresenca >= 3) {

        numeroCiclo++;

        digitalWrite(LED, HIGH);

        inicioContagem = millis();

        ultimoSegundo = -1;
        leiturasPresenca = 0;

        estado = CONTAGEM;

        registrarEvento(true, distancia);

        Serial.println();
        Serial.println("MAO DETECTADA!");

        Serial.print("Distancia: ");
        Serial.print(distancia, 2);
        Serial.println(" cm");

        Serial.print("Ciclo iniciado: ");
        Serial.println(numeroCiclo);

        Serial.println("LED LIGADO");
      }
    }
  }

  // ESTADO 2 - CONTAGEM

  else if (estado == CONTAGEM) {

    unsigned long tempoDecorrido =
        agora - inicioContagem;

    if (tempoDecorrido >= TEMPO_LAVAGEM) {

      digitalWrite(LED, LOW);
      digitalWrite(BUZZER, BUZZER_LIGADO);

      inicioBuzzer = millis();

      ciclosConcluidos++;
      estado = AVISO_SONORO;

      registrarEvento(false, 0);

      Serial.println("Tempo concluido!");
      Serial.println("LED DESLIGADO");
      Serial.println("BUZZER LIGADO");

      Serial.print("Total de ciclos concluidos: ");
      Serial.println(ciclosConcluidos);

    } else {

      int segundosRestantes =
        (TEMPO_LAVAGEM - tempoDecorrido + 999)
        / 1000;

      if (segundosRestantes != ultimoSegundo) {

        ultimoSegundo = segundosRestantes;

        Serial.print("Tempo restante: ");
        Serial.print(segundosRestantes);
        Serial.println(" segundos");
      }
    }
  }

  // ESTADO 3 - AVISO SONORO

  else if (estado == AVISO_SONORO) {

    if (agora - inicioBuzzer >= TEMPO_BUZZER) {

      digitalWrite(
        BUZZER, BUZZER_DESLIGADO
      );

      estado = AGUARDANDO_RETIRADA;

      leiturasAusencia = 0;

      Serial.println("BUZZER DESLIGADO");
      Serial.println(
        "Aguardando retirada da mao..."
      );
    }
  }

  // ESTADO 4 - AGUARDANDO RETIRADA

  else if (estado == AGUARDANDO_RETIRADA) {

    if (agora - ultimaLeitura >= INTERVALO_SENSOR) {

      ultimaLeitura = agora;

      float distancia = medirDistancia();

      if (distancia > DISTANCIA_REARME ||
          distancia == -1) {

        leiturasAusencia++;

      } else {

        leiturasAusencia = 0;
      }

      if (leiturasAusencia >= 3) {

        estado = AGUARDANDO;

        leiturasPresenca = 0;
        leiturasAusencia = 0;

        Serial.println(
          "Sistema pronto para novo ciclo!"
        );
      }
    }
  }

  delay(1);
}
