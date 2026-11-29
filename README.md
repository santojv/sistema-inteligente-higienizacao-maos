# Sistema Inteligente de Auxílio à Higienização das Mãos

## Sobre o projeto

Este projeto foi desenvolvido para a disciplina de Objetos Inteligentes Conectados, do curso de Análise e Desenvolvimento de Sistemas da Universidade Presbiteriana Mackenzie.

O trabalho está alinhado ao Objetivo de Desenvolvimento Sustentável 3 (ODS 3) da Organização das Nações Unidas, relacionado à Saúde e ao Bem-Estar.

O objetivo do protótipo é auxiliar na higienização das mãos por meio de um sistema automatizado de contagem de tempo, utilizando sensores, atuadores e comunicação pela internet.

## Organização do repositório

O repositório está organizado nos seguintes diretórios:

| Diretório | Conteúdo |
|---|---|
| [Código-fonte](higienizacao/) | Programação completa da ESP32 |
| [Diagramas](diagramas/) | Diagrama eletrônico, arquitetura MQTT e fluxograma |
| [Fotografias](imagens/) | Registros do protótipo físico |
| [Resultados experimentais](resultados/) | Tabelas, gráficos e evidências dos testes |

## Protótipo desenvolvido

![Protótipo físico](imagens/prototipo_montado.jpg)

Fonte: Acervo do autor (2026).

## Informações acadêmicas

- Instituição: Universidade Presbiteriana Mackenzie
- Faculdade: Faculdade de Computação e Informática
- Curso: Análise e Desenvolvimento de Sistemas
- Disciplina: Objetos Inteligentes Conectados
- Autor: João Victor Santos Pinto Sotonyi
- Ano: 2026

## Funcionamento do sistema

1. O sensor ultrassônico identifica a aproximação das mãos.
2. A ESP32 confirma a presença por meio de três leituras consecutivas.
3. O LED vermelho é acionado e inicia-se a contagem de 20 segundos.
4. Uma mensagem de início é enviada ao broker MQTT.
5. Ao término da contagem, o LED é desligado.
6. O buzzer emite um aviso sonoro de 300 milissegundos.
7. Uma mensagem de conclusão é enviada ao broker MQTT.
8. O sistema aguarda a retirada da mão antes de permitir um novo ciclo.

A faixa de detecção configurada é de 5 a 15 centímetros.

## Componentes utilizados

| Componente | Quantidade |
|---|---:|
| ESP32 DevKit V1 de 30 pinos | 1 |
| Sensor ultrassônico HC-SR04 | 1 |
| Módulo buzzer ativo | 1 |
| LED vermelho de 3 mm | 1 |
| Resistor de 330 ohms | 2 |
| Resistor de 1 k ohm | 2 |
| Protoboard de 830 pontos | 1 |
| Fios jumper | Conforme necessidade |
| Cabo USB-C | 1 |

## Conexões eletrônicas

| Componente | Terminal | Conexão |
|---|---|---|
| HC-SR04 | VCC | VIN / 5 V |
| HC-SR04 | GND | GND |
| HC-SR04 | TRIG | GPIO 25 |
| HC-SR04 | ECHO | GPIO 26, através de divisor de tensão |
| LED | Anodo | GPIO 23, através de resistor de 330 ohms |
| LED | Catodo | GND |
| Buzzer | VCC | 3,3 V |
| Buzzer | GND | GND |
| Buzzer | I/O | GPIO 27 |

O divisor de tensão do terminal ECHO utiliza um resistor de 1 k ohm e dois resistores em série de 1 k ohm e 330 ohms, reduzindo a tensão nominal de 5 V para aproximadamente 2,85 V.

O módulo buzzer utilizado possui acionamento em nível lógico baixo e apresentou funcionamento satisfatório com alimentação de 3,3 V.

## Tecnologias e ferramentas utilizadas

- ESP32
- Linguagem C/C++
- Arduino IDE
- Wokwi
- Biblioteca WiFi
- Biblioteca PubSubClient
- FreeRTOS
- Protocolo MQTT
- Protocolo TCP/IP
- Formato JSON
- HiveMQ WebSocket Client

## Comunicação pela internet

