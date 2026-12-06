# Alcatraz: A Fuga Impossível — manual

**Build 6.82 — manual em construção.** Os setores O1–O4 estão implementados:
de R079 até a fuga pelo poço em R084, com comandos e inventário bilíngues. O desvio
O5 da pá e do dinheiro também está implementado. Armadilhas letais encerram
a partida e oferecem reinício; exploração alternativa adicional, salvamento
e músicas das salas ainda não foram implementados. A abertura toca um tema
original em rock instrumental; o player PSG+FM aceita faixas ALCM v1 lidas do
disco. Efeitos acompanham ações, passos, objetos, conversas sintetizadas,
a serra, morte e fuga. A seleção de idioma mantém a tela ativa até terminar o
desenho; o mapa de objetos e a legenda de debug estão disponíveis.

## A aventura

Você está preso em Alcatraz. Explore a prisão, encontre objetos, descubra como
superar obstáculos e procure uma maneira de escapar. A recriação pretende
transformar o labirinto original em salas interligadas, com cenários e
inventário ilustrados, preservando a exploração e os quebra-cabeças.

## Requisitos

- MSX 2 ou superior.
- MSX-DOS 2.
- 64 KB de RAM (o jogo não usa mapper).
- PSG e MSX-MUSIC/FM.

A detecção de FM identifica a ROM MSX-MUSIC e pode não reconhecer todas as
placas. Ainda não há certificação em hardware real.

## Como iniciar a versão atual

No MSX-DOS 2, coloque `ALCATRAZ.COM`, `ALCATRAZ.SC5` e `OPENING.MUS` no
diretório atual. `ALCATRAZ.DBG` é opcional e usado só pelo comando oculto
`DEBUG AUTO`. Execute:

```text
ALCATRAZ
```

O arquivo SC5 deve ser o distribuído com o executável. O pacote não inclui
arquivos de sistema do MSX-DOS. A ausência ou leitura inválida de `OPENING.MUS`
é indicada na abertura. Para compilar ou usar o disco de testes com
openMSX, consulte as instruções do [README](README.md).
O diretório de desenvolvimento `out\disk`, gerado pelo build, inclui os
arquivos MSX-DOS 2 encontrados na instalação local do MSXgl; o ZIP não os inclui.

1. Depois das verificações mínimas de DOS e modelo, a seleção de idioma
   aparece.
2. Na seleção de idioma, use **esquerda/direita** e confirme com **Enter**.
   **Esc** retorna ao DOS. As verificações anteriores à seleção permanecem
   em português.
3. Confira o diagnóstico. Em uma máquina compatível, pressione **Enter**.
4. No título, aguarde o desenho e pressione **Espaço**. Após os efeitos,
   aparece a cela inicial.
5. **Esc** retorna ao DOS nas telas e animações posteriores à seleção.

## Tela e comandos

Na metade superior ficam a cena à esquerda e o inventário à direita. Na
metade inferior ficam a descrição ou resposta e a entrada de texto. Digite
um comando e pressione **Enter**; **Backspace** apaga a última letra. A
entrada aceita letras e espaços, até 30 caracteres. **Esc** retorna ao DOS;
não há salvamento. A linha acompanha a digitação; manter uma tecla
pressionada repete a entrada depois de uma breve pausa.
Digite **REINICIAR** (em inglês, **RESTART**) para voltar à cela inicial,
limpar inventário, progresso e mapa visitado e desativar os cheats e o áudio
de diagnóstico, sem sair do jogo.
**REBOOT** recomeça na seleção de idioma, seguida pelo diagnóstico e pela
abertura; a nova partida também começa sem progresso nem cheats.
O cabeçalho mostra o nome do ambiente ou da ala; corredores de uma mesma ala
podem compartilhar o nome. Digite **DEBUG ROOM** para mostrar o número interno
da sala, ou novamente para ocultá-lo. `REINICIAR` e `REBOOT` ocultam o número.
Os nomes são uma interpretação do remake, não nomes atribuídos pelo BASIC.
`DEBUG MAPA` (`DEBUG MAP`) revela o mapa completo. Com ele ativo, use
`DEBUG OBJETOS` (`DEBUG OBJECTS`) para marcar as salas que contêm objetos ou
itens, personagens e perigos ou armadilhas. **Tab** alterna entre o mapa de
objetos e a legenda; **Tab** novamente volta ao mapa, e outra tecla retorna
ao jogo.
Nos corredores, a iluminação alterna entre três níveis; rachaduras e quadros
de recados variam conforme a sala. As alas têm faixas de cores diferentes;
as celas usam tons cinza-esverdeados e o canil, tons alaranjados. O preso usa
uniforme listrado e os guardas, uniforme escuro. A cena da cadeira elétrica
é verde, mas R093 ainda não é acessível durante a partida.
Ações produzem efeitos PSG+FM, incluindo
grades, tecido, corda e conversas sintetizadas.

