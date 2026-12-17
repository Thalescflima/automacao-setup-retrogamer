# Registro de alterações

## 0.1.0-alpha.6 — 17/12/2026

- Central e leitor ESP32 genéricos. Correção da verificação do papel 4 na OTA e do nome SCART10 no log.
- Botão de pulso ou chave com trava. Restauração de fábrica exclusivamente pela interface autenticada.
- Chave individual pela serial USB a 115200 baud. Rede de recuperação e nome mDNS configuráveis. Leitura pública local preservada para o monitor.
- Guias para VGA, HD-15 e perfis SVS. Nome padrão Thales Câmara mantido e editável.
- Agradecemos a [@lucaslealdev](https://github.com/lucaslealdev) pela revisão na [issue 1](https://github.com/Thalescflima/automacao-setup-retrogamer/issues/1). Validação física pendente.


## 0.1.0-alpha.5

A central publica o recibo de transmissão serial em `GET /api/status`, no campo `profileTx`. O indicador `sent` vincula módulo, porta, modo e número de preset à transmissão concluída pela UART. O protocolo do leitor permanece compatível com a alfa 4. A confirmação de carregamento do preset dentro do RetroTINK requer retorno do equipamento.

## 0.1.0-alpha.4 — VGA opcional na central

O VGA vem desativado em instalações novas. Para usá-lo, abra **Configurações → Entrada VGA independente**, habilite a entrada e salve. O painel e o menu passam a exibi-la separadamente. Desativá-la guarda o console e seus presets para a próxima ativação. A contagem do switch continua correspondendo às entradas físicas do modelo. Quem já usava VGA mantém a escolha ao atualizar pela interface.

## 0.1.0-alpha.1

- Edição genérica independente, sem modificar a instalação pessoal.
- Central com modelo local selecionável, inclusive sem entradas; leitor ESP32 com tipo de switch configurado pela central.
- Descoberta e vínculo explícito de leitores pela interface, incluindo substituição de placas mantendo o cadastro de portas.
- Botão Alterar nome da automação, padrão Thales Câmara, persistente na configuração, no backup e no OLED.
- Pinagem padrão sem conflito entre dez entradas digitais, OLED, TX, botão e VGA opcional.
- Esquema de configuração v2, grupo de rádio e marcador OTA próprios.
- Recursos Web incorporados; instalação da interface não exige uma segunda imagem de filesystem.
- Ícones e catálogo genéricos para a distribuição inicial, sem logos comerciais.
- Suporte HDMI identificado como experimental; não anuncia solução elétrica para as linhas dos LEDs.

## 0.1.0-alpha.2

Somente ESP32: duas firmwares (central e leitor genérico). OLED opcional exclusivo da central. Removidos alvo, descoberta e OTA ESP8266. HDMI5 utiliza o leitor ESP32.

## Alfa 3 — revisão dos sinais

A suíte exercita os GPIOs simulados de SCART6, SCART8, SCART10 e HDMI5 em nível ativo alto e baixo. São 2.752 combinações digitais, incluindo repouso, entradas individuais e ativações simultâneas. Para GComp e GSCART, percorre os oito códigos de cada modelo. Para cada máscara, confere a seleção e o número SVS dos dois perfis na central e em dois endereços de leitor. Verifica também a retenção e a expiração de pulsos VGA.

O projeto lê indicadores de seleção dos switches. AV, S-Video, YPbPr e RGBs são descrições de entrada. O simulador injeta níveis lógicos e amostras de tensão no código leitor. O rádio físico, os níveis reais nos conectores e o carregamento do preset pelo RetroTINK permanecem sem validação de bancada nesta edição.

A central descarta mensagens repetidas antes de atualizar o estado online e confere o perfil atual antes de transmitir um comando SVS enfileirado.
