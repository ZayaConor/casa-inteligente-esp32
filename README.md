# Casa inteligente com ESP32

Projeto de IoT com **ESP32** que lê temperatura e umidade, liga e desliga um relé (lâmpada, ventilador) e mostra tudo numa **página web pelo Wi-Fi da casa**, sem aplicativo. Tem também um **modo automático**: o relé liga sozinho quando a temperatura passa de um limite.

Une o que estudei em automação residencial e IoT (Academia V – Casa Inteligente) com o curso técnico em Automação Industrial.

## Materiais

| Item | Qtd |
|---|---|
| ESP32 DevKit (ESP32-WROOM-32) | 1 |
| Sensor de temperatura e umidade DHT22 (AM2302) | 1 |
| Módulo relé 1 canal 5 V | 1 |
| Resistor 10 kΩ (pull-up do DHT22, se o sensor não for em módulo) | 1 |
| Protoboard e jumpers | — |

## Ligações

| Componente | Pino do componente | ESP32 |
|---|---|---|
| DHT22 | VCC | 3V3 |
| DHT22 | DATA | GPIO 4 (com 10 kΩ para 3V3) |
| DHT22 | GND | GND |
| Relé | VCC | VIN (5 V) |
| Relé | IN | GPIO 26 |
| Relé | GND | GND |

> ⚠️ Se o relé for acionar algo em 127/220 V, faça a ligação da carga com o circuito desligado da tomada e com isolamento adequado (NR-10).

## Como gravar

1. Instale a **Arduino IDE** e o pacote de placas **esp32** (Espressif).
2. No Gerenciador de Bibliotecas, instale **DHT sensor library** e **Adafruit Unified Sensor**.
3. Abra `casa_inteligente/casa_inteligente.ino` e troque `WIFI_SSID` e `WIFI_SENHA` pelos dados da sua rede.
4. Escolha a placa **ESP32 Dev Module**, a porta COM e clique em **Carregar**.
5. Abra o Monitor Serial (115200). Ele mostra o IP, por exemplo `http://192.168.0.50`. Abra esse endereço no celular ou no computador, na mesma rede.

## Rotas da página (API)

| Rota | O que faz |
|---|---|
| `/` | Página com os valores e os botões |
| `/dados` | Estado atual em JSON: `{"temperatura":25.4,"umidade":61.0,"rele":false,"automatico":false,"limite":28.0}` |
| `/rele?estado=on` ou `off` | Liga ou desliga o relé (e sai do modo automático) |
| `/auto?ativo=1&limite=27` | Ativa o modo automático com o limite de temperatura escolhido |

O modo automático usa **histerese de 1 °C**: liga em 28 °C e só desliga em 27 °C, para o relé não ficar batendo.

## O que pratiquei

- Programação de microcontrolador (C++ no Arduino/ESP32)
- Wi-Fi e servidor web embarcado (HTTP, JSON)
- Leitura de sensor digital e acionamento de carga com relé
- Lógica de controle liga/desliga com histerese, como num controlador industrial

## Próximos passos

- Enviar as leituras para um painel (MQTT + Node-RED ou Home Assistant)
- Guardar o histórico de temperatura
- Adicionar senha de acesso à página
