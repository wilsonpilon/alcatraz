# Alcatraz: A Fuga Impossível

Recriação em desenvolvimento do adventure para MSX-BASIC de **Wilson Fazzio
Martins**. O jogo original combina comandos de texto e um labirinto desenhado
com caracteres semigráficos. A nova versão pretende trazer ambientes
ilustrados, inventário gráfico e música, inspirando-se na apresentação MSX2
do projeto [San Quentin](https://github.com/wilsonpilon/sanquentin).

## Capturas de tela

Capturas de uma versão anterior do jogo rodando no openMSX (Panasonic FS-A1WX,
MSX-DOS 2); as cores das salas foram atualizadas na versão 6.82.

| Seleção de idioma | Requisitos do sistema |
|---|---|
| ![Seleção de idioma](docs/img/idioma.png) | ![Verificação do sistema](docs/img/requisitos.png) |

| Abertura | Cela |
|---|---|
| ![Tela de abertura](docs/img/abertura.png) | ![Cela inicial](docs/img/cela.png) |

| Mapa parcial após explorar seis salas |
|---|
| ![Mapa parcial das salas visitadas](docs/img/mapa-parcial.png) |

## Visão geral

- **Plataforma:** MSX 2 ou superior com MSX-DOS 2, 64 KB de RAM, PSG e
  MSX-MUSIC (FM). Desenvolvido em C com SDCC e [MSXgl](https://github.com/aoineko-fr/MSXgl).
- **Jogo:** 139 posições acessíveis (grade 14×10), inventário gráfico, comandos de
  texto em português ou inglês, armadilhas fatais e fuga final pelo poço.
- **Áudio:** tema original de abertura em rock instrumental sombrio, player
  PSG + MSX-MUSIC/FM com leitura em blocos, passos, sons para ações e objetos,
  conversas sintetizadas e efeitos da serra, incluindo o motor contínuo
  enquanto estiver ligada. O formato
  ALCM v1 está descrito em [OUTLINE.md](OUTLINE.md#formato-de-faixa-alcm-v1);
  músicas originais das salas ainda serão compostas.
- A música de abertura é carregada antes de tocar para evitar pausas de acesso
  ao disco; durante o carregamento, a tela exibe uma mensagem.
- **Arquivos de execução:** `alcatraz.com`, `ALCATRAZ.SC5` e `OPENING.MUS`;
  `ALCATRAZ.DBG` é opcional (comando oculto `DEBUG AUTO`).
- **Como rodar no openMSX:** depois de `build.bat`, use
  `-diska out\disk` (diretório gerado a cada compilação com o `AUTOEXEC.BAT`).
- **Limite de memória:** no build 6.82, `s__HEAP` está em 0xD8AC, a 602 bytes
  do topo da TPA do MSX-DOS 2 (0xDB06). Esse espaço é compartilhado com a pilha
  e o buffer temporário de texto; não equivale a memória livre. RAM mapeada
  não aumenta esse limite.

## Como jogar

Digite comandos de uma a três palavras, como `OLHE`, `INVENTARIO`,
`PEGUE CORDA` ou `COLOQUE PILHA LANTERNA`. As direções são `N`, `S`, `L` e
`OESTE` (em inglês `N`, `S`, `E`, `WEST`). **Tab** (ou `MAPA`/`MAP`) abre o minimapa
das salas visitadas; **Esc** sai do jogo. Os ambientes mostram nomes; os
corredores compartilham o nome da ala. Comandos escondidos:
`DEBUG MAPA` (`DEBUG MAP`, mapa completo), `DEBUG OBJETOS` (`DEBUG OBJECTS`,
marcadores de objetos/itens, personagens e perigos/armadilhas) e `DEBUG AUTO`
(percorre a solução). `DEBUG OBJETOS` requer o mapa completo ativo; **Tab**
alterna entre os marcadores e a legenda, e outra tecla retorna ao jogo.
`DEBUG ROOM` mostra ou oculta o número interno da sala nos dois idiomas.
`REINICIAR` (em inglês, `RESTART`) recomeça na cela, apaga o progresso e
desativa o mapa completo, os números e o áudio de diagnóstico. `REBOOT`, nos
dois idiomas, recomeça na seleção de idioma e repete o diagnóstico e a abertura.
O painel mostra as saídas atualmente transitáveis; passagens bloqueadas,
fatais ou ainda não implementadas não aparecem nessa lista.
Os corredores alternam níveis de luz e exibem detalhes como rachaduras e
quadros de recados. Faixas coloridas diferenciam as alas; as celas têm tons
cinza-esverdeados, o canil é alaranjado, o presidiário usa uniforme listrado
e os guardas usam uniforme escuro. A cena verde da cadeira elétrica foi
desenhada, mas R093 continua inacessível na partida.
Em R064, `FALE COM PRESIDIARIO` (`TALK TO PRISONER`)
inicia uma breve conversa sintetizada, sem alterar o progresso.

## Roteiro de desenvolvimento

| Marco | Conteúdo | Estado |
|---|---|---|
| O1–O4 | Cela até a fuga completa | Concluído; rota validada em build anterior |
| E1 | Interações laterais extras (RASGUE, COMA, JOGUE, QUEBRE, ABRA PORTA, AMARRE CORDA CAMA, COLOQUE LENCOL CAMA, COLOQUE AGUA FOGO) | Concluído |
| E2 | Pátio pós-poço (saída do prédio R138 e fuga pelo poço R084) | Concluído (já coberto pela rota completa) |
| E3 | Revisão visual geral | Concluído (rodapé do painel de resultado corrigido) |

## 6.82 — Ambientes e disco de desenvolvimento

Pré-release. As alas têm faixas coloridas, as celas são cinza-esverdeadas,
o canil tem tons alaranjados e a cena da cadeira elétrica tem tons verdes
(R093 continua inacessível). O uniforme do presidiário é listrado e o dos
guardas é escuro. O build copia `MSXDOS2.SYS` e `COMMAND2.COM` do MSXgl para
`out\disk`; esses arquivos não acompanham o ZIP.

Validação: compilação concluída, 12 testes automatizados passaram e as cópias
do MSX-DOS foram comparadas com os originais. O teste openMSX `-RoomOnly`
falhou em português ao verificar `DEBUG ROOM`; a captura mostra teclas
repetidas durante o comando automático. A interface e as novas cores ainda
precisam de validação no emulador e em hardware real.

## 6.80 — Memória, entrada e mapa de objetos

Pré-release. A seleção de idioma agora mantém a tela ativa até concluir o
desenho, evitando o congelamento em tela preta; recursos gráficos G2 e sprites
não utilizados foram desativados para recuperar espaço de memória. A entrada
de texto atualiza a linha enquanto se digita e repete teclas mantidas.
`DEBUG OBJETOS` mostra ícones nas salas do mapa completo; **Tab** alterna entre
o mapa e a legenda para objetos/itens, personagens e perigos/armadilhas.

Validação desta build: compilação 6.80 concluída; os seis cenários de smoke
openMSX, os cinco cenários de idioma e os dois testes do modelo passaram.
O teste de interação da interface (`tests\run-game.ps1`) ainda falha em
português ao esperar `ESSA SALA AINDA NAO ESTA PRONTA.` após o comando `L`;
a rota completa passou no teste do modelo, mas a interface não foi validada
até a fuga nesta build. Ainda falta certificação em hardware real.

## 6.71 — Fuga completa: setores O1–O4

Pré-release: o percurso de R079 até a fuga pelo poço em R084 está
implementado. A sequência O4 usa a lanterna, o jornal, o fogo, o alarme,
o feixe de luz, os cães e o carcereiro.
O5 começou com uma rota alternativa: a pá em R040 abre o acesso ao dinheiro
em R140 pela passagem sob a terra em R112. Armadilhas letais encerram a
partida; pressione **S** (português) ou **Y** (inglês) para reiniciar, ou
**N/Esc** para sair.
Após as verificações mínimas de DOS e modelo, o programa abre diretamente a
seleção de idioma em SCREEN 5. Use
**esquerda/direita** para escolher português ou inglês e **Enter** para
confirmar; **Esc** retorna ao DOS. O diagnóstico, a tela de título e as
mensagens posteriores usam o idioma escolhido. O programa exige MSX 2 ou
superior, MSX-DOS 2, 64 KB de RAM (sem uso de mapper), PSG e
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
Salvamento e composição das músicas das salas também estão pendentes.
O teste de interação da interface ainda precisa de revisão: em 6.80,
`tests\run-game.ps1` falha no cenário português ao verificar o resultado do
comando `L` perto do guarda. Os testes do modelo e da inicialização passam.

O mapa de dados contém as 140 posições e os códigos direcionais iniciais do
BASIC. Todas as salas, exceto R093, estão acessíveis; perigos não resolvidos
podem ser fatais.

A detecção de FM usa a identificação de ROM MSX-MUSIC; não garante detectar toda placa FM.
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
no programa. Para economizar RAM, o build inclui apenas os caracteres ASCII
imprimíveis da fonte MSXgl Sample6, de Guillaume Blanchard (CC BY-SA).
A pasta `out\` e as ferramentas não são versionadas.
Os arquivos de sistema MSX-DOS não são fornecidos neste projeto.

Comandos ocultos (easter eggs) no próprio `alcatraz.com`:
`DEBUG AUTO` executa a rota de [RESOLVE.md](RESOLVE.md), lida do arquivo
`ALCATRAZ.DBG` (gerado em `out\` pelo build; copie-o junto com o `.com`),
conferindo resultado e sala após cada comando. A cada sala nova, qualquer
tecla continua e **Esc** devolve o controle ao jogador. `DEBUG MAPA`
(`DEBUG MAP`) alterna o mapa completo com todas as ligações.
`DEBUG ROOM` alterna a exibição do identificador da sala no cabeçalho; ele
começa oculto e é desativado ao reiniciar. Os nomes são interpretações para o
remake, pois o mapa original não nomeia a maioria das posições.
`DEBUG MUSIC` toca em loop a faixa técnica gerada pelo build e `DEBUG STOP`
interrompe a música; `DEBUG SFX` testa o efeito PSG+FM. `OPENING.MUS` contém
o tema original e é incluído no ZIP de release. `ALCATRAZ.MUS` é apenas uma
faixa de teste para o disco de desenvolvimento e não entra no ZIP.

Minimapa: **Tab** ou o comando `MAPA` (`MAP`) mostra as salas visitadas;
as não exploradas ficam escuras. Qualquer tecla volta ao jogo.

Cada build recria `out\disk\` com os arquivos mais novos (`alcatraz.com`,
`ALCATRAZ.SC5`, `OPENING.MUS`, `ALCATRAZ.MUS`, `ALCATRAZ.DBG`, `AUTOEXEC.BAT`
e os arquivos `MSXDOS2.SYS` e `COMMAND2.COM` copiados de
`MSXgl\projects\targets\emul\dos2\`). O build exige esses arquivos. Use-o
como DirAsDisk no openMSX:
`-diska out\disk`.

Para validar a tela de diagnóstico e os requisitos em seis configurações do
openMSX, depois do build, use
`pwsh -File tests\run-smoke.ps1 -OpenMSX caminho\openmsx.exe`.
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
O teste openMSX de interface procura cobrir os setores O1–O3, as ações,
portas, objetos e saída em ambos os idiomas; ele requer revisão:
`pwsh -File tests\run-game.ps1 -OpenMSX caminho\openmsx.exe`.
Para verificar sons, iluminação, conversa, saídas e o motor da serra nos dois idiomas,
use `pwsh -File tests\run-game.ps1 -EffectsOnly`.
Para testar nomes e a alternância do número, use
`pwsh -File tests\run-game.ps1 -RoomOnly`.
Para reinício, reboot e áudio, use `-RestartOnly`, `-RebootOnly` e
`pwsh -File tests\run-audio.ps1`, respectivamente.

O código está dividido em inicialização (`src\main.c`), diagnóstico
(`src\diagnostic.c`), título
(`src\title_logo.c`), imagem SC5 (`src\opening.c`) e impactos com som
(`src\opening_shots.c`); `src\language.c` concentra a seleção de idioma.
O início do jogo está separado em controle (`src\game.c`), estado e comandos
(`src\game_model.c`), mapa (`src\game_map.c`), teclado (`src\game_input.c`)
e desenho (`src\game_ui.c`).
O logotipo do título usa as coordenadas da listagem
`docs\abertura.asc`, preservando o desenho estilizado; abertura e diagnóstico
usam a fonte Sample6.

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
O pacote contém o programa, a imagem SC5, a música de abertura, a documentação,
as capturas do README e as licenças;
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
- **Guillaume “Aoineko” Blanchard**: biblioteca MSXgl e fonte Sample6,
  distribuídas sob [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/).
- A imagem de abertura foi fornecida pelo usuário, que confirmou autorização
  para publicá-la e publicar sua conversão; sua licença específica ainda
  será definida.
- A pasta [docs](https://github.com/wilsonpilon/alcatraz/tree/main/docs) reúne temporariamente material de referência.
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