A ESP32 utiliza sua interface Wi-Fi integrada para estabelecer uma conexão com a internet e publicar informações utilizando o protocolo MQTT.

O broker utilizado durante o desenvolvimento foi o HiveMQ.

| Configuração | Valor |
|---|---|
| Broker | broker.hivemq.com |
| Porta TCP | 1883 |
| Protocolo | MQTT |
| Formato das mensagens | JSON |
| QoS das publicações | 0 |
| Porta WebSocket segura | 8884 |

### Tópicos MQTT

| Tópico | Finalidade |
|---|---|
| higienizacao/esp32-a7f29c/inicio | Registro do início da contagem |
| higienizacao/esp32-a7f29c/fim | Registro da conclusão da contagem |

Para reproduções independentes do projeto, recomenda-se modificar o identificador dos tópicos, evitando conflitos com outros dispositivos conectados ao broker público.

### Exemplo de mensagem de início

```json
{
  "evento": "inicio",
  "ciclo": 1,
  "distancia_cm": 9.66,
  "instante_ms": 11102
}
```

### Exemplo de mensagem de término

```json
{
  "evento": "fim",
  "ciclo": 1,
  "duracao_segundos": 20,
  "instante_ms": 31102
}
```

O campo instante_ms representa o tempo decorrido desde a inicialização da ESP32.

### Interfaces e protocolos

| Interface ou protocolo | Aplicação |
|---|---|
| GPIO | Controle dos sensores e atuadores |
| UART / USB | Programação e monitoramento serial |
| Wi-Fi | Conexão com a rede sem fio |
| TCP/IP | Comunicação pela internet |
| MQTT | Publicação e recebimento de eventos |
| WebSocket | Visualização das mensagens pelo navegador |

A comunicação MQTT é executada em uma tarefa independente utilizando FreeRTOS, com o objetivo de reduzir a interferência das operações de rede sobre o funcionamento local do temporizador.

## Instruções para reprodução

1. Realizar a montagem conforme o diagrama eletrônico.
2. Instalar a Arduino IDE.
3. Instalar o suporte às placas ESP32.
4. Instalar a biblioteca PubSubClient.
5. Abrir o código-fonte disponibilizado neste repositório.
6. Configurar o nome e a senha da rede Wi-Fi.
7. Selecionar a placa ESP32 Dev Module.
8. Selecionar a porta serial correspondente.
9. Transferir o código para a ESP32.
10. Abrir o monitor serial com velocidade de 115200 baud.
11. Configurar o cliente MQTT para acompanhar as mensagens.
12. Aproximar a mão do sensor para iniciar o funcionamento.

O cliente MQTT utilizado pode ser acessado em:

https://www.hivemq.com/demos/websocket-client/

## Resultados experimentais

Foram realizados quatro ciclos experimentais oficiais para avaliar o funcionamento integrado do protótipo.

| Parâmetro | Resultado |
|---|---:|
| Ciclos avaliados | 4 |
| Distância média detectada | 9,88 cm |
| Duração média registrada do LED | 20,013 s |
| Duração média registrada do buzzer | 317,25 ms |
| Recebimento das mensagens MQTT na amostra | 100% |

Os resultados demonstraram o funcionamento satisfatório das principais funcionalidades nas condições avaliadas.

As durações apresentadas foram calculadas a partir dos registros do monitor serial e não correspondem à latência física dos atuadores.

## Limitações do protótipo

- O sensor identifica a aproximação de objetos, não sendo capaz de distinguir exclusivamente as mãos.
- O sistema auxilia no controle do tempo, mas não verifica a qualidade da higienização.
- A montagem em protoboard não possui proteção contra água e umidade.
- A comunicação remota depende da disponibilidade da conexão com a internet e do broker MQTT.
- As mensagens publicadas durante interrupções da conexão não possuem garantia de entrega.
- O broker público não deve ser utilizado para transmitir informações confidenciais.
- As ferramentas utilizadas apresentam limitações para a medição precisa das latências físicas e de comunicação.

## Finalidade acadêmica

O protótipo foi desenvolvido para fins educacionais, aplicando conceitos de Internet das Coisas, sistemas embarcados, sensores, atuadores e comunicação por meio do protocolo MQTT.

Universidade Presbiteriana Mackenzie - 2026.
