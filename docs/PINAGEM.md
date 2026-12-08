# Pinagem padrão — ESP32-WROOM-32 / DevKit 4 MB

A pinagem desta edição **é diferente da instalação pessoal original**. Não reutilize o mapa pessoal sem conferir cada ligação. Os números abaixo são GPIOs reais, não posições físicas do conector da placa.

| Função | GPIO |
|---|---|
| Entrada digital 1 | 32 |
| Entrada digital 2 | 33 |
| Entrada digital 3 | 25 |
| Entrada digital 4 | 26 |
| Entrada digital 5 | 27 |
| Entrada digital 6 | 14 |
| Entrada digital 7 | 13 |
| Entrada digital 8 | 19 |
| Entrada digital 9 | 23 |
| Entrada digital 10 | 4 |
| GComp/GSCART bit 0 | 36 |
| GComp/GSCART bit 1 | 39 |
| GComp/GSCART bit 2 | 34 |
| OLED SDA / SCL | 21 / 22 |
| VGA independente da central, opcional | 16 |
| Botão opcional, outro terminal no GND | 18 |
| TX para controle do RetroTINK | 17 |
| Referência dos sinais e serial | GND comum |

O RX serial não é usado. O GPIO16 fica reservado ao VGA; não é compartilhado com RX. Nenhuma entrada digital coincide com OLED, TX ou botão.

## Modelos

- SCART6: primeiras seis entradas digitais.
- SCART8: primeiras oito entradas digitais.
- SCART10: dez entradas digitais.
- HDMI5 no ESP32: primeiras cinco entradas digitais; experimental.
- GComp/GSCART: três linhas codificadas nos GPIO36/39/34. Não são oito fios independentes. Limiar analógico inicial: 1650 mV, ajustável conforme o circuito.
- Somente central: nenhuma leitura de switch local. Continua coordenando os leitores.

Os digitais começam como `INPUT`, sem pull-up interno. Nível alto/baixo ativo é configurável por dispositivo; isso não altera o limite elétrico dos GPIOs. As linhas precisam de níveis de repouso definidos pelo circuito. Sinais fora da faixa do ESP devem ser adaptados antes do GPIO; um nome de modelo não torna uma linha de 5 V compatível. Não trate o terminal de qualquer LED como saída lógica universal.

O GComp/GSCART conserva o método da base: amostras de três bits em janelas de 200 ms; estados intermediários por três janelas consecutivas são tratados como ausência. Um código estático 000 é a primeira entrada, não ausência. Confirme o comportamento da revisão do seu switch antes de automatizar perfis.

A VGA é independente na leitura física e opcional. Seu índice lógico é a primeira posição depois das portas locais: SCART6 → entrada lógica 7/SVS107; SCART10 → entrada lógica 11/SVS111. Sem switch local, VGA → SVS101. Perfil 2 acrescenta 50 por padrão. Os números podem ser editados dentro da centena da central.

## Tela opcional — somente na central

Use OLED I²C SSD1306 128×64, endereço 0x3C. Com a alimentação desligada, conecte VCC ao 3V3, GND ao GND, SDA ao GPIO21 e SCL/SCK ao GPIO22. Confira a ordem escrita no módulo: a posição física pode variar. Alimente e habilite OLED nas configurações. Se não instalar tela, desabilite a opção.

Todos os módulos usam ESP32-WROOM-32 / DevKit de 4 MB. Os leitores adjacentes não inicializam OLED e não recebem ligações de tela; GPIO21/22 ficam sem uso nesta montagem. As entradas digitais não coincidem com a tela da central.

## HDMI5 no leitor ESP32

Utiliza as entradas digitais 1–5 (GPIO32,33,25,26,27). O modelo é escolhido na central, com a mesma firmware adjacente. A ligação aos indicadores do switch depende da eletrônica do equipamento; não há garantia de compatibilidade direta nem correção elétrica por software. Não transportar o mapa A0/D0 da edição antiga para o ESP32.
