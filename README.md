# Automação Setup — edição genérica

Com esta automação, ligar o videogame também seleciona o perfil de imagem dele no **RetroTINK 4K**. O projeto usa um **ESP32** para acompanhar a entrada ativa de um switch **SCART**, como os da Otaku Games de 6 e 10 entradas, ou de um switch de **vídeo componente (YPbPr)**, como o GComp. O switch cuida da comutação do vídeo. A automação lê o indicador elétrico da porta selecionada e identifica o console que você cadastrou nela.

Por exemplo, você pode cadastrar um **Super Nintendo** na entrada 2 do SCART e um **PlayStation 2** na entrada 3 do GComp, cada um com seu próprio preset. Quando o GComp seleciona a entrada 3, a central mostra que o PlayStation 2 está ativo e envia ao RetroTINK o comando para carregar o preset correspondente do cartão SD. Assim, a troca de console também troca a configuração de imagem.

Você configura o setup pela **interface web da central**, no navegador do celular ou do computador. Nela, você escolhe o modelo de cada switch, dá nome e descrição às entradas, associa cada console ao número do preset e acompanha qual porta está ativa. Um switch pode ser lido diretamente pela central. Para acrescentar outro em um ponto diferente do setup, instale nele um ESP32 com a firmware de leitor e vincule-o pela interface. O leitor comunica as mudanças de entrada à central por **ESP-NOW**.

