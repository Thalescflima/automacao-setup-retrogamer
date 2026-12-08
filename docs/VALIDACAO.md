# Validação da edição genérica 0.1.0-alpha.3

- Central ESP32 e leitor ESP32: compilados no ambiente Linux local com as versões documentadas.
- 29 verificações C++ passaram: leitura de entradas, modelos, polaridade, vínculo, configuração real, seleção e isolamento da edição OTA, retransmissão/cancelamento e integridade de atualização.
- 11 testes JavaScript passaram: nome padrão e editável, persistência, escape de texto, modelos locais, VGA opcional, troca de tipo de leitor e validação de backup/SVS.
- Prévia testada no navegador: alteração para Sala Retrô, recarga com nome mantido, central SCART10 com dez entradas e VGA separada, nome no OLED simulado e retorno ao nome padrão Thales Câmara.
- Matriz de sinais: 2.752 estados digitais, 16 códigos GComp/GSCART, escolha de preset nos dois perfis, expiração VGA e descarte de pacote repetido de leitor offline.
- Recursos comprimidos da firmware comparados byte a byte com as fontes Web.
- Fontes da instalação pessoal comparadas com o início do trabalho: inalteradas. Nenhum ESP foi regravado nesta etapa.
- Scripts Python verificados e imagens USB conferidas por SHA-256, sem abrir portas seriais.

A [primeira execução do GitHub Actions](https://github.com/Thalescflima/automacao-setup-retrogamer/actions/runs/48168119170) passou em 8 de dezembro de 2026.

## Pendente no equipamento

Gravação em placas de teste, primeiro acesso Wi-Fi e persistência após desligar, descoberta/associação real dos leitores genéricos, pinagem nova, leitura dos modelos em switches físicos, OLED físico com nome personalizado, seleção SVS real e OTA desta edição no ESP32.

Os testes de software não tornam a montagem HDMI dos LEDs eletricamente validada. O suporte HDMI continua experimental. Esta distribuição é uma alfa para revisão e bancada.
