# Alcatraz — visão de trabalho

Documento vivo: o estado atual é resumido nas próximas seções; os registros
de conversas e decisões preservam o contexto histórico de cada etapa.

## Premissa e impressões

O original de Wilson Fazzio Martins é uma aventura para MSX1 em BASIC:
exploração de um labirinto, interação por verbos e objetos e desafios de fuga.
O mapa semigráfico é parte de sua identidade. A análise de Marcelo / MarMSX
é uma referência importante para reconstruir regras e dependências, sem
confundir a documentação com o produto novo.

Em San Quentin, a edição MSX2 combina ilustrações, texto e inventário em
painéis; sua abertura tem trilha FM + PSG. Alcatraz será adaptado para
salas interconectadas, em vez da visão superior do labirinto original.
As regras e os quebra-cabeças são estudados no BASIC de Alcatraz; o mapa
de salas parte da grade original e dos materiais enviados pelo usuário.

## Direção visual

SCREEN 5 é a escolha inicial: 256 pixels de largura, 16 cores escolhidas
entre 512 e comandos gráficos do VDP. Permite cores por pixel e regiões
ilustradas mais flexíveis que SCREEN 2; o custo de memória e transferência
de imagens deve ser medido no hardware de destino. A metade superior terá a
ilustração do local à esquerda e inventário desenhado à direita; a metade
inferior terá a saída de texto e a entrada de comandos. A primeira cela
já usa essa divisão, ainda sujeita a melhorias.

Paleta: preto e azuis escuros para profundidade, branco para informação e
vermelho como acento dramático. Desenvolver arte original, coesa e legível
em 256 pixels; avaliar uso de páginas de VRAM e atualizações parciais.
Uma tela de título abre após o diagnóstico: logotipo do BASIC desenhado
sobre a imagem em SCREEN 5, desenhado progressivamente letra por letra, com
créditos e instrução de espaço. A imagem usa 14 cores e o logotipo usa um
terracota reservado, escolhido em harmonia com a fotografia. O modo suporta até 212
linhas, mas a interface final e a necessidade de
VRAM devem ser validadas antes de serem fixadas.

A seleção de português ou inglês abre o programa, em SCREEN 5, após as
verificações mínimas. Diagnóstico, abertura, comandos e jogo respeitam a
escolha. Um logotipo de abertura inicial foi removido na versão 6.46 para
liberar memória. As salas têm nomes; corredores variam entre três níveis de
luz e podem apresentar rachaduras ou quadros de recados.
No build 6.82, faixas diferenciam as alas (norte azul, sul verde, oeste
laranja e leste roxo); celas usam tons cinza-esverdeados e o canil, laranja.
O presidiário veste listras claras e escuras e os guardas usam uniforme
escuro. A cena de R093 recebeu cadeira e tons verdes, mas continua
inacessível pelas regras atuais. A paleta de 16 cores é compartilhada com
os painéis; a legibilidade e as novas cores ainda precisam de avaliação
visual no emulador e em hardware real.

## Som e narrativa

A direção desejada evoca a época de Frank Morris, no início dos anos 1960,
com rock americano instrumental, sombrio e triste. FM é a base e PSG
complementa. O player PSG+FM lê eventos em blocos pequenos;
`OPENING.MUS` contém o tema original de abertura e `ALCATRAZ.MUS` é apenas
uma faixa técnica de teste. Sons acompanham ações, passos, objetos, conversas
sintetizadas e estados da serra. As músicas das salas ainda serão compostas.

### Formato de faixa ALCM v1

Arquivos `.MUS` usam o identificador ASCII `ALCM` e versão 1. O formato foi
definido para streaming direto do disco, sem carregar a faixa inteira.
A abertura é uma exceção: até 5.632 bytes de eventos são carregados na área
temporária de VRAM da tela de título antes da reprodução, eliminando acessos
ao disco durante a música. As demais faixas continuam usando streaming.
O tema de abertura usa 34 quadros por batida, cerca de 88 BPM em 50 Hz ou
106 BPM em 60 Hz.

