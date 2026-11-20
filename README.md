# GT Advance 3: Pro Concept Racing no ROG Ally

O atalho **GT Advance 3: Pro Concept Racing (GBA)** executa a tradução nativa x86-64 do cartucho americano no Bazzite. O projeto usa GBA-Recomp v0.4. O runtime implementa os dispositivos do GBA e usa o interpretador para trechos ainda sem tradução.

## Imagem e velocidade

A superfície de corrida tem 1920×1080 pixels. O renderizador lê a transformação da pista em cada linha do GBA, interpola a projeção entre linhas e consulta o mapa de texturas para cada pixel de saída da pista. A pista, a paisagem e os sprites ganham espaço à esquerda e à direita. Os carros, letras e desenhos usam a arte original. Os menus distribuem o espaço adicional no fundo e mantêm as proporções dos elementos.

Os adversários usam os sprites do cartucho reprojetados a partir da textura de origem na superfície de 1920×1080. O filtro considera a transparência da carroceria e a ordem de desenho em relação à pista, ao carro do jogador e ao painel. Na corrida rápida de Hornet, a largada e os carros se afastando foram comparados nos quadros 2.530, 2.650, 2.690 e 2.720. Na amostra do quadro 2.650, a etapa de renderização completa levou 2,6 ms em média em 100 repetições no Ally.

O velocímetro apresenta km/h dentro do conta-giros. Ele converte a velocidade em mph pelo fator 1,609344, arredonda para o inteiro mais próximo e desenha os algarismos com os sprites e a paleta do cartucho. A unidade aparece na camada original do painel, com a pista visível entre as letras. No replay de teste, o quadro 2.830 passa de 38 mph para 61 km/h. No quadro 3.040, o painel exibe 100 km/h.

No painel interno, a janela e a saída do renderizador mediram 1920×1080. A sessão de corrida apresentou 59,9 quadros por segundo em uma amostra de 15 segundos. O atalho também pede 1920×1080 à Steam para a saída externa. O teste de hardware foi feito no painel interno.

## Controles e save

| Controle | Função |
| --- | --- |
| RT | Acelerar |
| LT | Frear |
| Analógico esquerdo ou direcional | Dirigir |
| A / B | Confirmar / voltar |
| Start | Pausar a corrida |

Os gatilhos acionam os comandos digitais do cartucho. O jogador confirmou os dois gatilhos e a direção no controle físico. O save fica em `rom/gt-advance-3.sav`.

## Reproduzir com sua própria cópia

1. Use Linux x86-64 com os pré-requisitos de compilação do GBA-Recomp v0.4, incluindo Rust, Cargo e um compilador C. Consulte o [projeto original](https://github.com/JRickey/gba-recomp).
2. Coloque seu cartucho em `rom/gt-advance-3.gba`. A revisão USA compatível tem SHA-256 `f583ea5911c963774f8f26941c6cc4c5512d4586c2933fdd8829124041535c03`.
3. Faça checkout do commit `de4edf59b872d887046d6a3b005e2df551b6d44c` do GBA-Recomp em uma pasta de compilação separada. Execute `bash project/compilar.sh /caminho/do/gba-recomp` a partir desta instalação. Isso adapta o runtime e gera, localmente, a biblioteca nativa da sua cópia.
4. Adicione `jogar.sh` à Steam como jogo não Steam e selecione 1920×1080 nas propriedades do atalho. O inicializador abre diretamente o executável Linux. No Ally, a instalação usa `~/Games/GTAdvance3`.

As adaptações de apresentação partem do trabalho de 1080p do V-Rally para GBA. A projeção da pista e a leitura do velocímetro deste projeto são específicas do GT Advance 3.

## Cobertura da tradução

A biblioteca final tem 16.913 blocos x86-64. Um replay de 4.000 quadros produziu o mesmo hash de referência antes e depois da ampliação da tradução. O arquivo de rótulos contém endereços de entrada de código.
