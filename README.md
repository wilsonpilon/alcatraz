# Alcatraz: A Fuga Impossível

Recriação em desenvolvimento do adventure para MSX-BASIC de **Wilson Fazzio
Martins**. O jogo original combina comandos de texto e um labirinto desenhado
com caracteres semigráficos. A nova versão pretende trazer ambientes
ilustrados, inventário gráfico e música, inspirando-se na apresentação MSX2
do projeto [San Quentin](https://github.com/wilsonpilon/sanquentin).

## Capturas de tela

Capturas reais do jogo rodando no openMSX (Panasonic FS-A1WX, MSX-DOS 2).

| Disprosoft | Seleção de idioma |
|---|---|
| ![Logotipo Disprosoft](docs/img/disprosoft.png) | ![Seleção de idioma](docs/img/idioma.png) |

| Requisitos do sistema | Abertura |
|---|---|
| ![Verificação do sistema](docs/img/requisitos.png) | ![Tela de abertura](docs/img/abertura.png) |

| A cela inicial | Mapa completo (`DEBUG MAPA`) |
|---|---|
| ![Cela](docs/img/cela.png) | ![Mapa completo](docs/img/mapa.png) |

## Visão geral

- **Plataforma:** MSX 2 ou superior com MSX-DOS 2, mapper de 512 KB, PSG e
  MSX-MUSIC (FM). Desenvolvido em C com SDCC e [MSXgl](https://github.com/aoineko-fr/MSXgl).
- **Jogo:** 18 salas jogáveis (grade 14×10), inventário gráfico, comandos de
  texto em português ou inglês, armadilhas fatais e fuga final pelo poço.
- **Arquivos de execução:** `alcatraz.com`, `ALCATRAZ.SC5` e, opcionalmente,
  `ALCATRAZ.DBG` (apenas para o comando oculto `DEBUG AUTO`).
- **Como rodar no openMSX:** depois de `build.bat`, use
  `-diska out\disk` (diretório gerado a cada compilação com o `AUTOEXEC.BAT`).
- **Limite de memória:** código, dados e pilha cabem abaixo de 0xDB06, o topo
  da TPA do MSX-DOS 2; a RAM mapeada não aumenta esse limite.

## Como jogar

Digite comandos de uma a três palavras, como `OLHE`, `INVENTARIO`,
`PEGUE CORDA` ou `COLOQUE PILHA LANTERNA`. As direções são `N`, `S`, `L` e
`OESTE` (em inglês `N`, `S`, `E`, `WEST`). **Tab** (ou `MAPA`/`MAP`) abre o minimapa
das salas visitadas; **Esc** sai do jogo. Comandos escondidos:
`DEBUG MAPA` (mapa completo) e `DEBUG AUTO` (percorre a solução).

## Roteiro de desenvolvimento

| Marco | Conteúdo | Estado |
|---|---|---|
| O1–O4 | Cela até a fuga completa | Concluído e validado no openMSX |
| E1 | Interações laterais extras (RASGUE, COMA, JOGUE, QUEBRE, ABRA PORTA, AMARRE CORDA CAMA, COLOQUE LENCOL CAMA, COLOQUE AGUA FOGO) | Concluído |
| E2 | Pátio pós-poço (saída do prédio R138 e fuga pelo poço R084) | Concluído (já coberto pela rota completa) |
| E3 | Revisão visual geral | Concluído (rodapé do painel de resultado corrigido) |

## 6.1 — Fuga completa: setores O1–O4

Pré-release: o percurso de R079 até a fuga pelo poço em R084 está
implementado. A sequência O4 usa a lanterna, o jornal, o fogo, o alarme,
o feixe de luz, os cães e o carcereiro.
O5 começou com uma rota alternativa: a pá em R040 abre o acesso ao dinheiro
em R140 pela passagem sob a terra em R112. Armadilhas letais encerram a
partida; pressione **S** (português) ou **Y** (inglês) para reiniciar, ou
**N/Esc** para sair.
Após as verificações mínimas de DOS e modelo, o programa recria o logotipo
Disprosoft em SCREEN 2, mantém a imagem por cerca de 2,5 a 3 segundos e
avança automaticamente para a seleção de idioma em SCREEN 5. Use
**esquerda/direita** para escolher português ou inglês e **Enter** para
confirmar; **Esc** retorna ao DOS. O diagnóstico, a tela de título e as
mensagens posteriores usam o idioma escolhido. O programa exige MSX 2 ou
superior, MSX-DOS 2, mapper principal de pelo menos 512 KB, PSG e
MSX-MUSIC/FM. Em sistemas anteriores a MSX 2 ou DOS 2, a mensagem é exibida
em texto.

Em uma máquina compatível, pressione **Enter** no diagnóstico para abrir a
tela de título: a imagem aparece primeiro e o logotipo original é desenhado
progressivamente, letra por letra, seguido dos créditos e da
instrução **Tecle [ESPACO] para comecar** ou **Press [SPACE] to start**.
**Espaço** remove créditos e
instrução, mostra dez impactos diagonais de vidro com ruído PSG e camadas
de percussão FM e, após
cerca de dois segundos, avança para a cela inicial. **Esc** retorna ao DOS,
inclusive durante a animação e o jogo.
As mensagens de DOS/modelo exibidas antes da seleção permanecem em português.
A imagem é carregada de
`ALCATRAZ.SC5` no diretório atual do MSX-DOS. Ausência ou corrupção do
arquivo produz uma mensagem de erro.

Na cela, a cena e o inventário ocupam a parte superior, com texto e comandos
abaixo. Digite `OLHE`, `PEGUE LENCOL`, `RASGUE LENCOL`, `AMARRE TIRAS`
ou consulte os demais comandos no [manual](MANUAL.md). O percurso atravessa
os setores O1–O4: da cela, passando pela porta serrada em R035, até a saída
no poço em R084. As setas também funcionam; em inglês usam-se N, S, E, W.
Objetos deixados permanecem na sala correta. A cadeira elétrica em R093
continua inacessível; outras ações laterais ainda estão em desenvolvimento.
Salvamento e música também estão pendentes.

O mapa de dados contém as 140 posições e os códigos direcionais iniciais do
BASIC. Todas as salas, exceto R093, estão acessíveis; perigos não resolvidos
podem ser fatais.

O mapper é medido pelo total de segmentos do mapper principal informado pelo
DOS 2, não pela soma dos cartuchos nem pela quantidade livre. A detecção de
FM usa a identificação de ROM MSX-MUSIC; não garante detectar toda placa FM.
Não há certificação em hardware real.

## Compilação

No Windows, instale o [MSXgl](https://github.com/aoineko-fr/MSXgl) em
`MSXgl\`, incluindo as ferramentas SDCC, Node e MSXhex fornecidas pelo
projeto, incluindo MSXimg, e execute `build.bat`. A revisão pública testada é
[`1cef53f497796635db4e09feeb26c0da3199f6ab`](https://github.com/aoineko-fr/MSXgl/tree/1cef53f497796635db4e09feeb26c0da3199f6ab).
Mantenha projeto e MSXgl no mesmo volume: o build do MSXgl move arquivos
intermediários entre eles. A saída é `out\alcatraz.com`; execute-a a
partir do MSX-DOS 2, com `out\ALCATRAZ.SC5` no diretório atual do MSX.
O build converte `images\openscreen.jpg` para SCREEN 5 (256×212), usando 14
cores para a imagem e reservando um tom terracota para o logotipo; a paleta
é incorporada ao programa. O arquivo
SC5 gerado é binário BSAVE de 212 linhas; o carregador exige início na
VRAM 0 e conteúdo completo, e usa a paleta da imagem de abertura compilada
no programa. A pasta `out\` e as ferramentas não são versionadas.
Os arquivos de sistema MSX-DOS não são fornecidos neste projeto.

Comandos ocultos (easter eggs) no próprio `alcatraz.com`:
`DEBUG AUTO` executa a rota de [RESOLVE.md](RESOLVE.md), lida do arquivo
`ALCATRAZ.DBG` (gerado em `out\` pelo build; copie-o junto com o `.com`),
conferindo resultado e sala após cada comando. A cada sala nova, qualquer
tecla continua e **Esc** devolve o controle ao jogador. `DEBUG MAPA`
(`DEBUG MAP`) alterna o mapa completo com todas as ligações.

Minimapa: **Tab** ou o comando `MAPA` (`MAP`) mostra as salas visitadas;
as não exploradas ficam escuras. Qualquer tecla volta ao jogo.

Cada build recria `out\disk\` com os arquivos mais novos (`alcatraz.com`,
`ALCATRAZ.SC5`, `ALCATRAZ.DBG`, `AUTOEXEC.BAT` e, se presentes, os arquivos
do MSX-DOS 2). Use-o como DirAsDisk no openMSX: `-diska out\disk`.

Para executar os testes gráficos de hardware no openMSX, depois do
build, use `pwsh -File tests\run-smoke.ps1 -OpenMSX caminho\openmsx.exe`.
São necessárias as ROMs das máquinas Panasonic FS-A1WX e FS-A1FX e Philips
NMS 8245, além das extensões do openMSX. O disco temporário de teste é gerado
em `out\`.
Ele inclui `ALCATRAZ.BAS`, cópia de `docs\alcatraz.bas`, para comparação com
a listagem de referência no MSX-BASIC. O disco inicia a recriação por
`AUTOEXEC.BAT`; para executar o BASIC, inicie o MSX-BASIC com suporte a disco,
insira `smoke.dsk` e execute `RUN "ALCATRAZ.BAS"`. A listagem incluída é a
versão em inglês presente em `docs\alcatraz.bas`.
Para testar imagem antes do desenho, progressão do logotipo, créditos,
impactos, gravações PSG e FM, pausa em 50 e 60 Hz, espaço, saída inclusive
durante as animações, falhas de arquivo e bloqueio em máquina incompatível:
`pwsh -File tests\run-sc5.ps1 -OpenMSX caminho\openmsx.exe`.
Para testar a seleção, os dois idiomas, Esc, falha de imagem e ausência de FM:
`pwsh -File tests\run-language.ps1 -OpenMSX caminho\openmsx.exe`.
Para testar a rota completa até R084, o desvio da pá/terra e os resultados
fatais em português e inglês:
`python -m unittest tests\test_game_model.py`.
O teste openMSX de interface cobre os setores O1–O3, as ações, portas,
objetos e saída em ambos os idiomas:
`pwsh -File tests\run-game.ps1 -OpenMSX caminho\openmsx.exe`.

Para comparar a abertura com a listagem BASIC local em
`docs\disprosoft.bas`, execute
`pwsh -File tests\run-logo.ps1 -OpenMSX caminho\openmsx.exe`. O teste corrige
apenas na cópia temporária a junção das linhas 40 e 41 e mantém a imagem
original na tela para comparação. Na máquina testada, a tradução apresenta
19 pixels de diferença nos contornos, em 49.152 pixels; paleta e texto
coincidem. As capturas e discos de teste ficam em `out\logo-test\`.

O código está dividido em inicialização (`src\main.c`), diagnóstico
(`src\diagnostic.c`), abertura Disprosoft (`src\disprosoft.c`), título
(`src\title_logo.c`), imagem SC5 (`src\opening.c`) e impactos com som
(`src\opening_shots.c`); `src\language.c` concentra a seleção de idioma.
O início do jogo está separado em controle (`src\game.c`), estado e comandos
(`src\game_model.c`), mapa (`src\game_map.c`), teclado (`src\game_input.c`)
e desenho (`src\game_ui.c`).
A abertura Disprosoft
desenha primitivas em SCREEN 2; os contornos de arcos são uma aproximação
inteira ao BASIC. O logotipo do título usa as coordenadas da listagem
`docs\abertura.asc`, preservando o desenho estilizado; os textos da abertura
usam uma fonte diferente da empregada no diagnóstico.

Cada compilação **bem-sucedida pelo `build.bat`** incrementa Y em X.Y;
uma falha não altera a versão. Um marco completo inicia o próximo X em Y=1:

```bat
build.bat --milestone "Frank Morris" "Descricao do marco"
```

O nome e subtítulo ficam em `version.json`; o binário também mostra X.Y.
Releases e tags são publicados separadamente, após validação; compilar não
faz upload automático. `build.bat` altera `version.json` localmente.
Após compilar, os ZIPs de release são montados por
`pwsh -File tools\package-release.ps1` (sem sobrescrever um ZIP existente).
O pacote contém o programa, a imagem SC5, a documentação e as licenças;
arquivos de sistema MSX-DOS não são incluídos.
Os arquivos temporários `MAPA.md`, `MAPA.png` e `RESOLVE.md` permanecem no
repositório durante o desenvolvimento, mas não entram nesses pacotes; serão
removidos ao concluir o jogo, com os ajustes necessários nas referências e
testes. Os arquivos de código-fonte gerados automaticamente pelo GitHub
refletem o conteúdo da respectiva tag.

## Créditos e referências

- **Wilson Fazzio Martins**: jogo original, publicado no livro *Jogos de
  Habilidade* (Editora Aleph, 1986).
- **Marcelo / MarMSX**: análise detalhada das regras e implementação original.
- **Guillaume “Aoineko” Blanchard**: biblioteca MSXgl e fonte usada no stub,
  distribuídas sob [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/).
- **ASCII Corporation**: fonte latina de BIOS incluída pelo MSXgl; o arquivo
  informa que seu uso é livre em aplicações MSX.
- **Disprosoft**: identidade visual reproduzida a partir da listagem BASIC
  fornecida para referência. O responsável pelo projeto confirmou possuir as
  permissões necessárias para publicar a reprodução e a listagem; isso não
  implica concessão de direitos a terceiros sobre a marca ou o logotipo.
- A imagem de abertura foi fornecida pelo usuário, que confirmou autorização
  para publicá-la e publicar sua conversão; sua licença específica ainda
  será definida.
- A pasta [docs](docs/README.md) reúne temporariamente material de referência.
  Seus autores conservam seus direitos; suas licenças serão normalizadas
  conforme necessário, em contato com os autores.

O código do projeto usa a licença [GPL-3.0](LICENSE); essa licença não concede
direitos sobre o logotipo. A biblioteca, suas fontes e ferramentas têm as
licenças indicadas pelo MSXgl.
Veja [OUTLINE.md](OUTLINE.md) para a visão e [resume.txt](resume.txt) para
o registro de decisões, andamento e próximos passos.

## Pesquisa e mapa de referência

- [Manual do jogo](MANUAL.md): requisitos, controles atuais e orientações
  provisórias para a aventura.
- [Mapa visual em PNG](https://github.com/wilsonpilon/alcatraz/blob/main/MAPA.png): grade inicial, objetos e passagens;
  contém spoilers; O1–O4 e o desvio da pá/terra de O5 estão implementados.
- [Mapa de salas](https://github.com/wilsonpilon/alcatraz/blob/main/MAPA.md): 140 posições do BASIC, saídas direcionais,
  condições e correspondência com o roteiro ilustrado.
- [Referência do original](REFERENCIA_ORIGINAL.md): vocabulário, objetos,
  despacho de ações e fragmentos literais de mensagens.
- [Solução de referência](https://github.com/wilsonpilon/alcatraz/blob/main/RESOLVE.md): caminho validado na versão
  BASIC em inglês e no modelo do remake até a fuga em R084.

Os documentos de referência e os dados iniciais do mapa são gerados por
`python tools\mapa_alcatraz.py`. Para conferir
os dados e a geração: `python -m unittest discover -s tests -p test_mapa_alcatraz.py`.
Para gerar o PNG, instale Pillow (`python -m pip install Pillow`) e execute
`python tools\render_mapa.py`; requer também a fonte Arial ou DejaVu Sans.
Para testar as ligações desenhadas: `python -m unittest discover -s tests -p test_render_mapa.py`.
Para reproduzir o percurso no BASIC original em inglês com openMSX:
`python tests\run_original_route.py --openmsx caminho\openmsx.exe`.
