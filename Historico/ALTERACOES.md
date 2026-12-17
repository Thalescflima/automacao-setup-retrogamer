# Alterações — edição genérica

## 0.1.0-alpha.6 — 17/12/2026

- Central e leitor ESP32 genéricos. Correção da verificação do papel 4 na OTA e do nome SCART10 no log.
- Botão de pulso ou chave com trava. Restauração de fábrica exclusivamente pela interface autenticada.
- Chave individual pela serial USB a 115200 baud. Rede de recuperação e nome mDNS configuráveis. Leitura pública local preservada para o monitor.
- Guias para VGA, HD-15 e perfis SVS. Nome padrão Thales Câmara mantido e editável.
- Agradecemos a [@lucaslealdev](https://github.com/lucaslealdev) pela revisão na [issue 1](https://github.com/Thalescflima/automacao-setup-retrogamer/issues/1). Validação física pendente.


## 2026-12-10 — recibo de transmissão

A central publica o recibo de transmissão serial em `GET /api/status`, no campo `profileTx`. O indicador `sent` vincula módulo, porta, modo e número de preset à transmissão concluída pela UART. O protocolo do leitor permanece compatível com a alfa 4. A confirmação de carregamento do preset dentro do RetroTINK requer retorno do equipamento.

## 2026-12-07 — base alfa

Criadas central/leitor configuráveis, nome editável, isolamento da edição, fontes para GitHub e imagens compiladas. Testes iniciais: 33 C++ e 11 JavaScript. Validação física pendente.

## 2026-12-07 — continuidade e testes executáveis

Separados os contextos pessoal e genérico. Adicionada rotina de testes com relatórios por execução, conferência da interface embarcada e verificação das imagens opcionais. CI executa testes a cada push/pull request; ainda não executado no GitHub. Nenhuma alteração funcional nas firmwares compiladas nesta etapa.

Verificação executada nesta etapa: 11 testes Web, 6 recursos embarcados e integridade das 3 imagens passaram; uma imagem corrompida em cópia temporária foi recusada. A rotina foi executada também a partir da pasta limpa. Os 33 testes C++ permanecem os aprovados na compilação anterior, sem mudanças nas fontes de firmware. Relatórios locais em test-results/.

## 2026-12-07 — alfa 2: somente ESP32

Decisão do usuário: exatamente duas firmwares, central e adjacente, ambas ESP32-WROOM-32. Somente a central suporta tela OLED opcional. Removidos descoberta e alvo de atualização ESP8266 da edição atual. Fontes/entregas anteriores guardadas apenas no arquivo local de desenvolvimento, fora do pacote GitHub. HDMI5 permanece opção de switch no leitor ESP32. Pinagem e guia de OLED atualizados.

Validação final alfa 2: central e adjacente ESP32 recompiladas, 28 verificações C++ e 11 JavaScript aprovadas, arquitetura sem OLED no leitor e integridade de duas imagens USB/OTA conferidas. Fontes pessoais inalteradas; sem gravação física.

## Alfa 3 — revisão dos sinais

A suíte exercita os GPIOs simulados de SCART6, SCART8, SCART10 e HDMI5 em nível ativo alto e baixo. São 2.752 combinações digitais, incluindo repouso, entradas individuais e ativações simultâneas. Para GComp e GSCART, percorre os oito códigos de cada modelo. Para cada máscara, confere a seleção e o número SVS dos dois perfis na central e em dois endereços de leitor. Verifica também a retenção e a expiração de pulsos VGA.

O projeto lê indicadores de seleção dos switches. AV, S-Video, YPbPr e RGBs são descrições de entrada. O simulador injeta níveis lógicos e amostras de tensão no código leitor. O rádio físico, os níveis reais nos conectores e o carregamento do preset pelo RetroTINK permanecem sem validação de bancada nesta edição.

A central descarta mensagens repetidas antes de atualizar o estado online e confere o perfil atual antes de transmitir um comando SVS enfileirado.

## 2026-12-08 — primeira publicação pública

Thales Câmara publicou a edição genérica com as duas firmwares ESP32, os três tutoriais de instalação em PDF e os créditos de desenvolvimento. A [primeira execução dos testes no GitHub Actions](https://github.com/Thalescflima/automacao-setup-retrogamer/actions/runs/48168119170) passou. A validação em bancada continua pendente.

## 2026-12-08 — referências de origem e distribuição

O README e os créditos identificam o projeto de svirant, o suporte a perfis do RetroTINK 4K e a inspiração de Ludufri. O link de instalação no README aponta para o pacote das duas firmwares em Releases.

## 2026-12-08 — equipamentos de referência e guia da primeira release

O README identifica os switches SCART de seis e dez entradas da Otaku Games e explica como avaliar os sinais de seleção de outros equipamentos. As notas da alfa 3 descrevem as placas compatíveis, os arquivos USB e de atualização e o percurso da primeira instalação.

## 2026-12-08 — apresentação do projeto

A abertura do README explica a detecção em switches SCART e de vídeo componente, a associação de portas e presets pela interface web e o uso de leitores ESP32 remotos.

## 2026-12-08 — convite à personalização

O README convida a comunidade a adaptar o código e os guias, publicar novos tutoriais e usar o repositório como referência em uma conversa com IA sobre a própria montagem.

## 2026-12-09 — VGA opcional na central

O controle da entrada VGA passou para Configurações. Desativá-la oculta o item do menu e o cartão de conexão independente, preserva o perfil VGA e mantém as portas do switch. A contagem de entradas da central usa o modelo selecionado.