Pressione **Tab** ou digite **MAPA** (**MAP** em inglês) para abrir o mapa
das salas visitadas; qualquer tecla retorna ao jogo.

Use **N, S, L, O** ou as setas para norte, sul, leste e oeste; também são
aceitos os nomes completos. Da cela R079, oeste leva às grades e ao guarda
em R078. A passagem oeste dali leva a R077 depois que as grades forem abertas.
O painel mostra as direções atualmente transitáveis em `SAIDAS` (`EXITS` em
inglês); bloqueios, caminhos fatais e salas não implementadas ficam fora da
lista. As saídas são atualizadas quando as condições da sala mudam.
A partir de R077, siga N, N, L, L, L, S até as grades de R066; abra-as com a
chave e siga O, O até R064. De R064, siga L, L, N, N, N para chegar à serra
em R024. Continue S, S, O, O, O, S, S, S, L até o guarda em R092; dê-lhe
dinheiro e siga S, O, O até R104 para pegar a lanterna. Volte por L, L, N,
O, N, N, N, N até R035. Conecte e ligue a serra, corte a porta e siga N
para R021; S retorna a R035. Continue pelo percurso O4, seguindo as direções
de [RESOLVE.md](RESOLVE.md): acenda a lanterna em R023, abra a porta de
jornal em R116, apague o fogo em R102, desative o alarme em R048 e desvie o
feixe em R006. Use o gravador para passar pelos cães em R136, dê o baralho
ao carcereiro em R012 e prenda a corda ao poço em R084. A cadeira elétrica
em R093 permanece inacessível. As demais salas estão acessíveis, mas algumas
ações e perigos laterais ainda estão em desenvolvimento.

Como desvio O5, pegue a pá em R040 e leve-a a R112. Use `CAVE TERRA PA`
para abrir a passagem ao sul; depois siga S, O, S, L até R140 para pegar
dinheiro. Esse dinheiro serve como alternativa à troca com o presidiário
para subornar o guarda em R092.

Armadilhas letais encerram a partida. Na tela de morte, pressione **S** em
português ou **Y** em inglês para reiniciar; **N** ou **Esc** sai para o DOS.
Entrar na escuridão sem lanterna, tocar no fogo, disparar o alarme ou o feixe,
enfrentar os cães ou o carcereiro, cair no poço sem corda, beber a água ou a
bebida, e certas ações contra pessoas podem ser fatais.

