# Monitoramento ambiental IoT — ODS 3 (Mackenzie)

Projeto acadêmico de **monitoramento de temperatura e umidade relativa**, com controle de um atuador e comunicação bidirecional via MQTT. O protótipo foi **simulado no Wokwi**. O LED vermelho representa o comando de um ventilador; não foi simulado um motor físico.

## Autores

João Victor de Amorim e André Luís de Oliveira — Universidade Presbiteriana Mackenzie.

## Arquivos do projeto

- `sketch.ino`: firmware para ESP32 (Arduino Framework), incluindo Wi-Fi, MQTT, histerese e comandos remotos.
- `diagram.json`: circuito virtual Wokwi, com ESP32 DevKit, DHT22, LED e resistor de 220 ohms.
- `libraries.txt`: bibliotecas necessárias no Wokwi.
- `documentacao/artigo-final.pdf`: artigo acadêmico do projeto.
- `resultados/medicoes.csv`: quatro estimativas de tempo de resposta do sensor e quatro do atuador, em milissegundos.
- `resultados/*.png`: gráficos das medições.
- `evidencias/*.png`: capturas da interface MQTT Explorer e do comando remoto `DESLIGAR` executado no Wokwi.

## Como reproduzir a simulação

1. Acesse [Wokwi — novo projeto ESP32](https://wokwi.com/projects/new/esp32).
2. Copie `sketch.ino`, `diagram.json` e `libraries.txt` para os arquivos correspondentes no editor.
3. Inicie a simulação. O ESP32 usa a rede virtual `Wokwi-GUEST`, canal 6.
4. Clique no sensor DHT22 e modifique manualmente os valores de temperatura ou umidade.
5. Verifique o monitor serial e, com uma conexão de rede habilitada no Wokwi, as mensagens MQTT no cliente escolhido.

### Sensor e atuador

- Sensor DHT22: GPIO 4; emulação dos valores de temperatura e umidade.
- LED (representa ventilador): GPIO 18; resistor de 220 ohms.
- Modo automático: **liga com temperatura >= 30 °C** e **desliga com temperatura <= 28 °C**. Entre esses valores, mantém o estado anterior (histerese).
- Modo manual: mensagens MQTT `LIGAR` e `DESLIGAR`. A mensagem `AUTO` restaura o modo automático.

## MQTT

Configuração de teste:

- Broker público: `test.mosquitto.org`
- Porta: `1883` (sem TLS)
- Prefixo: `mackenzie/ods3/joaovictor-2026-esp32`
- Assinatura no MQTT Explorer: `mackenzie/ods3/joaovictor-2026-esp32/#`
- Publicação de comandos: `mackenzie/ods3/joaovictor-2026-esp32/ventilador/comando`

| Tópico (após o prefixo) | Conteúdo |
|---|---|
| `/temperatura` | Temperatura em °C |
| `/umidade` | Umidade relativa em % |
| `/ventilador/estado` | `ligado` / `desligado` |
| `/ventilador/modo` | `automatico` / `manual` |
| `/conexao` | `online` / `offline` |
| `/ventilador/comando` | `LIGAR`, `DESLIGAR` ou `AUTO` |

> **Atenção:** o broker é público, sem autenticação. Utilize apenas valores fictícios/didáticos. Os tópicos também são públicos e podem sofrer interferência de terceiros. Para uso real, altere o prefixo e configure um broker privado com TLS e autenticação.

## Testes e resultados

Na simulação, foram registrados: a recepção de temperatura e umidade no MQTT Explorer, o funcionamento do controle automático e o recebimento do comando remoto `DESLIGAR`, com desligamento do LED apesar da temperatura acima do limite automático.

As estimativas informadas na atividade foram de **2.000 ms para o sensor** e **500 ms para o atuador**, repetidas em quatro observações cada; as respectivas médias são **2.000 ms** e **500 ms**. São **estimativas visuais da simulação**, não medições instrumentadas: o intervalo do sensor inclui a cadência de leitura configurada em 2 s e não representa isoladamente a latência do MQTT. Ver tabelas e gráficos em `resultados/`.

## Limitações

- Protótipo virtual: o DHT22 e o LED substituem o sensor e o ventilador previstos para uma versão física. O DHT22 utilizado no Wokwi não corresponde ao DHT11 proposto inicialmente.
- Alterações do sensor virtual são manuais; respostas e atrasos dependem da simulação, rede, broker público e método visual de medição.
- O projeto não é um equipamento médico nem uma avaliação conclusiva da qualidade do ar ou da saúde do ambiente.

## Apresentação em vídeo

## Vídeo de Demonstração

Assista à apresentação do projeto IoT, incluindo o funcionamento do ESP32, sensor DHT22, ventilador virtual e comunicação MQTT.

[Assistir ao vídeo no YouTube](https://youtu.be/8I2LJC1NIf8)

A demonstração deve mostrar Wokwi + MQTT Explorer, leitura do sensor, acionamento automático, envio do comando MQTT e a resposta do LED em tempo real. O vídeo deve atender às orientações da disciplina.

## Link do projeto no Wokwi

https://wokwi.com/projects/481416710543734785
