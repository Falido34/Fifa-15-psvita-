# Fifa-15-psvita-
Port para Android do FIFA 15 de psvita

Este repositório reúne o código do aplicativo Android, do runtime de compatibilidade PS Vita, da ferramenta de tradução e dos scripts/testes do projeto.

Ele **não contém o código original da EA nem os dados do jogo**. Para usar o projeto, o usuário precisa fornecer localmente uma cópia própria e legal do jogo para PS Vita e gerar os arquivos necessários com as ferramentas incluídas.

## O que está incluído

- Aplicativo Android e controles de tela.
- Runtime C/C++ e integração Vulkan/Android.
- Ferramentas Python para análise/tradução e scripts de compilação.
- Testes do runtime e dependências-fonte com suas licenças disponíveis.

## O que não está incluído

Não publique nem distribua por este repositório o EBOOT/ROM, dumps extraídos ou descriptografados, código gerado a partir do executável comercial, texturas/áudio/caches de shaders do jogo, APKs, bibliotecas compiladas ou chaves/arquivos de assinatura. Esses itens permanecem locais; o .gitignore bloqueia os caminhos e formatos conhecidos.

## Compilação

O projeto foi compilado pelo Termux. Para recompilar, prepare localmente as bibliotecas nativas e os arquivos de mapeamento esperados pelo Gradle (veja android/app/build.gradle.kts) e então execute:

~~~sh
cd android
sh ./gradlew assembleRelease
~~~

Os scripts em scripts/ documentam a preparação do runtime. A compilação não inclui nem fornece o jogo comercial.

## Dependências

Os diretórios de terceiros incluídos preservam os arquivos de licença e avisos existentes. Bibliotecas binárias e dependências sem código-fonte no projeto não foram copiadas para o GitHub.
