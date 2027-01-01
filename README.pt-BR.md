![Ghostbusters: The Video Game Remastered, correção para ultrawide](assets/cover.jpg)

# Ghostbusters: The Video Game Remastered Ultrawide Fix

[English](README.md) | **Português**

Um mod para a versão Steam que corrige o campo de visão, a HUD e os vídeos em telas ultrawide (21:9 e 32:9) e desbloqueia o FPS.

## ⬇️ [Baixar GBFix.zip](https://github.com/Vevo999/Ghostbusters-Remastered-Ultrawide-Fix/raw/main/download/GBFix.zip)

<sub>Versão 1.3 · Windows · versão Steam</sub>

> **Situação:** a versão 1.3 já abriu no jogo real em um PC, em 3440x1440 (21:9), com todas as correções registradas como ativas. Ainda não foram testados o jogo do início ao fim, 32:9 e Linux/Steam Deck.

## O que ele faz

| | Jogo original | Com o mod |
| --- | --- | --- |
| **Campo de visão** | Imagem mais larga, mas a câmera parece próxima | Abre mais em ultrawide, com uma barra para ajustar durante o jogo |
| **HUD** | Cortada em cima e embaixo | Aparece inteira e vai até as laterais |
| **Vídeos** | Pequenos, com bordas pretas em volta | Maiores, sem cortar nada |
| **FPS** | Até 120, e 30 nos menus | Sem limite durante o jogo, 60 nos menus |
| **Janela** | Depende das opções do jogo | Sem borda, do tamanho do monitor |
| **Borrão em golpes e granulado** | Ligados | Desligados |
| **Filtro anisotrópico** | 1x | 16x |

Nenhum arquivo do jogo é modificado: as mudanças são feitas na memória, com o jogo aberto.

## Instalar

1. **Feche o jogo.**
2. **[Baixe o zip](https://github.com/Vevo999/Ghostbusters-Remastered-Ultrawide-Fix/raw/main/download/GBFix.zip)** e extraia.
3. Na Steam, clique com o botão direito no jogo e escolha **Gerenciar > Explorar arquivos locais**.
4. Copie **`dinput8.dll`** e **`gbfix.ini`** para essa pasta, ao lado do `ghost.exe`.
5. Abra o jogo e escolha **a resolução do seu monitor** nas opções. Com outra resolução, a imagem fica esticada.

**Funcionou?** Abra o `gbfix.log`, que aparece na mesma pasta. Todas as correções devem dizer `ativado`.

## Ajustar o campo de visão

| Teclas, durante o jogo | O que fazem |
| --- | --- |
| **Ctrl** e **+** (ou Page Up) | Abre a visão |
| **Ctrl** e **-** (ou Page Down) | Fecha a visão |
| **Ctrl + Home** | Volta ao automático |

Uma barra aparece na tela e a sua escolha fica salva.

## Configurações (opcional)

Feche o jogo, edite o `gbfix.ini` com o Bloco de Notas e salve.

| Opção | Padrão | O que faz |
| --- | --- | --- |
| `UnlockFPS` | `1` | 1 = ignora as travas de 30/60/120 FPS. 0 = deixa como o original. |
| `FPSLimit` | `0` | Limite de FPS durante o jogo. 0 = sem limite. Se a física ou as animações ficarem estranhas, use 120 (o máximo original). |
| `MenuFPS` | `60` | Limite de FPS em menus, pausa e carregamento (o original é 30). |
| `VSync` | `0` | 0 = desligado, 1 = ligado, -1 = não mexer. |
| `FOVMultiplier` | `0` | Campo de visão. 0 = automático (16:9 = 1.0, 21:9 = 1.25, 32:9 = 1.3). No jogo: Ctrl e + ou -, Ctrl+Home = automático. |
| `FixHUD` | `2` | HUD: 0 = original (cortada), 1 = centralizada em 16:9, 2 = espalhada até as laterais. |
| `HUDMaxAspect` | `2.4` | Largura máxima da HUD. 2.4 = 21:9. Em telas 32:9, use 3.6 para ir até a borda. |
| `VideoMode` | `1` | Vídeos: 0 = original, 1 = maior, sem cortar nada, 2 = preenche a tela, cortando em cima e embaixo. |
| `Borderless` | `1` | 1 = janela sem borda do tamanho do monitor. 0 = não mexer. Use no menu do jogo a resolução do monitor. |
| `MotionBlur` | `0` | Borrão da tela em golpes e impactos. 0 = desligado, 1 = original. |
| `FilmGrain` | `0` | Granulado. 0 = desligado, 1 = original. |
| `Anisotropic` | `16` | Filtro anisotrópico, de 1 a 16 (o original é 1). 0 = não mexer. |

## Problemas?

- **O log diz `Versao do ghost.exe desconhecida`:** o seu `ghost.exe` é de outra versão, então o mod não alterou nada. Ele funciona só com a versão Steam de novembro de 2020.
- **Não existe `gbfix.log`:** os arquivos estão na pasta errada. Eles precisam ficar ao lado do `ghost.exe`.
- **Física ou animações estranhas:** use `FPSLimit=120`. A física acima de 120 FPS não foi verificada.
- **Imagem esticada:** escolha no jogo a resolução do seu monitor.
- **Faixas pretas nas laterais dos vídeos:** é o esperado, porque nada é cortado. `VideoMode=2` preenche a tela, mas corta em cima e embaixo.
- **Outro problema:** [abra uma issue](https://github.com/Vevo999/Ghostbusters-Remastered-Ultrawide-Fix/issues) com o `gbfix.log`, a sua resolução e uma captura de tela.

## Remover

Apague `dinput8.dll`, `gbfix.ini` e `gbfix.log`.

## Compilar

Com o MinGW-w64, dentro da pasta [`src`](src):

```
x86_64-w64-mingw32-g++ -O2 -std=c++17 -static -shared -s -o dinput8.dll gbfix.cpp dinput8.def
```

## Créditos

Este é um mod de fã, não oficial, sem vínculo com os donos do jogo nem aprovação deles. Você precisa ter a sua própria cópia [do jogo](https://store.steampowered.com/app/1449280/). Ghostbusters, o logo, os personagens e as artes pertencem aos seus donos. A capa usa a arte oficial do jogo na Steam.
