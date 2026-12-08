# Créditos

## Origens do desenvolvimento

- **svirant** publicou o projeto que serviu de ponto de partida para esta automação. Seus exemplos com Arduino mostram como ler switches, entre eles o gSCART e o gComp, e pedir ao RetroTINK 4K que carregue o perfil da entrada selecionada. [RT4k_HD15_serial_control](https://github.com/svirant/RT4k_HD15_serial_control).
- **Equipe RetroTINK** desenvolveu o RetroTINK 4K e o suporte ao carregamento de perfis por comandos seriais SVS. Esse recurso é a base da integração entre a central ESP32 e o aparelho. [Notas oficiais da firmware do RetroTINK 4K](https://github.com/RetroTINK-LLC/firmware/blob/main/4k.md).
- **Ludufri** foi uma das referências de Thales no início do projeto. Fica aqui o agradecimento pela inspiração.

## Desenvolvimento da automação ESP32

**Thales Câmara** criou o conceito, definiu o comportamento da automação e os requisitos da interface, montou o setup pessoal e relatou os resultados de uso que orientaram o desenvolvimento. A edição genérica nasceu para que outras pessoas possam construir a própria montagem.

**ChatGPT e Codex (OpenAI)** participaram como ferramentas de IA no processo de Vibe Code, apoiando implementação, revisão, elaboração de testes e documentação.

Agradecimento ao amigo programador de Thales que contribuiu com mudanças na firmware pessoal durante o desenvolvimento. A edição pública deriva desse trabalho e das decisões de montagem de Thales.

## Projetos que deram suporte ao desenvolvimento

- [Espressif Systems e colaboradores](https://github.com/espressif/arduino-esp32) pelo suporte Arduino ao ESP32, ESP-IDF, ESP-NOW e pelo [esptool](https://github.com/espressif/esptool).
- [Arduino e colaboradores](https://github.com/arduino/arduino-cli) pelo Arduino CLI e pelo ecossistema de compilação.
- [Benoît Blanchon e colaboradores](https://github.com/bblanchon/ArduinoJson) pela biblioteca ArduinoJson.
- [Adafruit Industries e colaboradores](https://github.com/adafruit/Adafruit_SSD1306) pelo suporte ao OLED SSD1306, [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library) e [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO).
- [LittleFS e colaboradores](https://github.com/littlefs-project/littlefs) pelo sistema de arquivos usado para a configuração.

As bibliotecas e ferramentas mantêm suas licenças. Veja [THIRD_PARTY.md](THIRD_PARTY.md) e a [licença do projeto](LICENSE).
