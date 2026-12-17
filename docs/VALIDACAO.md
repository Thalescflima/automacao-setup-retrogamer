# Validação da edição genérica 0.1.0-alpha.6

Firmware compilada para ESP32 de 4 MB com Arduino ESP32 3.3.12. Central com 1.144.968 bytes e leitor com 907.740 bytes de aplicação. Veja a [execução de testes do commit](https://github.com/Thalescflima/automacao-setup-retrogamer/actions) e os hashes dos binários em dist/manifest.json no pacote. A suíte cobre a lógica por simulação. A gravação USB, OTA real, rádio, proteção do painel na placa e ligações elétricas aguardam bancada.

## Histórico da alfa 4

- Central ESP32 e leitor ESP32: compilados no ambiente Linux local com as versões documentadas.
- 29 verificações C++ passaram: leitura de entradas, modelos, polaridade, vínculo, configuração real, seleção e isolamento da edição OTA, retransmissão/cancelamento e integridade de atualização.
- 14 testes JavaScript passaram. Os casos de VGA cobrem a gravação pela interface, a visibilidade no menu e no painel, o acesso direto, a contagem das entradas SCART e a recuperação do perfil ao reativar.
- Na prévia da alfa 4, a central SCART10 exibiu dez entradas com o VGA desativado. Após salvar e recarregar, o painel e o menu mantiveram o VGA oculto.
- Matriz de sinais: 2.752 estados digitais, 16 códigos GComp/GSCART, escolha de preset nos dois perfis, expiração VGA e descarte de pacote repetido de leitor offline.
- Recursos comprimidos da firmware comparados byte a byte com as fontes Web.
- Fontes da instalação pessoal comparadas com o início do trabalho: inalteradas. Nenhum ESP foi regravado nesta etapa.
- Scripts Python verificados e imagens USB conferidas por SHA-256, sem abrir portas seriais.

A [primeira execução do GitHub Actions](https://github.com/Thalescflima/automacao-setup-retrogamer/actions/runs/48168119170) passou em 8 de dezembro de 2026.

## Pendente no equipamento

Gravação em placas de teste, primeiro acesso Wi-Fi e persistência após desligar, descoberta/associação real dos leitores genéricos, pinagem nova, leitura dos modelos em switches físicos, OLED físico com nome personalizado, seleção SVS real e OTA desta edição no ESP32.

Os testes de software não tornam a montagem HDMI dos LEDs eletricamente validada. O suporte HDMI continua experimental. Esta distribuição é uma alfa para revisão e bancada.
