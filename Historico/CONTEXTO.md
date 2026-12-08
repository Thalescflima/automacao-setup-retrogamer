# Edição genérica — contexto exclusivo

Projeto paralelo de código aberto, versão 0.1.0-alpha.3. Fonte de desenvolvimento nesta pasta; entrega limpa em Repositorio_GitHub. Não usar os mapas específicos do setup pessoal.

- Central ESP32 e leitor adjacente ESP32 configuráveis pela web, ESP-NOW e OTA; HDMI5 experimental no mesmo leitor ESP32. OLED opcional exclusivamente na central.
- Nome padrão Thales Câmara, editável em Configurações, persistido e incluído no backup.
- Identificação de rádio, NVS, backup e OTA separada da edição pessoal.
- Pinagem genérica em docs/PINAGEM.md. Não instalar sobre a montagem pessoal sem revisar os fios.
- Compiladas duas imagens; 29 verificações C++ e 11 JavaScript passaram na produção inicial.
- Sem publicação no GitHub e sem gravação física desta edição. Wi-Fi/ESP-NOW/OTA reais e leitura elétrica ainda exigem bancada.
- Logos comerciais não são redistribuídas. Licença MIT para o código próprio.

Registre mudanças em ALTERACOES.md. Registre execuções de teste com data e hash das fontes. Relatórios novos não substituem a evidência de compilação nem transformam um teste simulado em teste físico.
