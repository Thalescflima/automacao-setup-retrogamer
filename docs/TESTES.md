# Testes automatizados

No Windows, instale Python 3 e Node.js e abra TESTAR.cmd. Ele verifica a arquitetura de duas firmwares ESP32 com OLED apenas na central, a interface e compara os seis recursos embarcados com os arquivos editáveis. Não precisa de ESP conectado. Também é possível executar:

```sh
python tools/test.py --suite web
```

## Suíte completa de software

Instale g++ com C++17, Python 3, Node.js e os headers ArduinoJson 7.4.2. Defina ARDUINOJSON_INCLUDE apontando para a pasta src dessa biblioteca. Execute:

```sh
python tools/test.py --suite all
```

Executa também 29 verificações C++ da seleção, VGA, pausas, leitura, modelos, polaridade, associação, configuração e proteção de atualização. O workflow .github/workflows/check.yml prepara as dependências e executa tudo a cada push ou pull request. É necessário subir os arquivos para o GitHub; o CI não foi executado em uma conta nesta etapa.

Para conferir as duas imagens prontas, copie dist/ do pacote de firmwares para a raiz do código e acrescente --release. Isso verifica hashes, identificação de edição/papel e correspondência USB/OTA; não grava placas.

Cada execução cria um JSON independente em test-results/, com data UTC, hashes das fontes, resultado e itens não executados. Não confundir uma execução --suite web com a suíte completa. Falhas retornam código diferente de zero para o CI.

## Limites e bancada

Testes automatizados não garantem que tudo funciona fisicamente. Ainda exigem ESPs e switches: tensões/pinagem, partida e retomada Wi-Fi, ESP-NOW no canal doméstico, OTA após queda de energia, tela real e carregamento do preset no RetroTINK. Use placas de teste da edição genérica. Não atualizar os ESPs pessoais automaticamente.

## Alfa 3 — revisão dos sinais

A suíte exercita os GPIOs simulados de SCART6, SCART8, SCART10 e HDMI5 em nível ativo alto e baixo. São 2.752 combinações digitais, incluindo repouso, entradas individuais e ativações simultâneas. Para GComp e GSCART, percorre os oito códigos de cada modelo. Para cada máscara, confere a seleção e o número SVS dos dois perfis na central e em dois endereços de leitor. Verifica também a retenção e a expiração de pulsos VGA.

O projeto lê indicadores de seleção dos switches. AV, S-Video, YPbPr e RGBs são descrições de entrada. O simulador injeta níveis lógicos e amostras de tensão no código leitor. O rádio físico, os níveis reais nos conectores e o carregamento do preset pelo RetroTINK permanecem sem validação de bancada nesta edição.

A central descarta mensagens repetidas antes de atualizar o estado online e confere o perfil atual antes de transmitir um comando SVS enfileirado.

## Regressões da alfa 6

Execute `python tools/test.py --suite all --release` com dist extraído. A suíte verifica o papel 4, recusa imagens incompatíveis, simula login e testa cinco toques completos e dez transições de chave. O teste estrutural verifica a ligação entre o filtro e a rota OTA. Em bancada, valide chave inválida e válida, gravação da rede e reinício, envio de uma OTA a um leitor, dois nomes mDNS e ausência de reset após cinco toques. Confirme a imagem no RetroTINK e meça o sinal VGA antes da montagem.