A **0.1.0-alpha.6** corrige a atualização dos leitores, separa a restauração de fábrica do botão e permite personalizar o acesso local. Mantém o recibo de transmissão do preset pela UART no campo `profileTx` da API de estado. Ele informa o módulo, a porta, o modo e o número SVS para o monitor de tela. Desde a alfa 4, o painel mostra as entradas do switch instalado. Quem usa VGA pode ativá-lo em Configurações e associar um preset a essa entrada independente. [Firmwares e guia de instalação](https://github.com/Thalescflima/automacao-setup-retrogamer/releases/tag/v0.1.0-alpha.6)

## Como a automação identifica o console

**Switches SCART da Otaku Games.** A edição oferece os modos `SCART6` e `SCART10` para os modelos automáticos de **6 e 10 entradas**. Eles são a referência do tutorial SCART. Nessa montagem, cada entrada tem um fio de detecção. Selecione o modelo em **Dispositivos** e confira na sua revisão da placa qual ponto muda de estado quando a entrada é selecionada. [Tutorial de solda SCART](docs/guias/02_Soldar_SCART.pdf) · [Modelos da Otaku Games](https://otaku-games.com/misc/rgb/scart-switches)

**Outros switches.** Para aproveitar o mesmo leitor, o sinal medido precisa identificar *qual* entrada foi selecionada. Um indicador de alimentação, por exemplo, tem o mesmo estado em todas as portas. Em um switch com um indicador por entrada, meça o ponto em relação ao GND com a porta selecionada e desmarcada. Com níveis estáveis e compatíveis com os GPIOs de 3,3 V, use o modo com a quantidade de entradas adequada e configure se a seleção é indicada por nível alto ou baixo. Uma saída de 5 V requer adaptação antes do GPIO. Se o equipamento codificar as portas de outra forma, pode ser necessário adaptar o circuito ou a leitura na firmware. [Mapa e modos de leitura](docs/PINAGEM.md)

O GComp e o gSCART têm modos próprios que leem três linhas codificadas. A opção `HDMI5` no leitor ESP32 é experimental. A edição genérica passou pelos testes de software e ainda aguarda validação em bancada. [Guia do GComp](docs/guias/03_GComp_ligacao_e_ajuste.pdf) · [Estado da validação](docs/VALIDACAO.md)

## Como nasceu

Sou Thales Câmara, entusiasta de videogames retrô. Eu queria ligar um console e ver o meu setup escolher sozinho o perfil certo no RetroTINK. Conseguia imaginar como tudo deveria funcionar, mas ainda não tinha o conhecimento de programação para construir essa automação sozinho.

Minha referência para começar foi o projeto **RT4k_HD15_serial_control**, de **svirant**. Ele mostrou como um Arduino pode usar a entrada selecionada em um switch para carregar o perfil correspondente no **RetroTINK 4K** por um comando serial. Foi essa ideia que eu quis levar para os ESP32 do meu setup. Também deixo meu agradecimento ao **Ludufri** pela inspiração no início do projeto. [Conheça o projeto de svirant](https://github.com/svirant/RT4k_HD15_serial_control).

Foi assim que comecei a trabalhar com **Vibe Code**: descrevi o que queria, trouxe as medições e os problemas do meu setup e fui ajustando a ideia em conversa com o **ChatGPT e o Codex, da OpenAI**. Essa colaboração me ajudou a tirar um sonho da cabeça e transformá-lo em algo que outras pessoas também podem montar e adaptar. Um amigo programador também colaborou revisando e alterando uma versão anterior da firmware do meu setup. Agradeço a ele e às comunidades que tornaram este projeto possível.

— Thales Câmara

## Adapte o projeto ao seu setup

Publiquei esta automação para que qualquer pessoa possa usar o que fiz como ponto de partida. Você pode copiar e editar o código e os guias, criar sua própria versão da firmware e publicar novos tutoriais, inclusive em vídeo. Se você adaptar a leitura para um switch diferente, por exemplo, um tutorial com o modelo da placa, os sinais que mediu e como testou a montagem pode ajudar a próxima pessoa que tiver o mesmo equipamento.

Minha recomendação é colar o link deste repositório na ferramenta de inteligência artificial de sua preferência e contar como é o seu setup. Diga quais switches e consoles você tem e o que gostaria que acontecesse ao ligar cada um. Você pode copiar o pedido abaixo e preencher os campos entre colchetes.

```text
Leia o projeto https://github.com/Thalescflima/automacao-setup-retrogamer
Meu switch é [marca, modelo e número de entradas]. Uso [consoles e equipamentos].
Quando eu ligar [console], quero que [resultado desejado].
Mostre o que já posso configurar pela interface web. Se for preciso adaptar a firmware ou a ligação, explique a mudança e como posso testá-la no meu setup.
```

Se a IA que você usa não abrir o link, envie o README e o guia do seu tipo de switch junto com o pedido.

Ao distribuir cópias ou partes substanciais do código ou da documentação original, mantenha o aviso de direitos autorais e o texto da licença MIT. Os materiais de terceiros seguem suas próprias licenças. [Licença do projeto](LICENSE) · [Materiais de terceiros](THIRD_PARTY.md)

## Monte a sua automação

1. Baixe o [pacote de firmwares da alfa 6](https://github.com/Thalescflima/automacao-setup-retrogamer/releases/download/v0.1.0-alpha.6/Automacao_Setup_Generica_Firmwares_0.1.0-alpha.6.zip) na [página da versão](https://github.com/Thalescflima/automacao-setup-retrogamer/releases/tag/v0.1.0-alpha.6).
2. **Antes de tirar a central do USB**, abra o monitor serial a 115200 baud e pressione EN. Guarde a chave de 32 caracteres para acessar o painel. Siga o [tutorial da central e do leitor](docs/guias/01_Central_e_leitor.pdf).
3. Consulte o tutorial de ligação do seu switch: [SCART](docs/guias/02_Soldar_SCART.pdf) ou [GComp](docs/guias/03_GComp_ligacao_e_ajuste.pdf).

Esta alfa foi compilada para duas placas ESP32 e validada por simulação. A edição genérica ainda não foi ensaiada em bancada. Consulte o [relatório dos testes](docs/VALIDACAO.md) e os [créditos do projeto](CREDITOS.md).

## Atualização e acesso na alfa 6

Exporte o backup. Atualize primeiro a central pelo painel antigo com `Central_Generica.app.bin`. Recarregue a página e entre com a chave obtida por USB. Só depois envie `Leitor_Generico.ota.bin` para cada leitor genérico vinculado e online. Um leitor com suporte remoto já instalado dispensa nova gravação USB. Reserve os arquivos `.usb.bin` para instalação completa, pois substituem os dados da placa.

- A chave da central permanece entre reinícios. Para recuperá-la, abra a serial e pressione EN novamente. A restauração de fábrica gera outra chave. Guarde-a fora de fotos, logs compartilhados e issues.
- Em **Rede e acesso > Acesso local e tipo de botão**, defina o nome e a senha do Wi-Fi de recuperação e o nome antes de `.local`. Use nomes diferentes para duas centrais. Salvar reinicia a placa. Alterar o endereço pode exigir ajustar integrações que buscam o nome original. Esses dados ficam na placa e fora do backup de perfis.
- O GPIO18 continua opcional. Ao migrar com chave de trava, selecione **Chave com trava** antes de usá-la. O padrão é **Pulso**. A restauração exige a confirmação `RESTAURAR` pelo painel.
- Use rede privada confiável. Troque a senha de recuperação padrão. A página usa HTTP local, sem criptografia de transporte. A leitura de configuração e estado continua disponível para o monitor na LAN. A chave libera escritas, busca de redes e atualizações. Evite expor a central à internet.

Consulte a [ligação HD-15, os arquivos SVS e o circuito VGA](docs/PINAGEM.md).

## O que está incluído

- Central ESP32 com interface web incorporada na própria firmware.
- Um leitor ESP32 genérico. O tipo de switch é definido pela central, sem recompilar para SCART6, SCART8, SCART10, GComp ou GSCART.
- Central sem entradas locais ou com qualquer um desses modelos. HDMI5 utiliza o mesmo leitor ESP32 e é experimental.
- Descoberta dos leitores, associação explícita pela interface, estados por porta e atualização dos leitores pela central.
- Dois perfis globais, pausa por módulo/entrada, exclusão com observação, cascata, exportação/importação de configuração e exportação CSV dos códigos SVS.
- OLED opcional somente na central; leitores adjacentes sem tela. Botão físico opcional, VGA local opcional e indicação da entrada ativa.
- **Configurações → Alterar nome da automação**. O nome inicial é **Thales Câmara**; o usuário pode substituí-lo por até 60 caracteres. O nome aparece no título, cabeçalho, monograma e OLED e é incluído nos backups. O crédito de autoria no rodapé é independente do nome do setup.

## Experimente a interface antes de instalar

Com o código do repositório e o Node.js instalado, execute `node Web/preview.cjs` na pasta do projeto. Abra `http://127.0.0.1:8780` no navegador. A prévia simula a central e guarda as escolhas no próprio navegador.

## Começar

1. Leia [o mapa de ligação](docs/PINAGEM.md) e escolha o hardware compatível.
2. Instale a imagem **Central_Generica** em um ESP32-WROOM-32 com Flash de 4 MB.
3. Anote a chave impressa pela central na serial USB (115200 baud, pressione EN). Conecte ao Wi-Fi `Automacao-Setup`, senha `Setup1234`, e abra `http://192.168.4.1`. Entre com a chave.
4. Em Dispositivos, configure a central: somente coordenadora, SCART6/8/10, GComp ou GSCART. O VGA da central fica desligado por padrão. Para usar o GPIO16, abra **Configurações → Entrada VGA independente → Configurar VGA**, marque **Ativar entrada VGA** e salve. A entrada aparece separadamente no painel e no menu. Desativá-la guarda o perfil VGA para a próxima ativação.
5. Em Configurações, busque e selecione sua rede doméstica. O acesso passa a ser `http://automacao-setup.local`; o ponto de acesso próprio desliga ao conectar e retorna se a rede ficar indisponível.
6. Instale **Leitor_Generico** em outro ESP32. Em Dispositivos → Leitores encontrados, clique em Vincular e selecione o tipo de switch. É possível usar um dispositivo previamente cadastrado ou criar um novo. O identificador aparece para distinguir placas, mas não precisa ser digitado.
7. Cadastre os consoles e crie os arquivos de preset correspondentes no cartão do RetroTINK.

O nome da automação não muda SSID, senha nem endereço de rede. Eles permanecem estáveis para facilitar acesso e recuperação.

## Arquivos e publicação

- `Firmware/`: central ESP32 e leitor ESP32 compartilhando regras e modelos.
- `Web/`: prévia local, interface embarcada e testes JavaScript.
- `Tests/`: testes de leitura, associação, configuração e atualização; o hardware é simulado nesses testes.
- `tools/`: compilação reproduzível, incorporação da interface e gravação USB.

As imagens USB e OTA ficam no pacote separado de firmwares. Não envie ambientes de compilação, discos de máquina virtual, diagnósticos pessoais ou credenciais ao GitHub. Consulte [o guia de compilação](docs/COMPILAR.md), [o guia de publicação](docs/GITHUB.md) e [o estado da validação](docs/VALIDACAO.md).

## Limites desta versão

Esta edição genérica é uma versão alfa: testes de software não substituem o teste da nova pinagem e da associação no equipamento. A instalação pessoal validou parte da base anterior, mas não valida automaticamente esta edição. Nenhuma placa pessoal foi atualizada para produzi-la.

A edição usa grupo de rádio, área de preferências, esquema de backup e identificação de OTA próprios. Ela não se associa aos leitores pessoais antigos; central e leitores devem usar a mesma edição. Os protocolos são locais e sem criptografia de transporte: os identificadores e CRC não constituem autenticação criptográfica.

Os catálogos mantêm nomes de consoles e ícones genéricos; logos comerciais não são redistribuídas neste pacote. Recursos SVG e bitmaps próprios podem ser incorporados por quem tiver os direitos necessários. As funções de catálogo e os espaços de imagem permanecem disponíveis.

Código do projeto sob [licença MIT](LICENSE). Dependências de terceiros mantêm suas licenças próprias; consulte [THIRD_PARTY.md](THIRD_PARTY.md).

## Continuidade e testes

Esta edição tem [contexto próprio](Historico/CONTEXTO.md) e [histórico de alterações](Historico/ALTERACOES.md). Para executar a validação automatizada, consulte [TESTES.md](docs/TESTES.md). No Windows, TESTAR.cmd executa as verificações Web e gera relatório; o CI executa também os testes C++.