| Offset | Tamanho | Campo | Valor |
|---:|---:|---|---|
| 0 | 4 | Assinatura | `ALCM` |
| 4 | 1 | Versão | `01` |
| 5 | 1 | Flags reservadas | `00` |
| 6 | 2 | Tamanho do fluxo | UInt16 little-endian, sem o cabeçalho |

O fluxo deve ter de 1 a 65.535 bytes e terminar exatamente com `FF`; bytes
extras, comprimento divergente e comandos truncados são erros de formato.

| Opcode | Argumentos | Significado |
|---:|---|---|
| `00` | `quadros` (1–255) | Espera esse número de chamadas do player |
| `01` | `registrador`, `valor` | Escreve um registrador PSG |
| `02` | `registrador`, `valor` | Escreve um registrador MSX-MUSIC/FM |
| `FF` | nenhum | Fim da faixa; deve ser o último byte |

Os eventos são processados em ordem. Eventos sem espera entre eles são
aplicados no mesmo passo do player, até o limite de 32 comandos por chamada;
o restante continua na chamada seguinte. O argumento `loop` de
`Audio_PlayMusic` decide se `FF` encerra a reprodução ou volta ao primeiro
evento. Não há marcador de loop no arquivo.

Para preservar os canais de efeitos e o teclado, PSG aceita os registradores
0–9, exceto 4 e 5; ao escrever no mixer (7), os bits do canal C e a direção
das portas de I/O são preservados.
FM aceita 0x00–0x3F, exceto ritmo (0x0E) e frequência, controle e instrumento
do canal 9 (0x18, 0x28 e 0x38). Assim, as faixas usam PSG A/B e FM canais 1–8;
PSG C e FM canal 9 ficam reservados para efeitos.

## Plataforma e limitações

Alvo solicitado: MSX 2 ou superior, DOS 2, 64 KB de RAM (nenhum mapper
é usado), PSG e MSX-MUSIC/FM. O original é MSX1, mas esta recriação não
promete compatibilidade com MSX1. A RAM informada é total, não RAM livre
garantida. No build 6.80, `s__HEAP` está em 0xD5C4: 1.346 bytes até o topo da
TPA (0xDB06), compartilhados com a pilha e o buffer temporário de texto.
O menu só habilita a tela após terminar o desenho; suporte não usado a G2 e
sprites foi desativado para recuperar memória.
O diagnóstico atual não garante descobrir FM sem ROM de identificação.
Dispositivos incompatíveis recebem indicação e não iniciam o jogo. O percurso
O1–O4, da cela em R079 até a fuga pelo poço em R084, está implementado.
O5 começou com o desvio da pá/terra até o dinheiro em R140; R093 permanece
inacessível. As principais armadilhas letais encerram a partida e permitem
reiniciar; outras ações laterais ainda não foram implementadas. O comando
`DEBUG AUTO`, integrado ao executável, usa `ALCATRAZ.DBG` para percorrer a
solução de `RESOLVE.md`, verificar resultados e salas e permitir assumir o
controle com Esc. `DEBUG OBJETOS` exige `DEBUG MAPA` e desenha marcadores para
objetos/itens, personagens e perigos/armadilhas; Tab alterna com a legenda.
Em 6.80, os seis cenários de smoke, cinco cenários de idioma e dois testes do
modelo passaram. O teste de interação `run-game.ps1` ainda falha em português
ao verificar a resposta ao comando `L`; a interface até o fim da rota não foi
validada nesta build. `REINICIAR` limpa o progresso e os cheats, e `REBOOT`
retorna à seleção de idioma.

## Segmentação proposta

1. **Fundação:** diagnóstico, build reproduzível, versões e testes em emulador.
2. **Pesquisa:** inventariar salas, saídas, objetos, parser e condições;
   separar fatos verificados de hipóteses e registrar procedência; conferir
   o comportamento das demais ações além do percurso de referência.
3. **Motor:** estado, mapa, navegação, inventário, parser, ações e persistência;
   testes focados e comparação com o original.
