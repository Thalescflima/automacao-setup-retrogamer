# Publicar no seu GitHub

1. Crie uma conta no GitHub, se necessário, e um repositório vazio para o projeto. Comece privado durante a revisão.
2. Extraia o ZIP de código-fonte preparado para publicação. Ele contém somente o projeto, sem ambiente local de compilação ou diagnósticos pessoais.
3. Na página do repositório, use Add file → Upload files para enviar o conteúdo extraído. Outra opção é usar Git/GitHub Desktop para registrar o primeiro commit e enviar à sua conta.
4. Na seção Releases, crie uma versão `v0.1.0-alpha.4` e anexe o pacote de firmwares e o arquivo de hashes. Informe as placas suportadas e que ainda falta validação física da edição genérica.
5. Compartilhe o link do repositório com colaboradores. Antes de torná-lo público, confira README, licença, ausência de credenciais e estado dos testes.

No repositório ficam as fontes e instruções. As imagens prontas ficam nas Releases. Nunca envie discos `.qcow2`, instaladores de SDK, `.build-local`, backups de Flash ou registros de rede pessoais.

Esta etapa não cria nem publica automaticamente nada na sua conta. Para envio pelo Git, faça autenticação pelo fluxo oficial no navegador ou ferramenta de credenciais; não coloque senha/token em arquivos do projeto.
