# Compilar e testar

Requisitos: Python 3.10+, Node.js 20+, Arduino CLI e compilador C++17 para testes nativos.

Versões usadas no ambiente local: Arduino CLI 1.2.0; core ESP32 3.3.12; ArduinoJson 7.4.2; Adafruit SSD1306 2.5.15; Adafruit GFX 1.13.0; Adafruit BusIO 1.17.4.


Exemplo após instalar Arduino CLI:

```sh
arduino-cli core update-index
arduino-cli core install esp32:esp32@3.3.12
arduino-cli lib install "ArduinoJson@7.4.2" "Adafruit SSD1306@2.5.15" "Adafruit GFX Library@1.13.0" "Adafruit BusIO@1.17.4"
python tools/build.py --target esp32
node Web/test-generic.cjs
```


`tools/build.py` incorpora os recursos Web comprimidos na aplicação e produz os esboços em pasta temporária. A saída fica em `dist/`. Os binários OTA recebem o marcador de edição e função; nunca renomeie um binário pessoal como se fosse genérico.

## Gravar por USB

Instale o gravador oficial: `python -m pip install esptool==5.3.1`.

Use `python tools/flash.py --target central --port COM4` ou `--target reader`. Confira qual placa está no USB; o script identifica chip e Flash antes da gravação e compara os bytes após escrever. Os GPIOs devem estar ligados conforme o mapa desta edição.

A imagem inicial ESP32 é de 4 MB e instala também a tabela de partições e os dados iniciais; substitui as configurações existentes da placa escolhida. Para atualizar preservando configurações já genéricas, use a imagem `.app.bin` da central ou `.ota.bin` do leitor pela interface correspondente.

## Testes

Os testes nativos substituem GPIO, clock, rádio e Flash por simulações e exercitam o código C++ real de leitura, vínculo e atualização. O teste do validador usa os headers do ArduinoJson 7.4.2. Consulte `tools/test_native.sh`.

A prévia Web não controla nenhum ESP: execute `node Web/preview.cjs` e abra o endereço anunciado. Ela guarda as configurações apenas no navegador, em uma chave independente da prévia pessoal.

Há somente dois alvos: central e reader. Ambos usam ESP32. A integração OLED existe somente na central; consulte PINAGEM.md.
