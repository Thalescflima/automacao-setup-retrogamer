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

## Botão e VGA da central

Com a alimentação desligada, ligue o contato seco entre GPIO18 e GND. A entrada usa pull-up interno. Habilite o botão em OLED e perfis. Em Rede e acesso, escolha **Pulso** para alternar uma vez ao apertar ou **Chave com trava** para alternar em cada mudança de posição. A soltura em modo pulso é ignorada. A restauração exige o painel e a palavra RESTAURAR.

Para VGA, use **Configurações > Entrada VGA independente > Configurar VGA > Ativar entrada VGA** e salve. O GPIO16 recebe somente presença ativa em alto. Prefira a saída lógica de presença do circuito. Pulsos breves podem escapar da amostragem. O último nível alto mantém a detecção por 200 ms. Não use linhas de cor, alimentação do conector nem a saída TX do RetroTINK.

| Saída de presença identificada | Ligação ao GPIO16 |
|---|---|
| Digital 0 / 3,3 V com repouso definido | Sinal direto e GND comum |
| Digital 0 / 5 V regulados | Saída para resistor de 10 kΩ, junção no GPIO16 e resistor de 15 kΩ da junção ao GND comum |

O divisor entrega 3,0 V com 5,0 V na origem. Com o ESP desconectado, confirme a tensão da junção nos dois estados e os picos com osciloscópio. Para 3,3 V de alimentação, procure baixo até 0,825 V e alto de pelo menos 2,475 V, limitado a 3,3 V no projeto. Não use esse divisor em saída de 3,3 V. Consulte os [níveis elétricos da Espressif](https://documentation.espressif.com/ESP32_datasheet_en.pdf).

## RetroTINK 4K com controle serial HD-15

1. Desligue os equipamentos. Use um adaptador HD-15 identificado por números. Confira continuidade, pois o lado das soldas espelha a frente. Ligue TX2/GPIO17 da central ao **pino 15 (RX)** e GND ao terra de sinal identificado no adaptador. Deixe o pino 12 (TX do RT4K) e o RX do ESP livres. Use UART TTL 3,3 V, 9600 8N1. Evite ligar outra fonte de dados ao pino 15, inclusive DDC de um cabo VGA.
2. Ajuste a imagem no RetroTINK e salve o perfil pelo próprio aparelho. No cartão do RetroTINK, copie o arquivo para `profile/svs/S101_SNES.rt4` se o painel indica SVS 101. Use a numeração completa mostrada no painel. A fórmula é 100 vezes o ID do módulo mais o número local do modo. O módulo 2 com número 1 usa S201. Mantenha só um arquivo por número e confira a extensão.
3. Recoloque o cartão e habilite **Auto Load SVS** no menu de perfis do aparelho compatível. Selecione a entrada, confirme o número e observe a imagem. A central envia `SVS NEW INPUT=101` e depois `SVS CURRENT INPUT=101`. O recibo indica transmissão pela UART. Confira a aplicação no RetroTINK.
4. Se o perfil falhar, confira a entrada, o modo ativo, o nome do arquivo e o pino 15. Para dois modos de imagem, prepare um arquivo por número enviado.

Referências de [controle serial](https://retrotink-llc.github.io/firmware/4k-experimental.html), [perfis SVS](https://consolemods.org/wiki/RetroTINK-4K) e [projeto de svirant](https://github.com/svirant/RT4k_HD15_serial_control).
