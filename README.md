# Automação Setup — edição genérica

Primeira edição de desenvolvimento, **0.1.0-alpha.3**, para montar uma automação local de consoles com ESP32, ESP-NOW e RetroTINK 4K. É uma edição paralela: não utiliza os vínculos, a pinagem específica ou os backups da instalação pessoal do autor.

## Como a automação identifica o console

Quando você liga um console, o switch seleciona a entrada dele. A automação lê o sinal elétrico que indica essa seleção. Se o switch estiver ligado à própria central, ela faz a leitura. Se estiver em outro ponto do setup, um segundo ESP32 com a firmware de leitor envia a entrada ativa à central por ESP-NOW. Você associa cada entrada a um console e a um número de preset na interface web. A central envia esse número por serial ao RetroTINK 4K, que carrega o preset correspondente do cartão SD.

**Switches SCART da Otaku Games.** A edição oferece os modos `SCART6` e `SCART10` para os modelos automáticos de **6 e 10 entradas**. Eles são a referência do tutorial SCART. Nessa montagem, cada entrada tem um fio de detecção. Selecione o modelo em **Dispositivos** e confira na sua revisão da placa qual ponto muda de estado quando a entrada é selecionada. [Tutorial de solda SCART](docs/guias/02_Soldar_SCART.pdf) · [Modelos da Otaku Games](https://otaku-games.com/misc/rgb/scart-switches)

**Outros switches.** Para aproveitar o mesmo leitor, o sinal medido precisa identificar *qual* entrada foi selecionada. Um indicador de alimentação, por exemplo, tem o mesmo estado em todas as portas. Em um switch com um indicador por entrada, meça o ponto em relação ao GND com a porta selecionada e desmarcada. Com níveis estáveis e compatíveis com os GPIOs de 3,3 V, use o modo com a quantidade de entradas adequada e configure se a seleção é indicada por nível alto ou baixo. Uma saída de 5 V requer adaptação antes do GPIO. Se o equipamento codificar as portas de outra forma, pode ser necessário adaptar o circuito ou a leitura na firmware. [Mapa e modos de leitura](docs/PINAGEM.md)

O GComp e o gSCART têm modos próprios que leem três linhas codificadas. A opção `HDMI5` no leitor ESP32 é experimental. A edição genérica passou pelos testes de software e ainda aguarda validação em bancada. [Guia do GComp](docs/guias/03_GComp_ligacao_e_ajuste.pdf) · [Estado da validação](docs/VALIDACAO.md)

## Como nasceu

Sou Thales Câmara, entusiasta de videogames retrô. Eu queria ligar um console e ver o meu setup escolher sozinho o perfil certo no RetroTINK. Conseguia imaginar como tudo deveria funcionar, mas ainda não tinha o conhecimento de programação para construir essa automação sozinho.

Minha referência para começar foi o projeto **RT4k_HD15_serial_control**, de **svirant**. Ele mostrou como um Arduino pode usar a entrada selecionada em um switch para carregar o perfil correspondente no **RetroTINK 4K** por um comando serial. Foi essa ideia que eu quis levar para os ESP32 do meu setup. Também deixo meu agradecimento ao **Ludufri** pela inspiração no início do projeto. [Conheça o projeto de svirant](https://github.com/svirant/RT4k_HD15_serial_control).

Foi assim que comecei a trabalhar com **Vibe Code**: descrevi o que queria, trouxe as medições e os problemas do meu setup e fui ajustando a ideia em conversa com o **ChatGPT e o Codex, da OpenAI**. Essa colaboração me ajudou a tirar um sonho da cabeça e transformá-lo em algo que outras pessoas também podem montar e adaptar. Um amigo programador também colaborou revisando e alterando uma versão anterior da firmware do meu setup. Agradeço a ele e às comunidades que tornaram este projeto possível.

— Thales Câmara

## Monte a sua automação

1. Baixe o [pacote de firmwares da alfa 3](https://github.com/Thalescflima/automacao-setup-retrogamer/releases/download/v0.1.0-alpha.3/Automacao_Setup_Generica_Firmwares_0.1.0-alpha.3.zip) na [página da versão](https://github.com/Thalescflima/automacao-setup-retrogamer/releases/tag/v0.1.0-alpha.3).
2. Siga o [tutorial da central e do leitor](docs/guias/01_Central_e_leitor.pdf).
3. Consulte o tutorial de ligação do seu switch: [SCART](docs/guias/02_Soldar_SCART.pdf) ou [GComp](docs/guias/03_GComp_ligacao_e_ajuste.pdf).

Esta alfa foi compilada para duas placas ESP32 e validada por simulação. A edição genérica ainda não foi ensaiada em bancada. Consulte o [relatório dos testes](docs/VALIDACAO.md) e os [créditos do projeto](CREDITOS.md).

## O que está incluído

- Central ESP32 com interface web incorporada na própria firmware.
- Um leitor ESP32 genérico. O tipo de switch é definido pela central, sem recompilar para SCART6, SCART8, SCART10, GComp ou GSCART.
- Central sem entradas locais ou com qualquer um desses modelos. HDMI5 utiliza o mesmo leitor ESP32 e é experimental.
- Descoberta dos leitores, associação explícita pela interface, estados por porta e atualização dos leitores pela central.
- Dois perfis globais, pausa por módulo/entrada, exclusão com observação, cascata, exportação/importação de configuração e exportação CSV dos códigos SVS.
- OLED opcional somente na central; leitores adjacentes sem tela. Botão físico opcional, VGA local opcional e indicação da entrada ativa.
- **Configurações → Alterar nome da automação**. O nome inicial é **Thales Câmara**; o usuário pode substituí-lo por até 60 caracteres. O nome aparece no título, cabeçalho, monograma e OLED e é incluído nos backups. O crédito de autoria no rodapé é independente do nome do setup.

## Começar

1. Leia [o mapa de ligação](docs/PINAGEM.md) e escolha o hardware compatível.
2. Instale a imagem **Central_Generica** em um ESP32-WROOM-32 com Flash de 4 MB.
3. Conecte ao Wi-Fi `Automacao-Setup`, senha `Setup1234`, e abra `http://192.168.4.1`.
4. Em Dispositivos, configure a central: somente coordenadora, SCART6/8/10, GComp ou GSCART. Habilite VGA separada apenas se instalada.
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