| Português | English | Ação |
|---|---|---|
| `OLHE` | `LOOK` | Descrever a cela e os objetos deixados nela. |
| `INVENTARIO` | `INVENTORY` | Consultar o painel do inventário. |
| `EXAMINE CAMA` | `EXAMINE BED` | Examinar a cama de alvenaria. |
| `PEGUE LENCOL` | `TAKE SHEET` | Pegar o lençol. |
| `SOLTE LENCOL` | `LEAVE SHEET` | Deixar o lençol na cela. |
| `RASGUE LENCOL` ou `CORTE LENCOL` | `TEAR SHEET` ou `CUT SHEET` | Transformar o lençol em tiras. |
| `AMARRE TIRAS` | `TIE STRIPES` | Transformar as tiras em uma corda. |
| `PEGUE CORDA` | `TAKE ROPE` | Recuperar a corda se ela foi deixada em uma sala. |
| `SOLTE CORDA` | `LEAVE ROPE` | Deixar a corda na sala atual. |
| `PECA COMIDA GUARDA` | `ASK FOOD OFFICER` | Pedir comida ao guarda em R078. |
| `AMARRE CORDA GRADES` | `TIE ROPE BARS` | Amarrar a corda às grades. |
| `JOGUE CORDA` | `THROW ROPE` | Jogar a corda para fora das grades. |
| `PUXE CORDA` | `PULL ROPE` | Puxar a corda. |
| `ABRA GRADES CHAVE` | `OPEN BARS KEYS` | Abrir as grades com a chave disponível. |
| `PEGUE COBERTOR` | `TAKE BLANKET` | Pegar o cobertor em R064. |
| `FALE COM PRESIDIARIO` | `TALK TO PRISONER` | Conversar com o preso em R064, sem alterar o progresso. |
| `DE COMIDA PRESIDIARIO` | `GIVE FOOD PRISONER` | Trocar comida por dinheiro em R064. |
| `PEGUE SERRA` | `TAKE SAW` | Pegar a serra em R024. |
| `PEGUE PA` | `TAKE SHOVEL` | Pegar a pá em R040. |
| `CAVE TERRA PA` | `DIG EARTH SHOVEL` | Abrir a passagem sul de R112. |
| `DE DINHEIRO GUARDA` | `GIVE MONEY OFFICER` | Subornar o guarda em R092 e liberar a passagem sul. |
| `PEGUE LANTERNA` | `TAKE FLASHLIGHT` | Pegar a lanterna em R104. |
| `COLOQUE SERRA TOMADA` | `PUT SAW OUTLET` | Preparar a serra na tomada em R035. |
| `LIGUE SERRA` | `TURN ON SAW` | Ligar a serra conectada em R035. |
| `CORTE PORTA SERRA` | `CUT DOOR SAW` | Cortar a porta norte em R035. |
| `SOLTE SERRA` | `LEAVE SAW` | Deixar a serra em R035 após cortar a porta. |
| `PEGUE PILHA` | `TAKE BATTERY` | Pegar a pilha em R023. |
| `PEGUE BARALHO` | `TAKE CARDS` | Pegar o baralho em R023. |
| `SOLTE BARALHO` | `LEAVE CARDS` | Abrir espaço no inventário em R132. |
| `PEGUE FOSFOROS` | `TAKE MATCHES` | Pegar os fósforos em R108. |
| `PEGUE JORNAL` | `TAKE NEWSPAPER` | Pegar o jornal em R132. |
| `COLOQUE PILHA LANTERNA` | `PUT BATTERY FLASHLIGHT` | Instalar a pilha na lanterna. |
| `LIGUE LANTERNA` | `TURN ON FLASHLIGHT` | Acender a lanterna antes de cruzar a escuridão. |
| `COLOQUE JORNAL PORTA` | `PUT NEWSPAPER DOOR` | Colocar o jornal sob a porta em R116. |
| `QUEIME JORNAL FOSFOROS` | `BURN NEWSPAPER MATCHES` | Queimar o jornal e abrir a passagem. |
| `SOLTE FOSFOROS` | `LEAVE MATCHES` | Deixar os fósforos em R116. |
| `TIRE PILHA LANTERNA` | `REMOVE BATTERY FLASHLIGHT` | Recuperar a pilha em R116 para o gravador. |
| `SOLTE LANTERNA` | `LEAVE FLASHLIGHT` | Deixar a lanterna após remover a pilha. |
| `COLOQUE COBERTOR FOGO` | `PUT BLANKET FIRE` | Apagar o fogo em R102 com o cobertor. |
| `PEGUE AGUA` | `TAKE WATER` | Pegar água em R127. |
| `COLOQUE AGUA ALARME` | `PUT WATER ALARM` | Desativar o alarme em R048. |
| `PEGUE ESPELHO` | `TAKE MIRROR` | Pegar o espelho em R120. |
| `COLOQUE ESPELHO LUZ` | `PUT MIRROR LIGHT` | Desviar o feixe de luz em R006. |
| `PEGUE FITA` | `TAKE TAPE` | Pegar a fita em R057. |
| `PEGUE GRAVADOR` | `TAKE RECORDER` | Pegar o gravador em R031. |
| `COLOQUE PILHA GRAVADOR` | `PUT BATTERY RECORDER` | Instalar a pilha recuperada no gravador. |
| `COLOQUE FITA GRAVADOR` | `PUT TAPE RECORDER` | Instalar a fita no gravador. |
| `LIGUE GRAVADOR` | `TURN ON RECORDER` | Fazer os cães dormirem em R136. |
| `DE BARALHO CARCEREIRO` | `GIVE CARDS JAILOR` | Distrair o carcereiro em R012. |
| `COLOQUE CORDA POCO` | `PUT ROPE WELL` | Prender a corda ao poço em R084. |
| `ENTRE POCO` | `GO INTO WELL` | Escapar pelo poço com a corda presa; entrar sem corda é fatal. |