4. **Apresentação:** identidade visual, interface em painéis e cenas;
   protótipo medido quanto a memória e tempo de desenho.
5. **Áudio:** compor e integrar música original em faixas ALCM v1, FM + PSG.
6. **Integração:** percursos, regressões, acessibilidade da leitura, testes em
   diferentes configurações e hardware real; empacotamento e distribuição.

## Conversas e decisões

### 2026-11-27

O usuário aprovou a construção gradual do mapa, identificada pelos marcos:

- **O1 — Base do mapa:** organizar as 140 posições e seus códigos de
  passagem direcionais em dados; preservar as três salas jogáveis e impedir
  a entrada nas demais até que suas cenas e regras sejam implementadas.
  **Concluído em 5.1:** dados gerados do BASIC, mapa separado do motor,
  560 saídas comparadas ao original e três salas testadas em dois idiomas.
  Os códigos futuros ainda não executam seus efeitos ou mudanças de estado.
- **O2 — Primeiro setor:** desde R077, chegar a R066 e R064, implementar
  o presidiário e o caminho até a serra em R024. **Concluído em 2026-11-28.**
- **O3 — Segundo setor:** implementar o caminho por R092 e R104, a serra e
  a porta em R035. **Concluído:** guarda subornável em R092, lanterna em
  R104, serra alimentada na tomada e porta norte cortável em R035. R093, a
  cadeira elétrica, permanece inacessível.
