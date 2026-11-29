# Resultados experimentais

Este diretório contém os registros dos testes realizados com o protótipo físico do Sistema Inteligente de Auxílio à Higienização das Mãos.

Os dados foram coletados em 29 de novembro de 2026, utilizando o monitor serial da Arduino IDE e a plataforma HiveMQ.

## Tabelas e gráficos

Os arquivos HTML foram desenvolvidos para organizar e apresentar os dados obtidos durante os quatro ciclos experimentais.

- [Tabelas dos resultados](tabelas_resultados.html)
- [Código HTML dos gráficos](graficos_resultados.html)

## Resumo dos resultados

| Parâmetro | Resultado |
|---|---:|
| Ciclos experimentais | 4 |
| Distância média detectada | 9,88 cm |
| Diferença média dos segundos exibidos no MQTT | 0,50 s |
| Duração média registrada do LED | 20,013 s |
| Duração média registrada do buzzer | 317,25 ms |
| Recebimento MQTT na amostra | 100% |

## Gráficos dos resultados

### Sensor ultrassônico HC-SR04

![Sensor HC-SR04](grafico_01_sensor_hcsr04.png)

### Comunicação MQTT

![Comunicação MQTT](grafico_02_comunicacao_mqtt.png)

### Acionamento do LED

![Acionamento do LED](grafico_03_acionamento_led.png)

### Acionamento do buzzer

![Acionamento do buzzer](grafico_04_acionamento_buzzer.png)

## Evidências dos testes experimentais

### Ciclo 1

![Primeiro ciclo experimental](ciclo_01.png)

### Ciclo 2

![Segundo ciclo experimental](ciclo_02.png)

### Ciclo 3

![Terceiro ciclo experimental](ciclo_03.png)

### Ciclo 4

![Quarto ciclo experimental](ciclo_04.png)

## Limitações das medições

Os resultados foram obtidos a partir dos registros apresentados pela Arduino IDE e pelo HiveMQ.

As durações registradas do LED e do buzzer não correspondem aos tempos de resposta física dos atuadores. A diferença entre os segundos exibidos pelas plataformas também não representa a latência exata da comunicação MQTT.

O funcionamento físico dos componentes será demonstrado no vídeo de apresentação do projeto.

Fonte: Elaborado pelo autor (2026).
