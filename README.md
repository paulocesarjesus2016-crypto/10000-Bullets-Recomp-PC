# 10.000 Bullets — BulletsRecomp (PC nativo)

Port nativo para Windows do jogo **10.000 Bullets** (PlayStation 2, disco PAL **SLES-53481**) com **launcher próprio em C++/Win32** e build em C++20.

O projeto **não inclui nem redistribui o jogo**: o runner nativo (`ps2run.exe`) é gerado na sua máquina a partir da sua ISO, usando o backend de recompilação estática [ps2nr — exoteric33/ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) (GPL-3.0, commit fixado `8e7b63b14a41a3b0996bb54e551362510e2cef4e`).

> **Status: beta 0.1.0** — o jogo compila, abre pelo launcher e roda em janela a 50 fps (PAL) até o menu de opções, o início de *New Game*, a cutscene de abertura do Capítulo 1 e a tela de mapa ("Italy" / Clube Orchidea). O gameplay de ação em si (tiros, inimigos, missões) e a gravação no memory card **ainda não foram verificados**. Veja [Estado verificado](#estado-verificado-beta-010) e [Limitações conhecidas](#limitações-conhecidas).

---

## Índice

- [Estado verificado (beta 0.1.0)](#estado-verificado-beta-010)
- [Como funciona](#como-funciona)
- [Estrutura do projeto](#estrutura-do-projeto)
- [Requisitos](#requisitos)
- [Instalação e build](#instalação-e-build)
- [Usando o launcher](#usando-o-launcher)
- [Configurações](#configurações)
- [Atalhos e controles no jogo](#atalhos-e-controles-no-jogo)
- [Arquivos gerados](#arquivos-gerados)
- [Solução de problemas e limitações conhecidas](#limitações-conhecidas)
- [Autoteste (selftest)](#autoteste-selftest)
- [Aviso legal e licenças](#aviso-legal-e-licenças)
- [Créditos](#créditos)

---

## Estado verificado (beta 0.1.0)

Tudo abaixo foi executado e conferido nesta máquina (Windows 11, Ryzen 7 5700G, 32 GB RAM, RTX 3060, Direct3D 12) em 27/12/2026.

| Item | Resultado |
|---|---|
| Setup do backend + toolchain portátil | `scripts\setup-backend.ps1` ok (toolchain ~975 MB; backend raso de ~24 MB) |
| Build do jogo (`scripts\build-game.ps1` / `port.sh 10000bullets ... --native-only --frames 3600 --rounds 8`) | exit 0; 373 unidades C++ geradas; 32 programas VU1; `ps2run.exe` com ~92,9 MB |
| Build a partir de pasta limpa (sem `backend/`, como num clone novo) | `scripts\build.ps1 -Iso ...` exit 0 em ~8 min nesta máquina (clone raso do backend + download do toolchain + compilação); gerou `ps2run.exe` (92.882.944 bytes) e `BulletsRecomp.exe`; autoteste 16/16 e jogo aberto e fechado pelo launcher dessa pasta |
| Launcher (`scripts\build-launcher.ps1`) | `BulletsRecomp.exe` (C++20/Win32, estático, ~3,3 MB) compilado com MinGW-w64 g++ 16.2 |
| Autoteste (`BulletsRecomp.exe --selftest`) | **16 de 16 PASS**, exit 0 (inclui validação da ISO real `J:\JOGOS PS2\10.000 BULLETS.iso`) |
| Clicar em **Jogar** no launcher | `ps2run.exe` inicia, janela "10.000 Bullets" abre, jogo fecha limpo ao fechar a janela; `saves\logs`, `saves\keys.ini` e `saves\states` são gerados |
| Jogo em janela | 50 fps (PAL) estáveis; OSD com CPU ~28–52%, GPU ~7–21%, RAM ~420 MB, áudio ~75–103 ms |
| Progressão observada no jogo (teclas enviadas à janela: `Espaço`/`Enter` = Cross, `Esc` = Start) | tela de modo de vídeo (PAL 50/60 Hz) → verificação do memory card → logos (Procyon Studio, Blue Moon Studio, Taito) → título "10.000 BULLETS / PRESS START BUTTON" → menu (NEW GAME / LOAD GAME DATA / OPTION) → tela de OPTION navegável → New Game → textos de abertura e "Chapter 1" → cutscene com diálogos (Judas, Crow, Reiko, Master) → tela de mapa "Italy" com Clube Orchidea (MOVE / SKILL EDIT / SAVE / LOAD) |
| Fechar a janela do jogo | encerramento limpo (log: `[ee] stopped ... window closed`), sem processos órfãos |

### O que ainda NÃO foi verificado

- Gameplay de ação propriamente dito (andar atirando, inimigos, missões, HUD de jogo).
- Memory card: nos testes o cartão foi apenas lido (0 páginas escritas); formatar/gravar/recarregar save não foi testado, e `saves\memcard.ps2` só é gravado quando o jogo altera o cartão.
- Combinações de configurações diferentes do padrão (renderizador PCSX2, widescreen, fullscreen, run-ahead, velocidade do EE, idiomas forçados).
- Áudio: o dispositivo abre e o som toca sem falhas aparentes no log (0 underruns), mas a qualidade/conteúdo não foi avaliado.
- Sessões longas, estabilidade em outras GPUs/Windows e uso de controles (o log reconhece os pads conectados; os testes enviaram teclado).
- O build limpo foi testado nesta mesma máquina, que já tinha Git para Windows e MinGW-w64 instalados. O `BulletsRecomp.exe` do release já vai compilado; o MinGW só é exigido para recompilar o launcher.

---

## Como funciona

1. O **launcher** valida a ISO escolhida (ISO 9660, `CD001` no setor 16, `SYSTEM.CNF`, `BOOT2`, serial **SLES-53481**, `VMODE = PAL`, volume e tamanho).
2. **Preparar / Compilar** chama `scripts\build-game.ps1`, que roda o pipeline `scripts/port.sh` do backend:
   - extrai o executável PS2 (`SLES_534.81`) do disco;
   - traduz o código MIPS de 373 unidades para C++ (`backend\generated\10000bullets`);
   - faz uma exploração headless (`--frames 3600 --rounds 8`) para achar pontos de entrada e programas VU;
   - compila o runner nativo `backend\build\native-10000bullets\ps2run.exe` (runtime C++20 + renderer GS).
3. **Jogar** executa o `ps2run.exe` com a sua ISO, `--game-dir`, `--quick-dir saves`, `--memcard saves\memcard.ps2`, `--window`/`--fullscreen` e as opções escolhidas.
4. Em modo janela, o runtime usa **tradução ao vivo** (`ee-live`, `vu1-live`, `iop-live` em `backend\games\10000bullets\`): código que o build não conhece é traduzido em segundo plano com o `clang++` do toolchain portátil. É isso que permite passar do ponto onde a exploração headless para (veja [Limitações conhecidas](#limitações-conhecidas)).

O build inteiro é feito com o toolchain portátil que o próprio backend baixa (llvm-mingw/clang 23.1.1, CMake 4.4.4, Ninja 1.13.2, Python 3.13.16, MinGit e BusyBox) — não é preciso instalar Visual Studio, CMake, Python etc.

---

## Estrutura do projeto

```text
BulletsRecomp/
├── BulletsRecomp.exe          launcher nativo (gerado pelo build; não vai para o Git)
├── launcher.ini               configurações do launcher (gerado; caminho da ISO desta máquina)
├── launcher/
│   ├── core.hpp / core.cpp    INI, validação de ISO, keys.ini, plano de execução, ProcessRunner
│   ├── main.cpp               interface Win32 (abas Início, Configurações, Logs, Sobre)
│   ├── selftest.cpp           autoteste (--selftest)
│   ├── resources.rc           ícone, manifesto e VERSIONINFO
│   ├── app.manifest           Common Controls 6 + DPI
│   └── app.ico                ícone (gerado por scripts\make-icon.ps1)
├── scripts/
│   ├── setup-backend.ps1      baixa o backend (commit fixado) + toolchain portátil + compila ferramentas
│   ├── build-game.ps1         gera e compila o runner nativo a partir da ISO
│   ├── run-port.sh            wrapper bash que joga toda a saída do port.sh num log
│   ├── build-launcher.ps1     compila o BulletsRecomp.exe com MinGW-w64
│   ├── make-icon.ps1          gera launcher\app.ico
│   ├── build.ps1              build completo (backend + jogo + launcher)
│   └── run.ps1                abre o launcher (compila antes se o .exe não existir)
├── backend/                   clone raso de exoteric33/ps2-native-recomp + toolchain + build (fora do Git)
│   ├── games/10000bullets/    ELF extraído, VU, logs de exploração e caches *-live
│   ├── generated/10000bullets/ C++ gerado a partir do ELF (~93 MB, fora do Git)
│   └── build/native-10000bullets/ps2run.exe  runner nativo (fora do Git)
├── saves/                     dados de execução (fora do Git)
│   ├── keys.ini               opções de imagem/som + teclas (o launcher grava; o F1 no jogo também)
│   ├── logs/                  launcher-*.log, build-*.log, ps2run_*.log
│   ├── states/                gravação de inputs e estados rápidos
│   └── memcard.ps2            memory card virtual (criado quando o jogo grava nele)
├── .gitignore
└── README.md
```

Tudo o que é derivado do jogo (`backend/`, `BulletsRecomp.exe`, `saves/`, logs, `launcher.ini`) fica fora do controle de versão.

---

## Requisitos

- **Windows 10/11 x64** (Direct3D 12; o backend também aceita Vulkan/OpenGL via `PS2_GPU_BACKEND`).
- **ISO PAL de 10.000 Bullets** (serial `SLES-53481`) que você possua. A ISO usada nos testes: 1.452.408.832 bytes, volume `PS2`, `SYSTEM.CNF` com `BOOT2 = cdrom0:\SLES_534.81;1`, `VER = 1.01`, `VMODE = PAL`.
- **Git para Windows** no PATH (usado na primeira vez para baixar o backend; o `bash` do toolchain portátil vem depois junto com o backend).
- **MinGW-w64 (g++ 13+ e windres)** apenas se for recompilar o launcher. O release traz o `BulletsRecomp.exe` pronto; o `scripts\build-launcher.ps1` procura o g++ em `C:\mingw64\mingw64\bin`, `C:\msys64\mingw64\bin`, `C:\mingw64\bin`, `C:\msys64\ucrt64\bin` ou no PATH.
- **Espaço em disco**: ~1 GB do toolchain portátil + ~0,9 GB de backend/build (cerca de 2 GB no total).
- Internet na primeira preparação (download do backend e do toolchain portátil).

---

## Instalação e build

### Opção A — pelo launcher (recomendado)

1. Baixe o release (ou clone o repositório) e mantenha a pasta do projeto com `BulletsRecomp.exe`, `scripts\` e `launcher\`.
2. Abra o **`BulletsRecomp.exe`**.
3. Na aba **Início**, clique em **Procurar...** e escolha sua ISO PAL (`SLES-53481`), ou em **Detectar ISO**: ele procura em discos locais (C:–N:) nas pastas `JOGOS PS2`, `PS2`, `ISOs`, `Games`, `Jogos` e na raiz por um `.iso` de mais de 400 MB com "bullet", "10.000" ou "10000" no nome e que passe na validação.
4. Clique em **Preparar / Compilar**. Na primeira vez o launcher chama `scripts\build-game.ps1`, que baixa o backend e o toolchain (~1 GB) e depois gera e compila o runner. O progresso aparece no log ao vivo da aba Início e em `saves\logs\build-*.log`.
5. Quando aparecer **"Port compilado: ...\ps2run.exe"**, clique em **Jogar**.

### Opção B — pela linha de comando

```powershell
# build completo (backend + jogo + launcher); na primeira vez baixa backend e toolchain
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build.ps1 -Iso "D:\ISOs\10.000 BULLETS.iso"

# abrir o launcher depois
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\run.ps1

# só o jogo
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build-game.ps1 -Iso "D:\ISOs\10.000 BULLETS.iso"

# só o launcher
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build-launcher.ps1
```

Parâmetros úteis:

| Script | Parâmetros |
|---|---|
| `scripts\build.ps1` | `-Iso <iso>`, `-Name <nome>` (padrão `10000bullets`), `-Setup` (força reconfigurar backend), `-RebuildGame`, `-RebuildLauncher`, `-SkipGame`, `-SkipLauncher`, `-NoExplore`, `-Widescreen`, `-Frames <N>` (padrão 3600), `-Rounds <N>` (padrão 8) |
| `scripts\build-game.ps1` | `-Iso <iso>` (obrigatório), `-Name`, `-Frames`, `-Rounds`, `-NoExplore`, `-Widescreen`, `-LogFile <arquivo>` |
| `scripts\setup-backend.ps1` | sem parâmetros; baixa o commit fixado do backend e o toolchain, e compila as ferramentas |
| `scripts\build-launcher.ps1` | `-Compiler <g++.exe>`, `-Windres <windres.exe>`, `-Output <arquivo>` |
| `scripts\run.ps1` | `-Wait` (espera o launcher fechar) |

Sem `-Iso`, o `build.ps1` usa o caminho salvo em `launcher.ini` (aba Configurações → Salvar, ou a ISO escolhida na aba Início). O `build-game.ps1` também roda o `setup-backend.ps1` sozinho se o backend/toolchain ainda não existirem. Nesta máquina, o build completo a partir de uma pasta limpa levou cerca de 8 minutos, já incluindo o download do toolchain (~975 MB).

O backend fica em `backend/` e é ignorado pelo Git. Para atualizar futuramente, troque o commit em `scripts\setup-backend.ps1` (`-Commit`) e rode com `-Setup`.

---

## Usando o launcher

O `BulletsRecomp.exe` é um executável Win32 nativo (Unicode, sem dependências de runtime) com quatro abas:

- **Início** — caminho da ISO + **Procurar...** / **Detectar ISO**; linha de status da ISO (válida, serial, região, versão, tamanho, volume); indicação do runner compilado; botões **Jogar**, **Preparar / Compilar** e **Cancelar compilação**; barra de progresso; status; e o painel **Atividade** com a saída ao vivo da compilação e do jogo.
- **Configurações** — opções de vídeo, áudio e avançadas (tabela abaixo) e os botões **Salvar configurações**, **Abrir keys.ini** e **Restaurar padrões**.
- **Logs** — saída da sessão atual, além de **Abrir pasta de logs**, **Abrir log do jogo** e **Limpar**.
- **Sobre** — resumo do funcionamento, atalhos, arquivos, créditos e licenças.

Comportamento importante:

- As opções de **Configurações** são gravadas em `launcher.ini` e aplicadas como um bloco gerenciado dentro de `saves\keys.ini` (marcador `# --- opcoes aplicadas pelo BulletsRecomp launcher ---`). O resto do `keys.ini` (teclas, comentários, ajustes feitos pelo F1 no jogo) é preservado; abrir o jogo e sair não apaga o que você mudou nas Configurações.
- **Jogar** usa o runner já compilado; se ele não existir, use **Preparar / Compilar**.
- Durante compilação ou jogo, **Cancelar compilação** / fechar a janela encerra o processo filho (e seus descendentes) por um Job Object do Windows. O processo `ps2run.exe` também pode ser fechado pelo "X" da janela do jogo, encerrando de forma limpa.
- O launcher grava logs em `saves\logs\launcher-AAAAMMDD-HHMMSS.log` e `saves\logs\build-AAAAMMDD-HHMMSS.log`.

---

## Configurações

### Tabela da aba Configurações

| Grupo | Opção | Valores (padrão em negrito) | Onde é aplicado |
|---|---|---|---|
| Vídeo | Renderizador | **Clássico (renderer próprio)**, PCSX2 GS (mais preciso) | `keys.ini` → `renderer` |
| Vídeo | Escala interna | **1x** … 4x (Clássico) / 1x … 8x (PCSX2) | `keys.ini` → `scale` |
| Vídeo | Aparência da imagem | Crisp, Crisp + bordas suaves, Soft, Soft + bordas suaves, Sharp, **Sharp + bordas suaves** | `keys.ini` → `look` |
| Vídeo | Nitidez dos gráficos 2D | Soft, **Sharp**, Sharpest | `keys.ini` → `sharp_2d` |
| Vídeo | Desentrelaçamento | **Automático**, Desligado, Blend | `keys.ini` → `deinterlace` |
| Vídeo | Apresentação / VSync | **Automático**, FIFO (VSync), Mailbox, Immediate (menor latência) | variável `PS2_PRESENT_MODE` |
| Vídeo | Tela cheia (fullscreen) | **desmarcado** | argumento `--fullscreen` / `--window` |
| Vídeo | Widescreen 16:9 | **desmarcado** | `keys.ini` → `widescreen` + argumento `--widescreen` |
| Áudio | Volume | **100%** (0–100) | `keys.ini` → `volume` |
| Áudio | Silenciar o som | **desmarcado** | `keys.ini` → `mute` |
| Áudio | Silenciar em segundo plano | **desmarcado** | `keys.ini` → `mute_in_background` |
| Avançado | Run-ahead | **Desligado**, 1 quadro, 2 quadros | argumento `--run-ahead N` |
| Avançado | Velocidade do Emotion Engine | **100%**, 125%, 150%, 175%, 200%, 250%, 300%, 350%, 400% (+ valor personalizado) | variável `PS2_EE_SPEED` |
| Avançado | Idioma dos textos | **Automático (menu do jogo)**, English, Français, Deutsch, Italiano, Español | argumento `--language xx` |

Observações:

- A API do runtime aceita os códigos de idioma `ja, en, fr, es, de, it, nl` (ou números 1–7); o launcher expõe os seis idiomas do disco PAL. Português não faz parte dos idiomas do jogo, por isso não aparece.
- `PS2_SCALE`, `PS2_GS` e `PS2_SHARP_2D` definidas no ambiente vencem o `keys.ini` (comportamento do backend, útil para depuração).
- As opções de run-ahead, velocidade do EE, apresentação e idioma são passadas só na execução, sem gravar no `keys.ini`.

### Arquivos de configuração

- `launcher.ini` — caminho da ISO, nome do jogo e as opções da janela (formato `[game]`, `[video]`, `[audio]`, `[advanced]`). Fica ao lado do `BulletsRecomp.exe`.
- `saves\keys.ini` — opções de imagem/som e todos os atalhos/controles. Pode ser editado à mão ou pelo F1 dentro do jogo. O bloco do launcher fica no topo; as linhas abaixo (atalhos, dispositivos, etc.) continuam suas.

---

## Atalhos e controles no jogo

Teclas do programa (fixas, não remapeáveis):

| Tecla | Função |
|---|---|
| **F1** | Menu rápido: salvar/carregar, aparência da imagem, resolução, tela cheia, som, mostrar/alterar teclas, sair |
| **F2** | Alterna a aparência da imagem |
| **F5** | Quick save (estado rápido) |
| **F8** | Quick load (estado rápido) |
| **F9** | Gera o relatório de problema nos logs |
| **F11** | Alterna tela cheia |

Controles padrão de teclado/mouse (podem ser trocados pelo F1 → Change keys, que regrava `saves\keys.ini`):

| Ação PS2 | Padrão |
|---|---|
| D-pad | Setas |
| Analógico esquerdo | `W A S D` |
| Analógico direito | `I J K L` |
| Cross (confirmar) | `Espaço`, `Enter` |
| Circle (voltar) | `E` |
| Quadrado / Triângulo | Botão esquerdo / direito do mouse |
| L1 / R1 | `Shift` esquerdo / `F` |
| L2 / R2 | `Q` / `R` |
| L3 / R3 | `X` / `C` |
| Start | `Esc` |
| Select | `Tab` / `Backspace` |
| Roll | `Ctrl` esquerdo |
| Rage | `V` |

Nos testes, os menus do jogo responderam normalmente a `Espaço`/`Enter` (Cross) e `Esc` (Start). Em notebooks, as teclas F podem exigir `Fn`.

---

## Arquivos gerados

| Caminho | Conteúdo |
|---|---|
| `backend\games\10000bullets\disc\SLES_534.81` | ELF extraído da ISO |
| `backend\generated\10000bullets\` | Código C++ recompilado (~373 unidades) — gerado a partir do seu disco |
| `backend\build\native-10000bullets\ps2run.exe` | Runner nativo |
| `backend\games\10000bullets\vu1\`, `vu1-live\`, `iop-live\` | Programas VU e caches da tradução ao vivo |
| `backend\games\10000bullets\explore.log`, `shots\` | Log e quadros da exploração headless do build |
| `saves\keys.ini` | Opções de imagem/som + teclas |
| `saves\logs\launcher-*.log` | Log do launcher (sessão, validação de ISO, compilação, execução) |
| `saves\logs\build-*.log` | Log da compilação do jogo pedida pelo launcher |
| `saves\logs\ps2run_*.log` | Log do runtime/jogo (útil para relatar problemas) |
| `saves\states\run_*` | Gravação de inputs (`.inputs`) e estados rápidos (`.ps2`) |
| `saves\memcard.ps2` | Memory card virtual de 8 MB (criado/gravado quando o jogo altera o cartão) |
| `build-game.log`, `setup.log` | Logs dos scripts de linha de comando |

---

## Limitações conhecidas

- **Beta**: o jogo foi verificado até a tela de mapa da história; o gameplay de ação e os saves no memory card ainda não. Trate como versão de testes.
- **Exploração headless para em `0x000FD050`**: o build estático (`port.sh --frames`) explora o jogo sem janela e termina com `missing code at 0x000FD050` (rodada 2 e 3, sem novos pontos de entrada). Em janela, o runtime registra `0x000FD050 lies outside the program... no library queued` e segue por conta própria; depois aparece `0x000FD05C` e o jogo continua normalmente. Não é um erro fatal, mas explica por que o log de exploração do build cita um endereço ausente.
- **Tradução ao vivo**: em janela, código não coberto pelo build é traduzido durante a execução com o `clang++` portátil (`vu1-live`, `iop-live`, `ee-live`). As primeiras execuções podem ter pequenas pausas para compilar esses blocos.
- **Memory card**: o cartão só é gravado quando o jogo faz alterações (flushing após ~50 quadros ou ao encerrar). Um cartão novo começa "unformatted"; o comportamento de formatar/salvar pelo menu do jogo não foi testado.
- **Sem patch específico de jogo**: o port usa o backend como está; não há correções de compatibilidade específicas para 10.000 Bullets.
- **Um único ambiente validado**: os testes foram feitos em Direct3D 12, janela 1x, renderizador Clássico, com teclado. Outras combinações de renderizador/escala/tela cheia devem funcionar (são opções do backend), mas não foram conferidas neste port.
- **O jogo não é distribuído**: é obrigatório ter a própria ISO PAL `SLES-53481`. Outros discos/regiões são rejeitados pela validação e pelo runtime.

---

## Solução de problemas

- **"ISO de outro jogo" / "SYSTEM.CNF não encontrado"** — a ISO precisa ser a versão PAL de 10.000 Bullets, serial `SLES-53481`, com setor de 2048 bytes. ISO compactada (`.zip`, `.7z`) não é aceita diretamente pelo launcher.
- **"Git não encontrado"** ao preparar o backend — instale o Git para Windows e reabra o terminal/launcher.
- **Falha ao compilar o launcher** — instale o MinGW-w64 (g++ 13+) ou passe `-Compiler` e `-Windres` para `scripts\build-launcher.ps1`. No release o `BulletsRecomp.exe` já vem compilado.
- **Build demorado na primeira vez** — é o download do toolchain portátil (~1 GB) e a compilação de 373 unidades C++ + runtime. Acompanhe em `saves\logs\build-*.log` ou `build-game.log`.
- **Jogo lento/engasgando** — feche outros programas pesados; a tradução ao vivo compila blocos na primeira execução. Opções de escala e renderizador ficam na aba Configurações.
- **"Runner não encontrado"** — clique em **Preparar / Compilar** (o `ps2run.exe` fica em `backend\build\native-10000bullets\`).
- **Reportar um problema** — pressione **F9** no jogo para gerar o relatório e anexe `saves\logs\ps2run_*.log` (e o `launcher-*.log` correspondente).

---

## Autoteste (selftest)

O launcher tem um autoteste sem interface gráfica:

```powershell
.\BulletsRecomp.exe --selftest --report selftest-report.txt
# opcional: --config <caminho do launcher.ini a testar>
```

Ele exercita: normalização de texto e formatação de bytes, aspas de argumentos, leitura/gravação/sanitização do `launcher.ini`, preservação do `keys.ini`, resolução de caminhos, plano de execução (argumentos e ambiente), comando de compilação, formato de timestamp, validação de ISO inválida e da ISO real (se existir), detecção de ISO, presença dos scripts/backend/runner e o `ProcessRunner` (processo filho com pipes e ambiente próprio).

Saída: linhas `PASS`/`FAIL` e `RESULT N passed, M failed, S skipped`; código de saída 0 se tudo passou, 1 caso contrário. No release 0.1.0: **16 passed, 0 failed, 0 skipped**. Sem a ISO ou sem o runner compilado, os testes correspondentes aparecem como `SKIP` (não são falhas).

---

## Aviso legal e licenças

- **10.000 Bullets** é marca e obra de seus respectivos detentores (© Taito Corp. 2005). Este repositório **não contém** a ISO, arquivos do jogo, código recompilado do jogo nem executáveis derivados do jogo. O `ps2run.exe` e o código em `backend\generated\` são gerados localmente a partir da ISO do usuário e não devem ser redistribuídos.
- **Backend**: [exoteric33/ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) — licença **GPL-3.0** (com componentes sob outras licenças indicadas em `LICENSE-MIT.txt` e `NOTICE.txt` do próprio repositório), incluindo o renderer PCSX2 GS derivado do PCSX2 (GPL-3.0). O backend é baixado à parte pelo `scripts\setup-backend.ps1` e não é redistribuído aqui.
- **Launcher e scripts deste repositório**: código original em C++20/PowerShell. Nenhuma licença própria foi definida pelo autor até o momento.
- Use apenas com uma cópia do disco que você possui legalmente.

---

## Créditos

- **ps2nr / ps2-native-recomp** — exoteric33 e contribuidores (tradução estática EE/VU, runtime, renderer clássico, pipeline `port.sh`, toolchain portátil).
- **PCSX2** — renderer GS alternativo embutido no backend.
- **BulletsRecomp** — launcher Win32, scripts de build, autoteste e documentação.