Também é possível pegar, soltar e examinar `TIRAS`/`STRIPES` e
`CORDA`/`ROPE`, `COMIDA`/`FOOD` e `CHAVE`/`KEYS`. Objetos deixados
permanecem na sala em que foram soltos. Em inglês, as direções são **N, S, E, W** ou
`NORTH`, `SOUTH`, `EAST`, `WEST`. O limite do inventário é de seis objetos:
solte o baralho em R132 para abrir espaço e recupere-o depois. Retire a pilha
da lanterna antes de deixá-la; ela será usada no gravador. O segundo portão
em R066 exige a chave. Em R092, a saída leste continua indisponível: leva à
cadeira elétrica.

Ao conectar a serra, ouve-se um clique; ao ligá-la, o motor continua soando,
e o corte da porta produz um efeito próprio. Soltar a serra ou sair da sala
desliga e desconecta o motor.

Como na listagem BASIC, amarrar a corda às grades confirma a ação sem
retirá-la do inventário nem ser obrigatório para jogá-la.

## Jogando o original: referência

O original usa comandos textuais em português ou inglês, conforme a listagem.
Na versão portuguesa, exemplos incluem `PEGUE LENCOL`, `EXAMINE CAMA` e
`ABRA GRADES CHAVE`. No remake, as ações da tabela funcionam nas salas
implementadas.

No BASIC original, objetos podem ser carregados e deixados em uma posição para
serem encontrados depois; o limite original é de seis objetos carregados.
O remake aplica o mesmo limite e permite deixar e recuperar objetos nas salas
implementadas. Há um desvio pela pá e terra; outras alternativas permanecem
em desenvolvimento.

## Mapa e dicas

O [mapa visual no repositório](https://github.com/wilsonpilon/alcatraz/blob/main/MAPA.png) mostra a grade inicial de 140 posições, inclusive
corredores vazios, e contém **spoilers** sobre itens e perigos. As ligações
podem ser direcionais e mudar durante a partida; a cadeira elétrica é um
destino fatal, não uma sala normalmente alcançável.

Para consultar condições e saídas por sala, veja o [mapa de salas](https://github.com/wilsonpilon/alcatraz/blob/main/MAPA.md). A
[solução de referência](https://github.com/wilsonpilon/alcatraz/blob/main/RESOLVE.md) revela o percurso: foi validado na
listagem BASIC em inglês; o modelo do remake percorre O1–O4 até R084 em
português e inglês. O teste openMSX existente cobre a interface até R035.
A [referência do original](REFERENCIA_ORIGINAL.md)
detalha os comandos, objetos e regras pesquisados.
O mapa e a solução são temporários e não acompanham o ZIP de release.

## Créditos

- **Wilson Fazzio Martins**: autor do jogo original.
- **Wilson “Barney” Pilon**: remake em desenvolvimento.
- **Marcelo Silveira / MarMSX**: análise do jogo original utilizada como
  referência.
- **Guillaume “Aoineko” Blanchard**: biblioteca MSXgl.

Consulte os [créditos e informações de licença](README.md#créditos-e-referências)
para detalhes dos materiais e ferramentas.