- **O4 — Fuga completa:** seguir [RESOLVE.md](https://github.com/wilsonpilon/alcatraz/blob/main/RESOLVE.md) até o poço e a vitória.
  **Concluído:** percurso implementado e testado no modelo em português e
  inglês; R093 permanece inacessível. A rota visual foi validada em build
  anterior, mas precisa de nova validação no build atual.
- **O5 — Exploração completa:** acrescentar desvios, armadilhas, alternativas
  e melhorias visuais; verificar a aventura completa. **Validado:** a rota
  completa de RESOLVE.md roda na interface do openMSX via `DEBUG AUTO`, de
  R001 até "VOCE ESCAPOU DE ALCATRAZ!" em R084, sem travar. Desvio da pá/terra
  até o dinheiro em R140, armadilhas fatais e reinício após morte
  implementados. **Pendentes (opcionais):** interações laterais extras, o
  pátio pós-poço do original e revisão visual geral.

Cada marco pode ser dividido em blocos menores, preferencialmente de 30 a
90 minutos, sem garantia de duração. Ao terminar um bloco coerente, validar,
atualizar este documento e `resume.txt`, fazer commit e sincronizar. Em caso
de interrupção, retomar do último ponto salvo e sincronizado; alterações ainda
não salvas ou enviadas podem ser perdidas. Isso não é salvamento de partida.
Os marcos O1–O5 identificam o plano, independentemente da versão X.Y.

O usuário solicitou uma solução para testar a conclusão do jogo. O percurso
validado do original passou a ser [RESOLVE.md](https://github.com/wilsonpilon/alcatraz/blob/main/RESOLVE.md). Junto com
`MAPA.md` e `MAPA.png`, é uma referência temporária mantida no repositório,
excluída dos ZIPs de release e a remover ao final do desenvolvimento.

O usuário pediu a sequência do guarda e a navegação por R078 e R077.
Implementadas as duas posições, as grades, a chave, a comida e as ações
do percurso inicial; objetos mantêm a sala em que foram deixados. Norte e
sul de R077 apontam para salas futuras e informam que ainda não estão prontas.

O usuário pediu iniciar o jogo pela cela: paredes de tijolos, chão azul,
teto cinza escuro, inventário, comandos e saídas. R079 foi implementada
com uma saída oeste para o corredor do guarda indicado, mas ainda não
acessível. O lençol pode ser manipulado e transformado em tiras e corda;
as demais salas e regras continuam futuras.

O usuário solicitou um manual inicial e um mapa visual das salas. O manual
distingue os controles existentes das regras do BASIC e dos planos; o PNG
mostra as 140 posições iniciais e as passagens direcionais como referência,
com aviso de spoilers.

O projeto parte do BASIC e de documentos locais, mas pretende uma recriação
gráfica no espírito da edição MSX2 de San Quentin. Solicitados MSX 2, DOS 2,
PSG e FM obrigatório (o requisito de mapper foi retirado depois); paleta vermelha, azul,
branca e preta; possível blues triste ou heavy metal. Versões seguem X.Y,
com Y por compilação e nomes de presos de Alcatraz por marco. Conta Copilot
preferida confirmada: `wilsonpilon`.

San Quentin foi encontrado em `E:\sanquentin` e examinado: SCREEN 5,
três painéis e FM + PSG são boas referências. Propõe-se SCREEN 5 para este
projeto. Inicialmente, os documentos de referência ficaram locais.

Na conversa seguinte, foi informada a autorização da Aleph para uso dos
livros e confirmada a permissão para publicar os materiais de terceiros.
As referências foram incluídas temporariamente em [docs](docs/README.md),
sem alteração; suas licenças serão normalizadas conforme necessário, em
contato com os autores.

Na revisão seguinte, foi solicitada a correção do carregamento da imagem
SC5 e confirmada a autorização para publicar a imagem fornecida e sua
conversão. Enter avança do diagnóstico compatível; Esc sai para o DOS.

Na conversa seguinte, foi solicitada a separação profissional do código por
responsabilidades: inicialização, diagnóstico e imagem SC5. (Uma abertura
de logotipo inicial chegou a existir e foi removida na versão 6.46.)

Na conversa seguinte, foi solicitada a tela de título com o logotipo
estilizado original sobre a imagem SC5, crédito ao autor e ao remake, e
espera pela tecla espaço. A listagem indicada `docs\intro.bas` estava vazia;
as coordenadas equivalentes foram encontradas em `docs\abertura.asc`.
O espaço abre uma tela provisória, pois o jogo ainda não existe. Animação
de tiros e música de introdução ficam para instruções futuras.

Na conversa seguinte, foi solicitada a exibição da fotografia antes do
desenho progressivo, uma cor mais suave e, se possível, letras e fontes
melhores. O logotipo mantém as formas originais reconhecíveis, agora em
terracota com sombra escura; os textos usam outra fonte MSXgl. Esc também
interrompe o desenho. A animação de tiros e a música continuam futuras.

Na conversa seguinte, o crédito do remake foi alterado para Wilson "Barney"
Pilon e centralizado na tela.

Na conversa seguinte, o usuário pediu uma rajada diagonal após Espaço, com
impactos de vidro e sons, seguida de uma pausa de cerca de dois segundos.
Os créditos e a instrução desaparecem antes dos tiros; o fundo original é
restaurado. Os efeitos usam PSG e FM. O usuário optou por adiar o SCC,
pois a detecção automática disponível pode alterar outros cartuchos.

Na conversa seguinte, o usuário aprovou os gráficos, pediu tiros mais
encorpados e decidiu eliminar o suporte a SCC e sua linha no diagnóstico.
Os disparos combinam ruído PSG com corpo e percussão de bumbo e caixa FM.

Na conversa seguinte, o usuário definiu a adaptação do labirinto para salas
interconectadas, com parser textual e interface no estilo de San Quentin.
Na metade superior ficam cena à esquerda e inventário desenhado à direita;
na inferior, mensagens e comando. O usuário enviará o mapa completo.

### Estudo comparativo: San Quentin e Alcatraz

- Em `E:\sanquentin\src\sq_game_ui_msx2.c`, SCREEN 5 usa 256 × 212
  pixels: a cena ocupa aproximadamente x=5..125 e y=20..102; o inventário
  ocupa o painel direito. A faixa de mensagens tem nove linhas de até 40
  caracteres, e a entrada fica separada na base. F1–F4 enviam as direções.
- A cena de San Quentin é composta por primitivas gráficas e pode mudar
  conforme o estado; o inventário apresenta ícones de 16 × 16 e nomes,
  com até três itens visíveis. A interface redesenha os painéis quando
  localização, condições ou objetos mudam, e rola o texto usando o VDP.
  Esses números são referência, não limites já decididos para Alcatraz.
- Em San Quentin, `sq_input.c`, `sq_parser.c`, `sq_engine.c` e
  `sq_game.c` separam entrada, interpretação, regras e ciclo do jogo.
  O parser de San Quentin aceita prefixos; isso não define automaticamente
  a linguagem do remake de Alcatraz.
- Em `docs\alcatraz.asc`, o BASIC guarda o labirinto em `PO$`, com quatro
  códigos direcionais por posição. A movimentação consulta esses códigos,
  que também podem ser alterados por ações. Objetos são associados a
  coordenadas ou ao inventário em `SU$`; comandos podem envolver verbo e
  até dois objetos, e flags controlam condições como luz e equipamentos.
  Preservar essas dependências exige estudar as ações e os pontos de
  passagem antes de agrupar posições em salas.
- A pesquisa posterior confrontou os mapas recebidos com o BASIC e é
  registrada abaixo; a implementação dos setores segue os marcos O1–O5.

### Mapa e levantamento do BASIC

O usuário forneceu o roteiro ilustrado, o mapa e uma imagem colorida, e
pediu uma sala por posição, inclusive trechos vazios de corredores, com
objetos que possam ser deixados e encontrados novamente. O mapa de
referência conserva as 140 posições da grade, inclusive a posição isolada
da cadeira elétrica, e indica conexões direcionais, bloqueios e armadilhas.
Os pontos numerados do roteiro são associados às salas sem inventar nomes
para os corredores.

- [MAPA.md](https://github.com/wilsonpilon/alcatraz/blob/main/MAPA.md): desenho e tabela de salas e passagens iniciais.
- [REFERENCIA_ORIGINAL.md](REFERENCIA_ORIGINAL.md): parser, 24 verbos,
  35 substantivos, 55 despachos e fragmentos literais das mensagens.
- [RESOLVE.md](https://github.com/wilsonpilon/alcatraz/blob/main/RESOLVE.md): caminho de fuga por salas. O percurso foi
  executado no openMSX com 273 eventos e chegou à vitória na versão BASIC
  em inglês; isso não valida todas as regras nem implementa o remake.

As referências são geradas da listagem portuguesa `docs\alcatraz.asc`;
`docs\alcatraz.bas` contém a versão em inglês usada no teste em emulador.
A limitação original de seis objetos, os efeitos locais sobre passagens e
o descarte persistente foram registrados, não assumidos como já implementados.

Na conversa seguinte, o usuário pediu as duas línguas e uma escolha com
bandeiras no início do programa. A seleção usa setas e Enter, com Esc
para sair; diagnóstico, título, erros de imagem e tela provisória foram
traduzidos. Mensagens anteriores à seleção continuam em português.
Naquele momento, o jogo e seu parser bilíngue permaneciam pendentes.

### 2026-11-28

O usuário iniciou O2. Implementado o primeiro setor desde R077 até R066 e
R064, incluindo os corredores intermediários, as grades de R066, o
presidiário e o trajeto até a serra em R024. A troca `DE COMIDA PRESIDIARIO`
consome a comida e concede dinheiro; cobertor e serra podem ser pegos,
deixados e recuperados. As salas deste trajeto identificam sua posição; o
restante do mapa continua bloqueado. Teste automatizado no openMSX percorre
R077 → R063 → R049 → R050 → R051 → R052 → R066 → R065 → R064 → R065 →
R066 → R052 → R038 → R024 nos dois idiomas, incluindo a trava e a troca.
O2 concluído.

O usuário solicitou seguir para O3. Implementados os corredores entre R024,
R092, R104 e R035; em R092, o dinheiro suborna o guarda e libera a saída
sul, enquanto a passagem para a cadeira elétrica em R093 permanece fechada.
Em R104, a lanterna pode ser obtida. Em R035, a serra conectada à tomada e
ligada corta a porta norte; R021 permite conferir a passagem e voltar.
Testes openMSX percorreram e validaram as ações em português e inglês.
O3 concluído; O4 é o próximo marco.

### O4 — fuga até o poço

Implementada a continuação desde R035 até R084: lanterna e escuridão,
jornal/fósforos, cobertor/fogo, água/alarme, espelho/feixe, gravador/cães,
baralho/carcereiro e corda/poço. Os bloqueios só liberam após resolver cada
ação, e R093 continua bloqueada. Um teste nativo compila o modelo em C e
percorre a solução completa em português e inglês, incluindo passagens
bloqueadas antes de resolver os enigmas. Os testes do mapa também foram
atualizados. O build 6.1 foi recompilado com sucesso após os últimos ajustes
visuais, sem incrementar a versão. A validação openMSX desta etapa não
alcançou a tela inicial, portanto não confirma nem reprova a rota O4 na
interface.

### O5 — desvio da pá e do dinheiro

Iniciado o primeiro desvio opcional citado em `RESOLVE.md`: salas R040, R054,
R068, R125, R126, R139 e R140 liberadas; a pá em R040 abre a passagem sul de
R112, permitindo alcançar o dinheiro em R140 como alternativa à troca com o
presidiário. R093 permanece bloqueada; as outras salas estão acessíveis. O
teste nativo percorre o desvio nos dois idiomas, verifica a passagem antes e
depois de cavar e confirma o uso do dinheiro no guarda.

Armadilhas letais agora encerram a partida e mostram uma opção de reinício:
**S** em português ou **Y** em inglês reinicia; **N** ou **Esc** sai. Foram
incluídos cadeira elétrica, escuridão, fogo, alarme, feixe, cães, carcereiro,
poço sem corda, água/bebida contaminada e ações fatais contra pessoas. A
rota do autoplayer de debug é gerada de `RESOLVE.md` e confere resultado e
posição após cada comando. O autoplayer agora faz parte do `alcatraz.com`:
`DEBUG AUTO` lê a rota de `ALCATRAZ.DBG` (gerado pelo build) e Esc transfere o
estado atual ao controle manual; `DEBUG MAPA` mostra o mapa completo e
Tab/`MAPA` o minimapa de salas visitadas (validados no openMSX). Para caber no
TPA do MSX-DOS 2 (topo 0xDB06) buffers foram compartilhados e a abertura usa
a fonte Sample6. As interações laterais (E1: RASGUE, COMA, JOGUE, QUEBRE,
ABRA PORTA, AMARRE CORDA CAMA, COLOQUE LENCOL CAMA, COLOQUE AGUA FOGO), o pátio
(E2, já coberto pela rota) e a revisão visual (E3, incluindo novos ícones 8x8 dos
22 itens) foram concluídos. `DEBUG OBJETOS` complementa o mapa completo com
ícones por sala e uma legenda alternada por Tab. O logotipo de abertura inicial
foi removido (6.46), liberando ~6 KB de pilha/dados, e o requisito de mapper
foi retirado: o jogo usa apenas 64 KB de RAM. Player PSG+FM lê faixas em blocos
de 64 bytes; efeitos de ações, movimento, morte e fuga usam canais reservados.
O teste openMSX confirma atividade nos dois chips, recarga do buffer e efeitos
PSG+FM. No build 6.82, `s__HEAP` começa em 0xD8AC, restando 602 bytes até o
topo da TPA (0xDB06), compartilhados com a pilha e o buffer de texto. Formato
ALCM v1 definido e validado; tema original de abertura integrado. Próxima fase:
compor as músicas das salas e revisar o teste de interação do jogo. A
compilação e os 12 testes automatizados passaram; o teste openMSX `-RoomOnly`
falhou ao enviar `DEBUG ROOM`, com repetição de letras na captura. O build
copia os arquivos MSX-DOS 2 locais de `MSXgl\projects\targets\emul\dos2`
para `out\disk`, mas o pacote de release não os distribui.
