# Radar System Pro

Radar de 180° feito com ESP32. Um servo gira um sensor ultrassônico, e o próprio ESP32 abre uma página web que mostra os objetos detectados em tempo real.

![Página do radar com três objetos detectados](docs/tela-radar.png)

*Tela do projeto com leituras simuladas.*

## O que ele faz

- Varre de 0° a 180° e volta, sem parar.
- Mede distâncias de 2 a 400 cm. O desenho do radar vai até 200 cm, e o que está mais longe aparece na borda.
- Mostra cada objeto com uma cor: vermelho até 50 cm, laranja até 100 cm e azul acima disso.
- Indica o ângulo, a distância e um nível de alerta, que sobe quando algo se aproxima.
- Funciona sem internet: a página fica gravada no ESP32.

## Peças

- ESP32
- Servo motor SG90
- Sensor ultrassônico HC-SR04
- Fios, protoboard e 2 resistores (1 kΩ e 2 kΩ)

## Ligações

| Peça | Pino | ESP32 |
|---|---|---|
| Servo SG90 | Sinal | GPIO 13 |
| Servo SG90 | VCC / GND | 5V / GND |
| HC-SR04 | TRIG | GPIO 12 |
| HC-SR04 | ECHO | GPIO 14, passando pelo divisor de tensão |
| HC-SR04 | VCC / GND | 5V / GND |

**Cuidado com o ECHO:** alimentado em 5 V, o sensor devolve 5 V, e os pinos do ESP32 aceitam 3,3 V. Ligue o resistor de 1 kΩ entre o ECHO e o GPIO 14, e o de 2 kΩ entre o GPIO 14 e o GND.

Se o ESP32 não ligar ou não aceitar a gravação, solte o fio do GPIO 12 e tente de novo. Esse pino é lido pela placa na hora de iniciar.

## Como usar

1. Na Arduino IDE, instale o suporte às placas ESP32 e a biblioteca `ESP32Servo`.
2. Abra [`radar_system_pro_.ino`](radar-system-esp32/radar_system_pro_/radar_system_pro_.ino) e preencha `ssid` e `password` com os dados do seu Wi-Fi. Não publique o arquivo com a sua senha.
3. Grave no ESP32 e abra o Monitor Serial, em 115200.
4. Digite no navegador o IP que aparecer. O celular ou computador precisa estar na mesma rede.

**Sem Wi-Fi por perto?** Se não conectar em cerca de 10 segundos, o ESP32 cria a própria rede, chamada `Radar_Pro`. O endereço da página aparece no Monitor Serial. A senha dessa rede está no `setup()` do código: troque antes de usar.

## Como funciona

O ESP32 move o servo 1° a cada 15 ms e faz uma medição a cada 20 ms. A página pede os dados em `/data`, que responde assim:

```json
{ "angle": 57, "distance": 38.42, "scanDirection": 1 }
```

A distância vem em centímetros, embora o painel mostre a letra "m" ao lado do número. O valor `0` significa que nada foi detectado.

## Licença

MIT. Veja o [arquivo de licença](radar-system-esp32/license/License.txt).
