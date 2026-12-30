# 10.000 Bullets — BulletsRecomp (PC nativo)

Port nativo para Windows do jogo **10.000 Bullets** (PlayStation 2, disco PAL **SLES-53481**) com **launcher próprio em C++/Win32** e build em C++20.

O projeto **não inclui nem redistribui o jogo**: o runner nativo (`ps2run.exe`) é gerado na sua máquina a partir da sua ISO, usando o backend de recompilação estática [ps2nr — exoteric33/ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) (GPL-3.0, commit fixado `8e7b63b14a41a3b0996bb54e551362510e2cef4e`) com patches próprios em `patches/` (aplicados automaticamente pelo setup/build).

> **Status: versão 0.8.6 (sem beta)** — **estúdio de gravação para a dublagem com vozes reais**: a pasta `gravacoes\` ganha o **estúdio de gravação em página única** (`gravacoes\ESTUDIO.html`, gerado por `scripts\dub\importar_gravacoes.py --estudio` a partir do template versionado `scripts\dub\estudio.html`, também pelo atalho `scripts\dub\importar-gravacoes.ps1 -Estudio`), que grava pelo microfone no Edge/Chrome, mostra texto, alvo e medidor de nível, converte para WAV PCM 16 bits mono e salva direto em `gravacoes\B01_F01.wav` (ou guarda no IndexedDB do navegador e baixa tudo num ZIP). O pipeline de dublagem da 0.8.5 continua igual: o runtime agora prioriza **fala a fala** uma gravação de dublador (`PS2_VOICE_PACK`, `pack\vozes\<bloco>\<índice>.wav`) sobre o TTS local (`PS2_TTS_PACK`, `pack\tts`), completa o que falta com o TTS e, sem nenhum dos dois, toca o áudio original do filme; falas sobrepostas tocam juntas (mistura aditiva). O importador **`scripts\dub\importar_gravacoes.py`** (atalho `scripts\dub\importar-gravacoes.ps1`) converte os WAVs crus de `gravacoes\B01_F01.wav` para PCM 16 bits mono 48 kHz, corta o silêncio, normaliza o pico, confere a duração contra a janela da legenda (e acelera sem mudar o tom com `--fit`/WSOLA quando a gravação passa do alvo) e grava em `pack\vozes`; `--roteiro`/`--csv` geram o roteiro de gravação dos **41 blocos, 324 falas** (41 seções, bloco 34 sem falas) com tempos, alvo, texto pt-BR e status, e `--status` mostra a cobertura. O launcher **0.8.6** (mesma lógica desde a 0.8.5; só versão e notas mudaram) exporta `PS2_VOICE_PACK` e `PS2_TTS_PACK` quando as pastas têm WAVs. **Ainda não há nenhuma gravação real de dublador** nesta máquina: o pipeline foi validado headless com gravações sintéticas e cópias dos WAVs do TTS (no filme `EV1_4\1_01`, vozes=2, tts=2, correlação 0,997–0,999, fallback por fala e volta bit a bit ao áudio original fora da janela); sem gravações, quem já tem `pack\tts` continua ouvindo o TTS da 0.8.4. Os packs `pack\tts`, `pack\vozes` e a pasta `gravacoes\` ficam **fora do Git e do zip**. O resto continua igual à 0.8.5: **dublagem TTS pt-BR dos filmes** (41 blocos, 324 falas, voz `Microsoft Daniel`), **diálogos em pt-BR** (`patches\bullets-ptbr-disc.bin`, 199 trechos, 121.284 bytes), **filmes `.PSS`** com player nativo FFmpeg LGPL, legendas pt-BR e áudio `SSbd` corrigido, **cards de destino em HD 4×** (72 PNGs em `pack\ptbr`), Fase 0, HID, 8 mods, HUD de 3 dígitos, SAVE/LOAD rápido e HD REMASTER. **O que ainda falta:** as vozes in-game (falas dentro do jogo continuam em inglês), os créditos gravados no vídeo do `OP_0`/`OP_1` e as Fases 2–5 da ROTA A; veja [Estado verificado](#estado-verificado-086).

---

## Índice

- [Novidades da 0.8.6](#novidades-da-086)
- [Novidades da 0.8.5](#novidades-da-085)
- [Novidades da 0.8.4](#novidades-da-084)
- [Novidades da 0.8.3](#novidades-da-083)
- [Novidades da 0.8.2](#novidades-da-082)
- [Novidades da 0.8.1](#novidades-da-081)
- [Novidades da 0.8.0](#novidades-da-080)
- [Novidades da 0.7.0](#novidades-da-070)
- [Novidades da 0.6.0](#novidades-da-060)
- [Novidades da 0.5.0](#novidades-da-050)
- [Novidades da 0.4.0](#novidades-da-040)
- [Novidades da 0.3.0](#novidades-da-030)
- [Novidades da 0.2.5](#novidades-da-025)
- [Novidades da 0.2.4](#novidades-da-024)
- [Novidades da 0.2.3](#novidades-da-023)
- [Novidades da 0.2.2](#novidades-da-022)
- [Novidades da 0.2.1 (correções)](#novidades-da-021-correções)
- [Novidades da 0.2.0](#novidades-da-020)
- [Estado verificado (0.8.6)](#estado-verificado-086)
- [Estado verificado (0.8.5)](#estado-verificado-085)
- [Estado verificado (0.8.4)](#estado-verificado-084)
- [Estado verificado (0.8.3)](#estado-verificado-083)
- [Estado verificado (0.8.2)](#estado-verificado-082)
- [Estado verificado (0.8.1)](#estado-verificado-081)
- [Estado verificado (0.8.0)](#estado-verificado-080)
- [Estado verificado (0.7.0)](#estado-verificado-070)
- [Estado verificado (0.6.0)](#estado-verificado-060)
- [Estado verificado (0.5.0)](#estado-verificado-050)
- [Como funciona](#como-funciona)
- [Estrutura do projeto](#estrutura-do-projeto)
- [Requisitos](#requisitos)
- [Instalação e build](#instalação-e-build)
- [Usando o launcher](#usando-o-launcher)
- [Configurações](#configurações)
- [Otimizações, modo PC e mods](#otimizações-modo-pc-e-mods)
- [Música do launcher](#música-do-launcher)
- [Atualizações pelo GitHub](#atualizações-pelo-github)
- [Atalhos e controles no jogo](#atalhos-e-controles-no-jogo)
- [Arquivos gerados](#arquivos-gerados)
- [Limitações conhecidas](#limitações-conhecidas)
- [Solução de problemas](#solução-de-problemas)
- [Autoteste (selftest)](#autoteste-selftest)
- [Aviso legal e licenças](#aviso-legal-e-licenças)
- [Créditos](#créditos)

---

## Novidades da 0.8.6

- **Estúdio de gravação para dubladores** (`scripts\dub\estudio.html` + `scripts\dub\importar_gravacoes.py --estudio` + launcher 0.8.6) — para as gravações de vozes reais saírem sem depender de software externo, a pasta `gravacoes\` ganha um **estúdio de gravação em página única** (`gravacoes\ESTUDIO.html`, gerado por `-Estudio`/`--estudio` a partir do template versionado `scripts\dub\estudio.html`):
  - **Gravação pelo microfone no navegador** (Edge/Chrome): as **324 falas** (41 blocos) aparecem com texto pt-BR em letra grande, tempos de início/fim, alvo em segundos, barra de tempo com as zonas de status (verde até 100,5%, amarelo até 110%, vermelho acima) e contador durante a gravação. Botões **● Gravar / ■ Parar**, **▶ Ouvir**, **Baixar**, **Ref. TTS** (toca a referência antiga de `pack\tts`, se existir), **Próxima pendente**, filtro por texto/bloco/arquivo/filme e “só pendentes”/“só gravadas”; teclado: **Espaço** grava/para a fala selecionada, **Esc** cancela a gravação em andamento. O bloco 34 aparece como “sem falas”; o medidor de nível mostra o microfone no topo (o microfone não é reproduzido nos alto-falantes durante a gravação; use fone para evitar eco).
  - **Salvamento direto em `gravacoes\`**: com **Conectar pasta gravações** (File System Access API: `showDirectoryPicker` + `getFileHandle/createWritable`), cada tomada é gravada como **PCM 16 bits mono** (48 kHz quando o navegador permite; na taxa do `AudioContext` caso contrário) direto em `gravacoes\B01_F01.wav`, com o mesmo nome que o importador espera; regravar a mesma fala substitui o arquivo. A pasta é relida ao conectar (WAVs `B.._F..` já existentes aparecem como “na pasta”) e gravações feitas antes de conectar são copiadas para ela. Sem a pasta conectada, as tomadas ficam no **IndexedDB** do navegador (sobrevivem a fechar/recarregar) e podem ser baixadas uma a uma ou todas num **ZIP** (`gravacoes-dublagem.zip`, ZIP sem compressão montado na própria página). **Limpar navegador** apaga só as cópias do navegador; não apaga arquivos da pasta.
  - **Análise imediata na página**: pico, duração bruta, corte de silêncio com os mesmos limiares do importador (−45 dB relativo ao pico, 15 ms na frente, 60 ms no fim) e status `ok` / `atenção` / `acima do alvo`; tomada muda ou com menos de 0,2 s é descartada com aviso. O estúdio **não** grava em `pack\vozes`: isso continua com o importador (`scripts\dub\importar-gravacoes.ps1 -Fit`), que normaliza o pico para 0,85, reamostra para 48 kHz e confere a janela da legenda.
  - **Importador/atalho**: `importar_gravacoes.py --estudio [html]` (padrão `gravacoes\ESTUDIO.html`; o template fica em `scripts\dub\estudio.html` e a página gerada calcula o caminho relativo até `pack\tts`) e o atalho `scripts\dub\importar-gravacoes.ps1 -Estudio` (ou `-EstudioHtml <arquivo>`). O caminho `Ref. TTS` da página aponta para `../pack\tts` na pasta padrão.
  - **Launcher 0.8.6**: só a versão e o changelog mudaram (`kLauncherVersion`/VERSIONINFO `0.8.6`): `BulletsRecomp.exe` com **4.750.480 bytes** (`FileVersion 0.8.6.0`, `ProductVersion 0.8.6`, SHA256 `6c3c659a08399bc31750f1e063b014e40ed822453cd187e19ac90ed84ae2e505`), com as notas novas mencionando o estúdio; **nenhum patch de backend nem mudança no runtime**: o `ps2run.exe` da 0.8.5 (92.856.320 bytes, `patches\0014-film-voice-dub.patch`) continua sendo o runner.
  - **Validação (sem abrir o jogo em janela e sem microfone físico)** — `gravacoes\ESTUDIO.html` gerado (324 falas, 41 blocos, 0 já em `pack\vozes`, **110.898 bytes**) e exercitado no **Edge headless** (`--headless=new`) via CDP em tempo real (`_work\dub\test_browser_cdp.js`):
    - **Autoteste embutido (`ESTUDIO.html#selftest`)**: **13 passed, 0 failed** nas funções puras (cabeçalho RIFF/WAVE/fmt/data, amostras PCM16 dentro de 1 LSB, clamp/NaN, corte de silêncio e limiares 100,5%/110%, CRC32, assinaturas e CRC do ZIP) e **10 passed, 0 failed** na UI (card gravado, progresso, contagem do bloco, filtros por texto/pendentes/gravadas, próxima pendente pulando a gravada, bloco 34 sem falas visível, round-trip de Blob no IndexedDB); 324 cartões renderizados e 0 exceções não tratadas.
    - **Fluxo real `stopRec(true)` → `encodeWav` → `commitTake`** (amostras injetadas no estado da página): WAV de 1,0 s com **96.044 bytes** (RIFF, 48 kHz, mono, PCM16, `data` 96.000 bytes); UI `gravada · navegador`, botão Ouvir habilitado, `1 de 324 falas gravadas · 0 na pasta · 1 no navegador`, bloco 1 `1 / 4 gravada(s)`, estado de gravação limpo; após **recarregar a página**, a tomada voltou do IndexedDB (`state.dbOk=true`), apareceu na UI e o Blob recuperado tocou como áudio; `zipStore` com a tomada persistida gerou 96.164 bytes; **Limpar navegador** + reload voltou a `0 de 324`.
    - **Pasta `gravacoes` com mock do File System Access** (`showDirectoryPicker`, `getFileHandle`, `createWritable`, `values`): `connectDir` listou um `B01_F02.wav` existente como “na pasta” e salvou a tomada pendente como `B01_F01.wav` (**48.044 bytes**, RIFF/48 kHz/0,5 s); a UI foi a `gravada · salva` / `na pasta` / `2 de 324 falas gravadas · 2 na pasta · 1 no navegador`; regravar a mesma fala substituiu o WAV na pasta.
    - **Importação real do WAV do estúdio**: um `B01_F01.wav` de 3,3 s gerado pelo `encodeWav` da página passou pelo `importar_gravacoes.py` → `1/0.wav 3.17s / alvo 3.17s [ok]` (`pack_estudio\1\0.wav` 304.842 bytes, PCM16 mono 48 kHz, pico 0,85, `ratio 1.003`, `src_fmt` PCM 16 bits 1 canal 48000 Hz). O ZIP montado pelo `zipStore` (2 arquivos, incluindo caminho com espaço) foi validado pelo `zipfile` do Python (`testzip=None`, CRC e conteúdo conferidos). O atalho `.ps1` gerou a página com `-Estudio` e `-EstudioHtml` (exit 0; prefixo `../pack/tts` e `../../pack/tts` para o destino alternativo).
    - **Launcher 0.8.6**: `--selftest` com a ISO real → **23 passed, 0 failed, 0 skipped** (`BulletsRecomp selftest 0.8.6`); `apply-patches.ps1 -Check` → 14 patches já aplicados (0001..0014), exit 0.
  - **Limites desta etapa** — **continua sem nenhuma gravação real de dublador nesta máquina** (`gravacoes\` tem o roteiro e o estúdio; `pack\vozes` não existe), então os filmes seguem com o TTS de `pack\tts`. O estúdio precisa de um microfone e de uma pessoa gravando; nesta rodada a captura de microfone (`getUserMedia`/`ScriptProcessorNode`/`AnalyserNode`) e o seletor de pasta (`showDirectoryPicker`) **não foram exercitados com hardware real** — o teste do fluxo de áudio injetou amostras no estado da página e o teste de pasta usou um mock da API. A tomada do estúdio não é normalizada (o importador normaliza) e sai na taxa do `AudioContext` (o importador reamostra para 48 kHz se necessário).

---

## Novidades da 0.8.5

- **Pipeline de dublagem com gravações de dubladores reais** (`patches\0014-film-voice-dub.patch` + `scripts\dub\` + launcher 0.8.5) — o player nativo de filmes passou a aceitar gravações de dubladores e a priorizá-las sobre o TTS **fala a fala**:
  - **Runtime (`runtime/src/film.cpp`)**: `load_tts_pack` lê `PS2_VOICE_PACK` (gravações de dubladores em `pack\vozes\<bloco>\<índice>.wav`) e `PS2_TTS_PACK` (TTS local em `pack\tts\<bloco>\<índice>.wav`). Para cada fala do bloco do filme: se a gravação existir e for um WAV válido, é ela que toca; senão entra o WAV do TTS; sem nenhum dos dois, a fala fica sem dublagem. Um WAV inválido em `vozes` gera o log `[film] dub: WAV de voz invalido "..." (...; use scripts/dub/importar-gravacoes.ps1)` e cai para o TTS. O resumo no `film_open` agora é `[film] dub: bloco 1, 4 fala(s) (vozes=2 em "...", tts=2 em "...") (1 janela(s) de atenuacao)`. As janelas de atenuação do áudio original (26/256 ≈ −19,9 dB, mesma regra da 0.8.4) e os tempos das falas não mudaram. Falas que se sobrepõem agora tocam juntas: `tts_playing` virou uma lista de falas ativas e a mistura em `audio_mix` é aditiva (antes uma fala nova interrompia a que estava tocando).
  - **Importador (`scripts\dub\importar_gravacoes.py`, atalho `scripts\dub\importar-gravacoes.ps1`)**: lê os WAVs crus de `gravacoes\` com o nome `B<bloco>_F<fala>.wav` (ex.: `B01_F01.wav` = bloco 1, fala 1; os números começam em 1, como no roteiro; aceita também `b1_f1.wav`, `bloco01_fala01.wav`, subpastas valem; nome fora do padrão é ignorado com aviso; duplicata da mesma fala, bloco/fala inexistente ou WAV corrompido viram erro sem importar nada). Aceita PCM de 8/16/24/32 bits ou float de 32/64 bits, mono ou multicanal (média dos canais), de 8 a 192 kHz; reamostra para 48 kHz por FFT, corta o silêncio das pontas (limiar −45 dB relativo ao pico, 15 ms de folga na frente e 60 ms no fim), remove o DC, aplica fade de 5 ms, normaliza o pico para 0,85 e grava **PCM 16 bits mono 48 kHz** em `pack\vozes\<bloco>\<índice 0-based>.wav` (mesmo layout do pack TTS) + `vozes.json`. Confere a duração contra o alvo `(fim − início)/30 s` da legenda: até 100,5% = `ok`, até 110% = `ATENCAO`, acima de 110% = `ACIMA` (com dica de regravar); `--fit` acelera a fala sem mudar o tom (WSOLA, quadros de 32 ms) até caber em 98% do alvo, limitado por `--max-fit` (padrão 1,30). Sem `--force` não sobrescreve fala já importada; `--only 1,2` limita a blocos; `--in`/`--out` trocam as pastas (padrão `gravacoes\` → `pack\vozes`). Outros modos: `--status` (cobertura por bloco e falas acima de 110%), `--roteiro [html]` (padrão `gravacoes\ROTEIRO.html`: 41 seções, 324 falas, tempos de início/fim, alvo, texto pt-BR, filme(s), arquivo esperado e status; o bloco 34 aparece como "sem falas") e `--csv [csv]` (padrão `gravacoes\ROTEIRO.csv`, separado por `;`, UTF-8 com BOM para abrir no Excel).
  - **Launcher 0.8.5**: `packVozesDir` (`pack\vozes`) e `dirHasTtsPack`; o plano de execução exporta `PS2_VOICE_PACK` só quando há WAVs em `pack\vozes\<bloco>\` e `PS2_TTS_PACK` só quando há WAVs em `pack\tts\<bloco>\` (cada variável vira string vazia quando a pasta não tem WAV). O autoteste cobre: `paths` com `packVozesDir`, plano sem packs (ambas vazias), só TTS, só vozes, os dois juntos e a limpeza dos arquivos falsos. O launcher não gera nem importa nada sozinho.
  - **Validação headless (o jogo não foi aberto em janela)** — boot sem save (`--ntsc`) com `PS2_FILM_MOVIE=5`, 2800 quadros e `PS2_DUMP_AUDIO` (`_work\dub\test_runtime.py`), alinhando cada dump pelo início do filme: (1) **vozes + TTS** com `pack\vozes` de teste (fala 0 = cópia do TTS 1/0, fala 1 = TTS 2/0 no lugar da 1/1, fala 2 = WAV inválido de propósito, fala 3 ausente) → log `dub: bloco 1, 4 fala(s) (vozes=2 ..., tts=2 ...) (1 janela(s) de atenuacao)` + aviso de WAV de voz inválido; correlação no dump **0,999** (fala 0, voz), **0,9971** (fala 1, voz; o TTS antigo 1/1 cai para 0,0101), **0,9991** (fala 2, fallback TTS) e **0,9990** (fala 3, TTS); depois da janela (16,2–17,58 s do filme) `max|vozes+tts − nopack| = 0`; (2) **só vozes** → `vozes=2, tts=0`, falas 0/1 com correlação 0,9990/0,9971, falas 2/3 (sem gravação) com 0,0025/0,0011 e o áudio original no volume normal (ganho medido 1,000) em vez de atenuado; depois de 7,5 s do filme `max|só vozes − nopack| = 0`; (3) **só TTS** → idêntico bit a bit ao dump da 0.8.4 (844.032 amostras alinhadas); (4) **sem pack** → idêntico bit a bit ao dump sem pack (844.032 amostras); (5) **sobreposição** → fala 0 com 4,5 s (silencio) passando do início da fala 1 (4,117 s): a fala 1 ainda toca no tempo certo (correlação 0,9971, erro de posição 0,0000 s). Pico 28.384 nos cenários com TTS (31.644 em só vozes e na sobreposição), 0 amostras em clipping em todos.
  - **Validação do importador** (`_work\dub\test_import.py`) — 6 gravações sintéticas em 2 blocos: cópia do TTS 48 kHz mono PCM16; TTS convertido para 44,1 kHz estéreo PCM16; TTS em 48 kHz PCM24 com +0,35 s/−0,50 s de silêncio, DC +0,03 e volume 0,22×; senoide 440 Hz float32 estéreo 44,1 kHz a 90% do alvo; senoide 330 Hz PCM16 a 120% do alvo com `--fit` (acelerada 1,22×, pico espectral em 330 Hz — o tom não mudou); senoide 550 Hz a 160% do alvo com `--max-fit 1.3` (fica `ACIMA +23%`, acelerada 1,30×). Todas saíram PCM16 mono 48 kHz com pico 27.850–27.854 (≈ 0,85); o silêncio e o DC sumiram; arquivo `lixo.wav` foi ignorado com aviso; sem `--force` as 6 foram puladas; `--status` mostrou `bloco 01: 3/4 (faltam: 4)`, `bloco 02: 3/9` e `bloco 02 fala 03: 3.77s > 3.07s`; `--roteiro`/`--csv` geraram 41 blocos/324 linhas com 6 marcadas como gravadas; duplicata (`B01_F01.wav` + `b1_f1.wav`), fala inexistente (`B01_F09.wav`) e WAV inválido (`nao e wav`) saíram com código 1 e mensagem clara; `--only 1` importou só o bloco 1. O atalho `.ps1` foi exercitado com `-Fit -Force`, `-Status`, `-RoteiroHtml`/`-CsvArquivo`.
- **Ainda sem gravações reais** — o pipeline está pronto, mas **nenhum WAV de dublador existe nesta máquina** (`gravacoes\` e `pack\vozes` ainda não têm nenhum WAV de dublador; quando muito, `gravacoes\` contém o roteiro gerado por `-Roteiro`). Sem importar nada, o runtime se comporta como na 0.8.4: com `pack\tts` (324 WAVs) os filmes continuam com a dublagem TTS; sem nenhum pack, com o áudio original. Para usar vozes reais: gere o roteiro (`-Roteiro`), grave os WAVs como `B01_F01.wav ...` em `gravacoes\`, rode `scripts\dub\importar-gravacoes.ps1 -Fit` e abra o jogo (o launcher 0.8.5 exporta `PS2_VOICE_PACK` sozinho).
- **Limites desta etapa** — a dublagem continua sendo **só dos filmes** (as falas dentro do jogo seguem em inglês) e os **créditos embutidos no vídeo MPEG-2** do `OP_0`/`OP_1` continuam em inglês. As gravações de dubladores são locais: **não vão no Git nem no zip** (o importador aceita só WAV; não há transcodificação para MP3/OGG porque o runtime lê PCM16). A validação foi offline/headless: **não houve escuta em janela** nem teste com vozes humanas reais nesta rodada.
- **Patch, build e launcher** — novo `patches\0014-film-voice-dub.patch` (só `runtime/src/film.cpp`; 10 hunks, 10.216 bytes), aplicado pelo `apply-patches.ps1` (backend limpo `8e7b63b` + 0001..0014 e `-Check` conferidos); runner recompilado (`ninja ps2runtime` + `ninja ps2run`, `ps2run.exe` 92.856.320 bytes); launcher **0.8.5** (`kLauncherVersion`/VERSIONINFO `0.8.5`): `BulletsRecomp.exe` com **4.750.480 bytes** (`FileVersion 0.8.5.0`, `ProductVersion 0.8.5`), autoteste **22 passed, 0 failed, 1 skipped** com a ISO válida (`github-update` respondeu HTTP 403 e virou `SKIP`; os outros 22 itens passaram). Zip `dist\BulletsRecomp-0.8.5.zip` (**129 arquivos**: 126 da 0.8.4 + `patches\0014-film-voice-dub.patch` + `scripts\dub\importar_gravacoes.py` + `scripts\dub\importar-gravacoes.ps1`; sem `pack\tts`, `pack\vozes`, `gravacoes` e sem assets do jogo). `.gitignore` ganhou `/pack/vozes/` e `/gravacoes/`.

---

## Novidades da 0.8.4

- **Dublagem pt-BR dos filmes por TTS local** (`patches\0013-film-tts-dub.patch` + `scripts\tts\` + launcher 0.8.4) — o player nativo de `.PSS` agora toca uma fala sintetizada em pt-BR para cada legenda do bloco do filme:
  - **Pack local `pack\tts\<bloco>\<índice>.wav`**: 41 blocos, **324 WAVs** PCM 16 bits mono 48 kHz (82,4 MB, 858,4 s de fala), fora do Git (`.gitignore`) e fora do zip do release; gerado por `scripts\tts\make_tts_pack.py` (vozes pt-BR do Windows via OneCore/WinRT — `Microsoft Daniel`, masculina, padrão, ou `Microsoft Maria`; `sapi_synth.ps1` + `Microsoft Maria Desktop` como alternativa SAPI). Os textos e tempos vêm de `scripts\tts\falas_ptbr.json` (as mesmas 324 falas de `film_subs.cpp`) e o gerador ajusta a taxa de cada fala para caber na janela da legenda (323 das 324 ficam dentro de 110% do alvo; só a fala #11 do bloco 40, de 1,02 s para alvo 0,90 s, passa um pouco).
  - **Runtime (`runtime/src/film.cpp`)**: com `PS2_TTS_PACK=<pasta do pack>`, `load_tts_pack` no `film_open` carrega os WAVs do bloco do filme (`subs::block_for_movie`; `LG_0`/`OP_0`/`OP_1` = bloco 0, sem fala; `EV1_4\1_01` = bloco 1). Em `audio_mix`, cada fala começa em `start_frame/30 − 0,05 s`, é somada aos dois canais e o PCM original do filme é atenuado para **26/256 ≈ 0,1016 (−19,9 dB)** na janela de atenuação — que começa 0,6 s antes da fala, termina em `end_frame/30 + 0,30 s` (ou no fim do WAV, se maior) e junta falas com pausa de até 3,5 s, para o inglês não voltar ao volume normal no meio de uma sequência de falas. Depois da janela o áudio original volta ao normal; sem o pack (ou sem WAV do bloco), nada muda e o filme segue com o áudio original.
  - **Launcher 0.8.4**: `packTtsDir` (`pack\tts`) e `dirHasTtsPack`; o plano de execução exporta `PS2_TTS_PACK` só quando há WAVs em `pack\tts\<bloco>\`, e exporta a variável vazia caso contrário (o autoteste `launch-plan` cobre os dois casos). O launcher não gera o pack sozinho: ele já vem pronto na pasta instalada nesta máquina (324 WAVs); em outra instalação, rode `powershell -NoProfile -ExecutionPolicy Bypass -File scripts\tts\make-tts-pack.ps1` uma vez.
  - **Validação headless (o jogo não foi aberto em janela)** — boot sem save (`--ntsc`) com o `OP_0` redirecionado para `EV1_4\1_01.PSS` e `PS2_FILM_MOVIE=5`, gravando `PS2_DUMP_AUDIO` com e sem o pack (`_work\tts\verify_tts.py`): no filme `EV1_4\1_01` as **4 falas** entram em 0,283 s / 4,117 s / 9,283 s / 12,450 s (tempos do bloco 1) com correlação **0,998–0,999** contra os WAVs do pack; o ganho medido do original na janela é **0,1015** (26/256) e a partir de 15,8 s a saída com o pack é **bit a bit igual** à execução sem pack (diferença máxima 0); pico 28.384, 0 amostras em clipping. O `LG_0` forçado como filme 5 tocou as 2 falas que cabem nos seus 9,013 s (0,283 s e 4,117 s, correlação 0,996/0,999); as falas 3–4 não tocam porque começam depois do fim do filme.
- **Limites desta etapa** — a dublagem é **só dos filmes** (legendas do bloco): as falas dentro do jogo continuam em inglês (próximo capítulo), o pack não vai no zip e os **créditos embutidos no vídeo MPEG-2** do `OP_0`/`OP_1` continuam em inglês (são pixels do vídeo, não legenda/fala; precisariam de overlay/OCR). A voz é TTS local: soa robótica e não imita as vozes originais; o áudio original atenuado (inglês + música) ainda é audível de fundo. A validação foi offline/headless: **não houve escuta em janela** nesta rodada.
- **Patch, build e launcher** — novo `patches\0013-film-tts-dub.patch` (só `runtime/src/film.cpp`; 9 hunks, 283 linhas), aplicado pelo `apply-patches.ps1`; runner recompilado (`ninja ps2runtime` + `ninja ps2run`); launcher **0.8.4** (`kLauncherVersion`/VERSIONINFO `0.8.4`): `BulletsRecomp.exe` com **4.744.822 bytes** (`FileVersion 0.8.4.0`, `ProductVersion 0.8.4`), autoteste **23 passed, 0 failed, 0 skipped** com a ISO válida. Zip `dist\BulletsRecomp-0.8.4.zip` (**126 arquivos**, sem `pack\tts` e sem assets do jogo).

---

## Novidades da 0.8.3

- **Cards de destino em HD 4x (1024×1024)** — os quatro cards de destino do hub ganharam arte própria em alta resolução, desenhada do zero em código (`numpy` + Pillow) por `scripts\art\paint_art.py` e `scripts\art\paint_more.py` (nada copiado dos pixels das texturas originais do jogo):
  - **Club Orchidea** (`77729c3164f0e5d-ce0dab6d6026ad9e-00002213.png`): bar de cobre comprido à esquerda com prateleiras de garrafas retroiluminadas, lustres escuros pendentes, tapete vermelho estampado à direita, banquetas/mesinhas e coluna escura no canto direito, em tons sépia/âmbar.
  - **Estande de Tiro** (`d62700ebb8591c2d-98789d6b978a4e48-00002213.png`): raias com alvos silhueta e bancada de madeira à esquerda, luminárias fluorescentes no teto baixo, pilar central de concreto, mesa em primeiro plano com pistola e papéis, tubulações escuras à direita e corredor iluminado ao fundo.
  - **Mansão** (`ec8842f917f40485-2ea4a25d2c97f469-00002213.png`): sala de estar de villa ao entardecer com piso/escada de mármore, alcova de madeira escura e painel-bar, cristaleira, corrimão e balaústres à esquerda, sofá bege em primeiro plano e folhagens escuras emoldurando os cantos.
  - **Clube** (`8e32d63bc67f4d4f-0d633d204d0a10bc-00002213.png`): boate escura com painéis âmbar à esquerda, bar retroiluminado ao centro, janelas frias à direita, leque de lasers coloridos (ciano, magenta, rosa, verde, roxo) e silhuetas de garrafas/mesas em primeiro plano.
  - **Layout original preservado**: cada PNG 1024×1024 (salvo invertido na vertical, como os dumps de UI) tem fundo RGB (14,13,22) alpha 0, a foto em 864×532 exatamente em (68,60) — o retângulo original 17..232 × 15..147 em 4× — com alpha 127 uniforme, e o painel branco (RGB 255,255,255, alpha 0) nas mesmas coordenadas do atlas 256×256: Club Orchidea (16..238 × 176..207), Estande (faixa 20..218 × 168..176 + corpo 17..240 × 177..238 + última linha 17..239 × 239), Mansão (15..238 × 176..238) e Clube (16..240 × 176..238).
  - **Rótulos traduzidos como máscaras**: texto RGB branco com alpha de 0 a 127 (nunca acima de 127) desenhado em Times New Roman Bold (x4) nos blocos originais: “Club Orchidea”, “Mansão” e “Clube” na linha y 185..198; no Estande, “Estande de Tiro” / “Subterrâneo do Bucho” (bloco 1) e “Estande de Tiro” / “Subterrâneo do Butch” (bloco 2), com largura máxima de 159 px (636 px em 4×) para caber no painel.
  - **Arte fonte e gerador**: as 4 artes 864×532 ficam em `scripts\art\cards\*.png` (versionadas e incluídas no zip), regeneráveis por `python scripts\art\paint_more.py`; `scripts\make-ptbr-pack.py` lê essas artes, monta os painéis/máscaras e salva os 4 PNGs com `save_ui` (flip vertical). O pack `pack\ptbr` passou de 70 para **72 PNGs** (os dois cards que faltavam — Mansão e Clube — entraram no pack).
- **Validação offline (sem abrir o jogo)** — `_work\disc_fix\verify_083.py` conferiu o `pack\ptbr` final: **72 PNGs**; os 4 cards com 1024×1024; foto 864×532 idêntica à arte fonte em (68,60) com alpha 127; painéis RGB 255,255,255 alpha 0 exatamente nas coordenadas originais (conferidos contra os atlas originais 256×256: dumps de Club Orchidea/Estande e `vram_A_3260_3360_up.png`/`vram_D_club_2fe0_30e0_up.png`, com 100% dos pixels de painel claros nos dois lados); glifos presentes com alpha máximo 127, bboxes dentro dos blocos originais (Club Orchidea x29..155, y185..198,8; Mansão x29..95,5; Clube x29..78,8; Estande x29..187,8, y177,2..234,5); nada fora de foto/painéis; orientação confere após o flip. O loader HD do runtime (`pack_dim_ok` 1×/2×/4×/8× e `cap_pack_alpha` em `runtime\src\gs\gpu\gpu.cpp`) aceita 1024×1024 com o mesmo nome/hash e limita o alpha a 0x80. Previews gerados em `_work\disc_fix\verify_083_preview\` (`sheet_2x2.png`, `report.txt`).
- **Launcher 0.8.3** — `kLauncherVersion`/VERSIONINFO `0.8.3` e notas novas: `BulletsRecomp.exe` com **4.738.712 bytes** (`FileVersion 0.8.3.0`, `ProductVersion 0.8.3`, SHA256 `97b2b77c5d459a254db44088ab616110553fc036448d0f78fdf2486929bb8c39`); autoteste **23 passed, 0 failed, 0 skipped** (`pack-texturas` agora com 72 PNGs próprios + 4 Xbox). Zip `dist\BulletsRecomp-0.8.3.zip` (**121 arquivos**). Nenhum patch de backend nem mudança no runner: o `ps2run.exe` da 0.8.2 continua válido.
- **O que NÃO foi feito nesta rodada** — o jogo **não foi aberto** (validação offline e a pedido do usuário): a confirmação visual dos cards em jogo e das falas em pt-BR na janela fica para a próxima execução. A dublagem pt-BR por TTS local e as Fases 2–5 da ROTA A continuam pendentes.

---

## Novidades da 0.8.2

- **Diálogos em inglês corrigidos: o patch de tradução estava no lugar errado do `FILE.BIN`** — a sessão real da 0.8.1 (log `[disc] PS2_DISC_PATCH: 199 trecho(s), 118884 bytes`) mostrava o patch carregado, mas as falas continuavam em inglês. A causa estava no gerador do patch (`_work\tr\assemble.py`): ele calculava o offset absoluto no disco a partir do setor **340** (`340 × 2048`), quando o `/FILE.BIN` da ISO PAL começa no setor **4129** (byte `0x810800`, tamanho 544.788.480 bytes). Com isso, as 199 entradas iam para `0xB582018..0xB5EB9C8` (`FILE.BIN+0xAD71818`, onde a ISO tem zeros), enquanto o bloco inglês de diálogos fica em `FILE.BIN+0xB4D8000` = ISO `0xBCE8800..0xBD52800`. O runtime aplicava os trechos traduzidos em outra região do `FILE.BIN` e o jogo lia os diálogos originais em inglês.
- **Patch remontado com os offsets certos** — o gerador passou a usar `FILEBIN_LBA = 4129`; a mesma memória de tradução (846 mensagens, 199 regiões de script) gerou `patches\bullets-ptbr-disc.bin` com **199 entradas, 121.284 bytes** (118.884 bytes de trechos reescritos), sha1 `b4637d8aa6e870e3c1e71e5441d7d1c1217f5a8f`, entradas ordenadas e sem sobreposição, todas dentro de `ISO 0xBCE8800..0xBD52800` (primeira em `0xBCE8818`, última terminando em `0xBD521C8`); o round-trip do montador deu **0 divergências**.
- **Validação offline (sem abrir o jogo)** — com a ISO real (`J:\JOGOS PS2\10.000 Bullets (Europe) (En,Fr,De,Es,It).iso`, 2.237.923.328 bytes): o diretório ISO 9660 confirma `/FILE.BIN` no LBA 4129, e o bloco de 212 setores em `0xBCE8800` é idêntico ao `_work\en_block.bin`; as 199 entradas do patch têm os bytes originais conferindo com a ISO e nenhuma cruza fora do bloco inglês; a simulação do `disc::read` (ler a faixa e aplicar os trechos pelo mesmo critério de cruzamento do `runtime\src\disc.cpp`) reproduz byte a byte o `_work\en_block_ptbr.bin`, tanto setor a setor quanto em leituras agrupadas de 3/7/19 setores. O bloco novo decodifica as 846 mensagens em pt-BR (ex.: “Então, mais uma vez, um brinde a Deus…”, “Valeu…”). O patch antigo da 0.8.1 foi conferido: **0 de 199** entradas caíam no bloco inglês (a primeira começava em `0xB582018`, zeros na ISO).
- **Patch, build e launcher** — a mudança é só no dado `patches\bullets-ptbr-disc.bin`; nenhum patch de código do backend mudou (continuam os **12 patches** da 0.8.1) e o runner não precisou ser recompilado. Launcher **0.8.2** (`kLauncherVersion`/VERSIONINFO `0.8.2`, changelog novo): `BulletsRecomp.exe` com **4.738.712 bytes** (`FileVersion 0.8.2.0`, `ProductVersion 0.8.2`) e autoteste **23 passed, 0 failed, 0 skipped** com a ISO válida. Zip `dist\BulletsRecomp-0.8.2.zip` (**113 arquivos**). O `scripts\build-game.ps1` copia o patch novo para `backend\games\<name>\bullets-ptbr-disc.bin`, de onde o launcher exporta `PS2_DISC_PATCH`.
- **O que NÃO foi feito nesta rodada** — a pedido do usuário, **o jogo não foi aberto**: a verificação é offline (ISO real + simulação do runtime) e o runner não foi recompilado (não houve mudança no backend). A confirmação visual das falas em pt-BR na janela fica para a próxima execução com a 0.8.2.

---

## Novidades da 0.8.1

- **Correção do áudio dos filmes `.PSS`** (`patches\0012-film-audio-deinterleave.patch`) — o áudio `SSbd` não é PCM entrelaçado amostra a amostra: o `SShd` traz `canais = 2` e `bloco = 512` (bytes), e o `SSbd` chega em **blocos de 512 bytes por canal** (256 amostras `int16`), alternando **um bloco do canal esquerdo, um do direito**, com cada bloco continuando o canal anterior. O decoder da 0.8.0 lia cada par consecutivo de `int16` como um quadro L/R, o que partia cada bloco de um canal em dois "canais" defasados e trocava o conteúdo a cada 256 amostras — o som saía picotado/distorcido. O `Worker` em `runtime/src/film.cpp` agora acumula as amostras do bloco corrente (mantendo o `carry` de byte ímpar entre chunks PES), anexa o bloco ao canal da vez, alterna L/R a cada bloco e só então emite os quadros estéreo entrelaçados; `canais` e `bloco` vêm do `SShd` (`+8` e `+12`, com bloco limitado a um valor par entre 2 e 1 MiB) e a duração continua `bytes do SSbd / (2 × canais)`.
  - **Por que a conferência da 0.8.0 não pegou**: o teste de áudio da 0.8.0 comparou o WAV do ENDING2 (`PS2_DUMP_AUDIO`) com `ending2_audio_ssbd.bin`, extraído com a mesma leitura entrelaçada errada; os dois erravam juntos e os primeiros 2,4369 s "batiam". A conferência nova parte do `SSbd` bruto e da estrutura de blocos descrita acima.
- **Validação offline (sem abrir o jogo)** — os **46 `.PSS`** da ISO foram varridos: **46/46** têm `SShd` versão 1, **48000 Hz, 2 canais, bloco 512**, e `SSbd` múltiplo de 1024 bytes (dois blocos); o `SShd` mais distante começa em 73.765 bytes (`OP_0.PSS`, cujo cabeçalho não está nos primeiros 64 KiB). O `SSbd` de `LG_0` (1.730.560 bytes = 432.640 quadros = 9,013 s) e o de `ENDING2` (59.520.000 bytes = 14.880.000 quadros = 310,000 s) foram passados por uma simulação do novo algoritmo com quebras arbitrárias de chunk (inclusive ímpares): a saída bate amostra a amostra com o deinterleave direto (blocos pares = L, ímpares = R), sem perda nem duplicação. Nos dados brutos do `LG_0`, o salto médio entre amostras vizinhas é ~3.660–3.725 nos limites dos blocos de 512 bytes contra ~700 dentro do bloco; depois do deinterleave, os limites ficam suaves como o interior (~682 contra ~683 no `LG_0`, ~182 contra ~167 no `ENDING2`).
- **Patch, build e launcher** — `patches\0012-film-audio-deinterleave.patch` (1 arquivo, 6.475 bytes, 121 linhas, só `runtime/src/film.cpp`) soma-se aos 11 patches da 0.8.0. `scripts\apply-patches.ps1 -Check` reconhece os **12 patches** no backend atual; um clone limpo recebe os 12 e fica igual ao backend nos 31 arquivos dos patches; um backend no estado 0.8.0 (0001..0011 antigos) é resetado e reaplica os 12 com o `0012` por último. `ninja ps2runtime` e `ninja ps2run` recompilaram sem erros: `ps2run.exe` **92.841.472 bytes** (92.840.960 na 0.8.0). Launcher **0.8.1** (`kLauncherVersion`/VERSIONINFO `0.8.1`, changelog novo), `BulletsRecomp.exe` com **4.738.712 bytes** e autoteste **23 de 23 PASS** com a ISO válida.
- **O que NÃO foi feito nesta rodada** — a pedido do usuário, **o jogo não foi aberto** para esta correção: não houve escuta em janela nem nova execução de filme no runtime; a validação do áudio é a offline acima (dados reais da ISO + simulação fiel do decoder) mais a recompilação do runner. A dublagem pt-BR por TTS local e as Fases 2–5 da ROTA A continuam pendentes.

---

## Novidades da 0.8.0

- **Fase 1 da ROTA A — player nativo de filmes `.PSS` (FFmpeg LGPL; IPU fora dos filmes)** — o jogo continua rodando a máquina de estados dos filmes e o OSD, mas as funções pesadas de abrir, avançar um quadro, fechar e desenhar o OSD viram stubs MIPS em `patches\bullets-film.pnach` (`0x2DE548` → syscall `0x100`, `0x2DEB48` → `0x101`, `0x2DE938` → `0x102`, `0x2DC380` → `0x104` no-op). Um gateway HLE em `runtime/src/kernel.cpp` (`n >= 0x100`, `handle_syscall`) chama `ps2::film::hle_syscall` em `runtime/src/film.cpp`; os stubs são aplicados ao ELF antes da tradução (`port.sh --pnach`) e também via `patches.txt` em tempo de execução.
  - **Leitura e decodificação**: a thread de emulação enche um buffer circular de 2 MiB com `disc::read` (os patches de disco continuam valendo); uma thread trabalhadora demuxa os packs de 16 KiB (`00 00 01 BA`/PES), decodifica MPEG-2 com `libavcodec` (`mpeg2video`, 1 thread) e escala cada quadro 512×448 ou 640×448 para o canvas 640×448 RGBA com `libswscale`; o áudio `SShd`/`SSbd` sai em PCM 48 kHz estéreo s16. A fila de vídeo tem 16 quadros (~0,5 s), o buffer de áudio tem 2 s e a abertura espera até 12 s por 16 quadros, 1 s de PCM ou EOF.
  - **Relógio e fim**: o PCM do filme é somado à saída em `runtime/src/iop/spu2.cpp` (`film::audio_mix`) e avança o relógio do filme; `film_step` apresenta os quadros pelo PTS. O fim só acontece quando o relógio alcança a duração do áudio, o worker chega ao EOF e a fila de vídeo esvazia; depois do fim do relógio o PCM que ainda chega do worker é drenado sem ser somado (evita deadlock em `push_pcm`) e os quadros finais são consumidos sem esperar o PTS (o filme nunca termina com quadros pendentes).
  - **FFmpeg LGPL compartilhado**: `scripts\setup-ffmpeg.ps1` baixa o build LGPL shared do Windows x64 (4 DLLs: `avcodec-63`, `avutil-61`, `swscale-10`, `swresample-7`; ~105 MB com headers/bibliotecas) para `backend\third_party\ffmpeg` (fora do Git). O `CMakeLists.txt` exige o prefixo `PS2_FFMPEG_DIR`, linka `libavcodec.dll.a`/`libavutil.dll.a`/`libswscale.dll.a` e copia as DLLs para junto do `ps2run.exe`; o script é chamado por `setup-backend.ps1`, `build-game.ps1` e `build.ps1`.
- **Legendas dos filmes em pt-BR** — `runtime/src/film_subs.cpp` traz os **41 blocos, 324 textos** extraídos do bundle `/FILE.BIN` e o mapa `kMovieSub[46]` (0 = sem bloco; ENDING2 = filme 4 → bloco 41; `LG_0`/`EV1_4\1_01` → bloco 1). O player escolhe a legenda pelo quadro exibido (`[início-5, fim+4]`), desenha o texto branco com contorno preto via GDI (Segoe UI −15 px, quebra em até 560 px, centralizado na âncora 640×448) e compõe sobre o quadro; os acentos, `…` e quebras em duas linhas foram conferidos em folhas de quadros e na janela. **Os créditos gravados dentro do próprio MPEG-2** (nomes, “< Cast >”) continuam parte do vídeo original; o que é traduzido são as legendas do bundle.
- **Overlay do filme na janela** — `ps2::film::overlay_fetch` publica o quadro composto (RGBA) e `host/window.cpp` o entrega na thread de desenho: no renderizador PCSX2 via `show_panel_pixels`, no caminho SDL/clássico via textura (`draw_film_sdl`). O retângulo se ajusta à janela em 4:3 ou 16:9 (`--widescreen`), é recalculado quando a janela é redimensionada (`SIZE_CHANGED`) e no arranque do modo SDL, e o menu/nota do F1 tem prioridade: ao fechar, o overlay do filme volta. Funciona também com `PS2_ONE_THREAD=1`. Sem janela (headless), não há overlay; `PS2_FILM_DUMP`/`PS2_FILM_DUMP_EVERY` gravam PPMs 640×448 e `PS2_FILM_MOVIE` força o índice em testes com o disco redirecionado.
- **Validação resumida** — 7 filmes completos no boot sem save (`--ntsc`): `LG_0`, `OP_0` real (sem redirect), `OP_1`, `ENDING1`, `ENDING2`, `EV1_4\1_01` e `EV5_8\8_08`, todos com 0 erros de envio e `fim`/`close` limpos. O áudio do ENDING2 (`ending2_audio_ssbd.bin`) bate bit a bit nos primeiros 2,4369 s do WAV de `PS2_DUMP_AUDIO`. Skip pelo botão Start, menu F1, redimensionamento, widescreen, SDL/clássico e um thread foram testados em janela. Veja a tabela completa em [Estado verificado (0.8.0)](#estado-verificado-080).
- **Patch, build e launcher** — `patches\0011-film-player.patch` (11 arquivos, +2.500/−6 linhas, incluindo `.gitignore`, `CMakeLists.txt`, `host/window.cpp`, `runtime/include/ps2/film.hpp`, `runtime/src/film.cpp`, `runtime/src/film_subs.cpp/.hpp`, `gs.cpp/.hpp`, `spu2.cpp`, `kernel.cpp`) soma-se aos 10 patches anteriores; `scripts\apply-patches.ps1 -Check` reconhece os **11 patches** no backend atual e num clone limpo do commit `8e7b63b`. O `ps2run.exe` reconstruído tem **92.840.960 bytes** e leva as 4 DLLs do FFmpeg ao lado. Launcher **0.8.0** (`kLauncherVersion`/VERSIONINFO `0.8.0`, changelog novo), `BulletsRecomp.exe` com **4.738.200 bytes** e autoteste **23 de 23 PASS** com a ISO válida. Os 3.096 patches do ELF incluem as 16 palavras do `bullets-film.pnach`.
- **O que NÃO entrou (Fases 2–5)** — I/O, áudio, renderização e kernel/EE nativos continuam para as próximas fases; os outros 39 filmes da tabela não foram executados individualmente (os 7 acima cobrem todos os formatos de bloco testados) e o ritmo PAL 50 Hz não foi remedido nesta rodada.

---

## Novidades da 0.7.0

- **Correção pós-publicação - jogo travando em "Jogo em execução" com um dispositivo HID pendurado (`patches\0010-pad-hid-hang.patch`)** - o boot com janela ficava parado depois de `[vu0] recording`: o `SDL_Init` (HIDAPI/DirectInput/RawInput) abria a interface HID do controle Xbox 360 com fio, cujo driver não respondia a `DeviceIoControl`, e o processo esperava para sempre sem criar a janela (o launcher mostrava "Jogo em execução"). O `host/window.cpp` agora testa as interfaces HID presentes com timeout antes do `SDL_Init`; quando alguma não responde, aquela execução sobe com `SDL_JOYSTICK_HIDAPI=0`, `SDL_DIRECTINPUT_ENABLED=0` e `SDL_JOYSTICK_RAWINPUT=0`, mantendo XInput/WGI (o controle Xbox 360 continua funcionando: `[pad] Xbox 360 Controller (Xbox 360) in port 1`). `PS2_PAD_SAFE=1` força esse modo e `PS2_PAD_SAFE=0` pula o teste. Validado com o `ps2run.exe` do Desktop em `--window` (NTSC 400 quadros e PAL 150 quadros, exit 0, janela 976×760 a 60 fps, captura do boot em pt-BR "Verificando dados salvos neste PC."). A release 0.7.0 do GitHub ainda não inclui este patch; o Desktop do usuário já está atualizado.
- **Fase 0 da ROTA A — créditos/final sem congelar (IPU PCSX2 + modelo de ciclos do EE)** — o travamento nos créditos tinha causa no **ritmo**: o modelo antigo de ciclos do EE cobrava um período de ~492,3 linhas por imagem onde o jogo conta 525, então a produção de vídeo ficava ~6,6% acima do consumo de áudio; o FIFO enchia e o decodificador travava. Duas correções:
  - **Modelo de ciclos por instrução (`patches\0009-ee-cycle-model.patch`)** — `recomp/r5900.hpp` (`cycle_cost`), `recomp/codegen.cpp`, `runtime/src/interp.cpp` e `runtime/src/ee_tier1.{hpp,cpp}` passam a somar um custo ponderado por operação (base 1; `Lwc1` 9; `Lh/Lhu` 5; `Ldl/Ldr` 6; `Lb/Lbu/Lw/Lwu/Ld/Lq/Lwl/Lwr/Lqc2` 4; `Sh` 3; `Sdl/Sdr` 4; `Swc1` 7; `Sb/Sw/Sd/Sq/Swl/Swr/Sqc2` 2; `Mfc1/Cfc1` 13; `Mtc1/Ctc1` 12; `CLt/CLe` 11; `CvtSW` 11; FPU single 10; branches 5/3/2), aplicado nas 373 unidades recompiladas (`generated\10000bullets`). Medido no boot sem save (`--ntsc`, `OP_0` redirecionado para `ENDING2.PSS`): LG_0 com período médio **524,43 linhas** (cauda 905.933) e ENDING2 com **525,24 / mediana 525,19 linhas** (cauda média 920.901; histograma 525×1.566, 526×156), sem congelar.
  - **IPU fiel ao PCSX2 (`patches\0008-ipu-pcsx2.patch`)** — `runtime/src/ipu/ipu.cpp` e `tables.hpp` foram substituídos pelo port do decodificador do PCSX2 (FIFOs de 8 QWC/BP/FP, VLC/DCT/IDCT, CSC, PACK, temporização e estado), com avisos de licença em `NOTICE.txt` e `runtime/src/ipu/NOTICE`; `runtime/src/memory.cpp` passou a fazer a leitura de 64 bits do IPU numa única operação (o CMD tem efeito colateral). O teste de referência `tests/ipu_random.cpp` teve os hashes atualizados para o decodificador novo (comportamento e tempos mudam de propósito). Os 5 testes de IPU passam: `ps2idctexacttest` (4.485.684 blocos, 0 diferentes), `ps2ipubdecintratest`, `ps2ipuoutendtest`, `ps2ipuoutslicetest` e `ps2ipurandomtest` (0 falhas; 198.551 comandos, 32.905 slices inteiros, 37.393 códigos quebrados, 93.645 esperas).
  - **Validação completa**: boot no-save até 21.000 quadros com o runner limpo (`fix_21000.log`): exit 0, **9.570 comandos CSC** (270 do LG_0 + 9.300 imagens do ENDING2 inteiro), `out 699.602.400 qwords, busy 0 decoding 0`, `[ee] halted: frame limit reached`, sem freeze; 103.328.716.287 ciclos. Validação limpa de 5.200 quadros (`fix_5200.log`): exit 0, 25.586.155.971 ciclos, CSC 7:1.994, `out 155.161.936 qwords, busy 0 decoding 0`. Os dois logs são do build com a correção da cava do HUD (abaixo).
- **Correção de boot do HUD de 3 dígitos (`bullets-pc.pnach`)** — a cava do HUD em `0x675C5C..0x675DCF` ficava dentro da rotina de cópia otimizada de `0x675C10`, chamada no boot por `jal 0x675C10` em `0x58BEE4`; o primeiro build da 0.7.0 desviava para `0x675CE4` dentro da cava e quebrava em `lwl/lwr` com `0xFFFF8C57`, parando em 0 quadros. O pnach agora substitui `0x675C10..0x675C38` por uma cópia byte a byte equivalente (mesmo retorno e mesmo preenchimento com zeros, 11 palavras), liberando de fato `0x675C3C` em diante; o build aplica **3.080 patches** (108 linhas do HUD). Boot no-save mínimo (300 quadros), os 5 testes de IPU, estados v14 e as capturas do HUD (Crow 50 em 2 dígitos; 500 em 3 dígitos) foram refeitos com o build corrigido.
- **Correções no runtime e nos mods (`patches\0007-runtime-fixes.patch`)** — `runtime/src/system.cpp`: `g_pad_latched` (o botão entregue ao jogo no quadro, incluindo replay/gravação) no **TIRO RÁPIDO**; **ENCHA RÁPIDO** reconhece estado salvo com o mod já aplicado (`35`/`150`/s) e volta a registrar `[mod] ... recarga do gage` (o log estava fora do bloco certo); `kStateVersion = 15` (estados antigos de versão 4–14 continuam carregando, com o IPU reiniciado).
- **Patches e atualização** — `patches\` agora tem **10 patches** (`0007-runtime-fixes.patch` 4.871 B, `0008-ipu-pcsx2.patch` 161.547 B, `0009-ee-cycle-model.patch` 11.154 B, `0010-pad-hid-hang.patch` 7.902 B). O `scripts\apply-patches.ps1` passou a resolver **patches empilhados** (um patch posterior mexe em linhas do arquivo alterado por um anterior): `-Check` e a aplicação funcionam no backend já atualizado, num clone limpo do commit `8e7b63b` e num backend da 0.6.0 (0001..0006 aplicados), aplicando só os 0007..0009 e chegando ao mesmo conteúdo byte a byte.
- **Launcher 0.7.0** — `kLauncherVersion` e VERSIONINFO `0.7.0` (`FileVersion 0.7.0.0`), changelog atualizado; `BulletsRecomp.exe` com **4.738.200 bytes**; autoteste **23 de 23 PASS** com ISO válida.
- **O que NÃO entrou (Fase 1 e seguintes)** — os vídeos `.PSS` continuam decodificados pelo IPU emulado e **não são traduzidos**: créditos, narração de abertura e legendas de cenas fora do bloco de diálogos seguem em inglês. A Fase 1 (player nativo FFmpeg/DXVA, remover o IPU do caminho de execução e legendas/FMV em pt-BR) e as Fases 2–5 da ROTA A ficam para as próximas versões. O ritmo foi medido no modo `--ntsc` (59,94 Hz), o mesmo usado nos testes de filme; o modo PAL 50 Hz não foi remedido nesta rodada.

---

## Novidades da 0.6.0

- **Tradução pt-BR das telas de UI (pack `pack\ptbr`: 22 → 70 texturas próprias)** — `scripts\make-ptbr-pack.py` passou a desenhar do zero (nenhum pixel copiado do jogo) as telas que ainda estavam em inglês:
  - **Título** (`386ea4ea`): **NOVO JOGO / CARREGAR JOGO / OPÇÕES** (a arte de fundo e o "©TAITO CORP. 2005" continuam originais).
  - **Opções** (`1c21dc3b` e ajuda `d81d50d0`): OPÇÕES, DIFICULDADE / NORMAL, VOLUME BGM, VOLUME SFX, AJUSTE DE ÁUDIO / MONAURAL / ESTÉREO, VIBRAÇÃO SIM/NÃO, CONFIGURAR BOTÕES, SAIR, com as linhas de ajuda ("Define a dificuldade do jogo.", "Configura os botões do controle." etc.).
  - **Controles** (`5cab72c1` e telas de botões): tela de configuração de botões com os rótulos em pt-BR.
  - **Save/Load** (`d81d50d0`, `5cab72c1`, `947ceb39`, `6ed9d61c`, `a74569ac`, `e3284f05` e afins): **SALVAR / CARREGAR**, **VAGA 1..**, slots **SALVAR / SEM DADOS**, **"Carregar?" Sim / Não**, **"Salvar jogo neste arquivo?"**, informações de arquivo e avisos.
  - **Preparação de batalha** (grade de habilidades, `3b924883` prompts, `cfb12d8b` nomes): **AUMENTAR NÍVEL / VAGA DE HABIL. / OPÇÕES / SAIR**, ajuda ("Escolha o personagem.", "Selecione a habilidade.", "Salve a habilidade na vaga." etc.), nomes e descrições das habilidades e prompts **Trocar personagem / Escolha / Confirmar / Sair**.
  - **Pausa** (`2d436f22` **PAUSA**, `18406156` **SAIR / REINICIAR**, `b1c27c5a` diálogo **Repetir? / Sim / Não**).
  - **Resultado** (`7833f089` **RESULTADO**, `a8a7d987` diálogo **Repetir? / Sim / Não / Voltar à seleção de personagem.**, `183e7149` atlas de classificação/letras remapeado com acentos).
  - **Habilidades** (`cfb12d8b`): ESQUIVA, MORTE FATAL, DRAGÃO, PASSO SOMBRIO, MUNDO PERFEITO, TIRO CEGO, ESCOPETA, TIRO CAÓTICO, TEMPO DE BALA, TIRO GUIADO, GANCHO, AUTOMÁTICO, CORRER, FÚRIA, MEDIDOR+, GRANADA, VIDA+, TIRO DE FACA, ACROBATA, ESCUDO DE ENERGIA, FORÇA DE ENERGIA.
  - **HUD** (`b4c77967`) atualizado e prompts de botão com glifos de PlayStation em pt-BR (`make_ps_prompts`).
- **Novas tabelas pt-BR no `patches\bullets-ptbr.pnach`** — além das 30 mensagens de save/load e dos botões Sim/Não:
  - **STAGE RESULT**: cabeçalhos **MELHOR / TOTAL / RANGO / PONTO** (`0x78CB48`) e os 11 rótulos **PONTOS FASE, TEMPO, TAXA ABT., TAXA CRÍTICA, TAXA DRAGÃO, RAJADAS, MÁX COMBO, ABATES, BÔNUS, SEM DANO, PERFEITO** (`0x78CC48`).
  - **Mensagens de habilidade adquirida** (`0x31DC60`): verbo **ADQUIRIU** (`0x78D050`), os **22 nomes de habilidades** no bloco inglês de `0x78D0B8..0x78D1EF` (Dragão, Finta, Passo Sombrio, Mundo Ideal, Escudo Mágico, Tiro Guiado, Tiro Cego, Tiro Caótico, Automático, Fúria, Escopeta, Granada, Morte Fatal, Tiro de Faca, Força Mágica, Medidor+, Vida+, Tempo de Bala, Gancho, Escopeta, Acrobata; o slot `xxx` fica como está) e o prefixo **Lv → Nv** (`0x31F48C`, palavra `2404002E`). As tabelas usam o charset de 1 byte do jogo (Latin-1 − `0x20`, espaço `0x00`, terminador `0xFF`); os acentos existem no atlas de fonte do jogo (`ae0b94cb`).
  - **Sim/Não com acento**: a tabela de diálogos de confirmação (`0x791C08`/`0x791C18`) passou de "Sim/Nao" para **"Sim/Não"** (glifo `C3` = ã), conferida em tela no diálogo "Carregar? Sim / Não".
  - Combinado com o `bullets-pc.pnach`, o build aplica **3.069 patches** no ELF extraído (`scripts\build-game.ps1`).
- **Prompts PlayStation em pt-BR no pack principal** — `pack\ptbr` agora inclui versões próprias dos 4 prompts/janelas (`fcaf3ead`, `3b924883`, `d00740ff`, `f2f58ac5`) com glifos de PlayStation e texto em pt-BR ("Escolha / Confirmar / Voltar / Sair / Trocar personagem", "Cancelar"). Com o chip **Botões Xbox** ligado (padrão), o `pack\xbox` sobrescreve esses 4 nomes com a arte de botões Xbox; desligado, ficam os prompts de PlayStation em pt-BR (antes voltava a arte original em inglês).
- **Launcher 0.6.0** — `kLauncherVersion` e VERSIONINFO `0.6.0` (`FileVersion 0.6.0.0`), changelog atualizado, autoteste `pack-texturas` ajustado para os nomes em comum entre os packs (70 do pt-BR; com Xbox, os 4 nomes iguais sobrescrevem o pt-BR e ao desligar o conteúdo do pt-BR volta). `BulletsRecomp.exe` com **4.738.200 bytes**, autoteste **23 de 23 PASS**.
- **Validação em jogo (PCSX2 GS headless, source states em `_work\*.state`)** — capturas com o pack/pt-BR e o pnach novos: título, opções, telas de botões, save, load ("Carregar? Sim / Não"), preparação de batalha/AUMENTAR NÍVEL, HUD, tutoriais 1–8, pausa ("PAUSA / SAIR / REINICIAR" e diálogo "Repetir? Sim / Não"), STAGE RESULT (cabeçalhos, MÁX COMBO/ABATES, diálogo Repetir?) e a tela **SELEÇÃO DE FASE DE BATALHA LIVRE** (FASE 01/02, ABATES, COMBO MÁX., "Derrote 180 inimigos!", "Selecione a fase." e prompts). Veja [Estado verificado](#estado-verificado-060).
- **O que não muda** — 846 diálogos (`bullets-ptbr-disc.bin`, 199 entradas, 121.284 bytes), 8 mods, HUD de munição em 3 dígitos, SAVE/LOAD rápido, HD REMASTER e boot sem as telas de idioma/vídeo.

---

## Novidades da 0.5.0

- **Mod MUNIÇÃO 500/80 (8º chip, `PS2_AMMO500=1`)** — o gerenciador do jogador (`[0x802810]`) tem a capacidade do pente em `+0x570`, definida pela rotina `0x385B60` conforme o ID do personagem (`0x7DA392`: Crow 0, Dragon 1, Alice 2, Volis 3, Black Alis 4). O mod troca **60 → 500** (metralhadoras de Volis/Black Alis) e **10 → 80** (pistolas da Alice), mantendo o **MUNIÇÃO 50** para as pistolas do Crow (14 → 50). O chip fica na grade 4+4 da seção **MODS DE JOGO**, desligado por padrão (`launcher.ini` → `[mods] ammo500=off`).
- **HUD de munição em 3 dígitos** — o contador de munição original só tinha 2 descritores de dígito (dezena e unidade), então valores ≥ 100 não cabiam. O `patches\bullets-pc.pnach` ganhou **97 linhas** de patch (cava livre `0x675C5C..0x675DCF`): stubs nas rotinas de desenho parado (`0x1519A0`, desvio em `0x151FBC`) e de rolagem (`0x152318`, desvio em `0x1524C0`), uma sub-rotina `UPDATE` que reescreve os **3 descritores** em `0x675D90` conforme o valor (≥ 100: centena x=270, dezena x=281, unidade x=292, largura 12, altura 32, y=419; < 100: layout original x=269/285, largura 16, terceiro slot em x=-1000) e o limite dos dois laços de dígitos de 2 para 3. Abaixo de 100 o HUD fica **idêntico ao original** (2 dígitos). Validado em capturas: metralhadora 500 → ×06, ×118, ×165, ×237, ×356, ×475 e ×491 estável em 3 dígitos; Alice 80 → ×06, ×22, ×46, ×70 e ×71 estável em 2 dígitos; Crow 50 (estado real `combat1.state`, sem forçar capacidade) → ×06, ×22 e ×41 estável em 2 dígitos; sem mod, 12 quadros comparados com o baseline não-HUD deram **0 pixels** de diferença significativa no HUD.
- **Tela preta no Clube/Japão corrigida** — o `patches\bullets-ptbr-disc.bin` antigo (139.482 bytes, 187 entradas) tinha entradas contíguas que atravessavam setores e corrompiam scripts ao carregar o Clube; foi remontado pelo script `_work\tr\assemble.py` por regiões de script (cabeçalho `BRDPATCH`, 199 entradas, **121.284 bytes**, sha1 `1627dc346e24`, round-trip com 0 divergências) e validado Mansion/Club/Range e LOAD pelo título.
- **Mensagens de save PC-nativas** — 7 blocos de `bullets-ptbr.pnach` (#0, #4, #12, #16, #23, #24 e #27) foram reescritos no mesmo tamanho para o texto PC-nativo "SAVE DATA (PC)" / "NAO REMOVA O SAVE DATA (PC)", sem acentos (charset de 1 byte do jogo). As telas #0, #4, #23, #24, #26 e #28 foram conferidas em captura; a #27 ("Carregando os dados de jogo...") ainda não tem captura.
- **SAVE/LOAD rápido no cartão** — `host/window.cpp`, `runtime/src/iop/sio2.cpp` e `runtime/include/ps2/card_io.hpp` (novo) fazem os quadros em que o jogo grava/formata/verifica o memory card passarem sem a espera do relógio de 50/60 Hz (cerca de 85 quadros para gravar e 110 para formatar/criar; ~0,2 s em vez de 1,7–2,5 s), descartando o som atrasado ao final do trecho. Funciona automaticamente em modo janela; a conferência em janela real ainda está pendente.
- **Launcher 0.5.0** — versão 0.5.0, 8 chips de mods (novo **MUNIÇÃO 500/80**), textos/changelog atualizados, `BulletsRecomp.exe` com **4.736.707 bytes** (`FileVersion 0.5.0.0`, `ProductVersion 0.5.0`); autoteste **23 de 23 PASS**. O plano de execução exporta `PS2_AMMO500=1` quando o chip está ligado; o `launcher.ini` ganhou `[mods] ammo500=off`.
- **Build e patches** — `patches\0001-runtime-system.patch` regenerado (**31.892 bytes**, 8 mods, `PS2_DISC_PATCH`, save/load rápido do cartão); `scripts\apply-patches.ps1 -Check` → **6 patches já aplicados**; `scripts\build-game.ps1 -Iso ... -NoExplore`: exit 0, **2607 patches** no ELF extraído e no `patches.txt`, 373 unidades, runtime reconstruído (2 arquivos).
- **Validação em jogo (PCSX2 GS headless)** — HUD de 3 dígitos e mods de munição conferidos em capturas com o build estático (veja [Estado verificado](#estado-verificado-050)); os estados de gameplay disponíveis são do Crow (pente 14), então os caminhos de 500 e 80 foram exercitados no estado `combat1.state` com a capacidade do gerenciador forçada em 60/10 por um patch de teste temporário (a mesma variável `+0x570` que o mod altera); o teste com personagem Alice/Volis real ainda não foi feito.

---

## Novidades da 0.4.0

- **Tradução pt-BR das texturas (tutoriais, HUD, menus, mapa e avisos)** — a tradução que faltava para os textos desenhados como textura chegou no pack próprio `pack\ptbr` (**22 PNGs** redesenhados do zero por `scripts\make-ptbr-pack.py`; nenhum pixel foi copiado das texturas do jogo). O launcher mescla `pack\ptbr` em `saves\texpack` **sempre** (independente do chip **Botões Xbox**) e o renderizador PCSX2 aplica os PNGs como substituição de texturas (`PS2_TEX_PACK`; log `[gs] texture pack: 22 replacements in ptbr`). O que está traduzido:
  - **9 banners do tutorial** (`6b37b9b5` ataque normal, `2429bef5` recarregar com START+BAIXO, `220c5403` pulo, `7f85b9d2` analógico esquerdo, `56aaf70e` travar mira, `d152087a` trocar de alvo, `5a85db2d` marca de alvo, `dbdcd99b` Tiro Crítico e `a708d904` marcador do radar), com ícones próprios de botão, seta e D-pad.
  - **HUD** (`b4c77967`): rótulos ESQUIVA, CEGAR, VAGA 1/2/3, BALA 1/2/3, ESCALAR, DRAGÃO, CHUTE, KUNGFU, ESCOPETA, PULO, DESORDEM, GUIADO, FLAUTA, FÚRIA, GRANADA, FACA, ESCUDO, MORTE, PERFEITO e ENERGIA.
  - **Menus, mapa e ícones** (`16ae1996`, `14a76de9`, `9d05fbc8`, `4ffe3d97`, `6a9301f5`, `139aeb32`): MOVER, EDITAR HABIL., SALVAR, CARREGAR, "Escolha o destino.", "Configure as habilidades.", "Salvar jogo.", "Carregar jogo.", "Pular tutorial? Sim/Não", ITÁLIA/JAPÃO, "-NOVO-", "Personagens inimigos", "APERTE!" e os ícones de L1/L2/R1/R2 e dos botões.
  - **Destinos e arte do mapa** (`d62700eb`, `77729c31`): pinos próprios do mapa — "Estande Subterrâneo do Bucho" e "Club Orchidea".
  - **Avisos e telas** (`7bd66655`, `51420f40`, `ecd7bec9`, `76b0f850`): "PRESSIONE START" no título, "Carregando...", contador "ABATES" e os papéis dos créditos (ex.: Vidente, Homem, Mestre, Dono do Pub, Informante, Atendente).
- **Pack de botões Xbox em pt-BR (`pack\xbox`)** — os 4 PNGs próprios de `scripts\make-xbox-pack.ps1` agora estão traduzidos: barras de prompt com **"Trocar personagem", "Escolha", "Confirmar", "Voltar", "Sair"** e as molduras de janela com **"Cancelar"**. O chip **Botões Xbox** (ligado por padrão) decide se eles entram na mescla; com ele desligado, `saves\texpack` fica só com o pack pt-BR e voltam as barras/janelas originais do jogo (em inglês e com glifos de PlayStation).
- **Launcher 0.4.0 — mescla dos packs** — `syncTexturePacks` (em `core.cpp`) copia `pack\ptbr` e, se o chip estiver ligado, `pack\xbox` para `saves\texpack`, comparando byte a byte, e **remove PNGs obsoletos** (inclusive os do Xbox quando o chip é desligado). O plano de execução exporta `PS2_TEX_PACK=saves\texpack` sempre que houver PNG na pasta. O autoteste ganhou o teste `pack-texturas` (22 do pt-BR sempre + 4 do Xbox ao ligar + remoção ao desligar + re-sincronização de PNG adulterado).
- **Título sem textura inútil** — o PNG `3264d2e2...-80002681.png` (tela de título) era uma captura de framebuffer, não uma textura amostrada pelo jogo: substituí-lo não mudava nada em jogo. Foi removido do pack/script; o título mantém a arte original (© Taito Corp.) com o "PRESSIONE START" traduzido.
- **Validação em jogo (PCSX2 GS headless)** — capturas com o pack pt-BR: título "PRESSIONE START"; hub/mapa com ITÁLIA, MOVER/EDITAR HABIL./SALVAR/CARREGAR, "Escolha o destino." e "Club Orchidea"; banners de ataque, recarga, pulo, analógico, mira, troca de alvo, marca de alvo e Tiro Crítico; HUD (ESQUIVA, CEGAR, VAGA 1, BALA 1, CHUTE, PULO); "Pular tutorial? Sim/Não". Com o pack Xbox mesclado (26 texturas), a barra do hub aparece com "Escolha / Confirmar / Voltar". **Ainda sem captura de tela**: banner do radar (`a708d904`), contador "ABATES" (`ecd7bec9`), "Carregando..." (`51420f40`), "-NOVO-" (`6a9301f5`), créditos (`76b0f850`), "JAPÃO" (`4ffe3d97`) e as molduras "Cancelar" (`d00740ff`/`f2f58ac5`).
- **O que continua pendente** — legendas de cenas fora do bloco de diálogos (ex.: holograma), textos pré-renderizados/créditos dentro de vídeos `.PSS` e a tradução dos diálogos/SAVE (as mesmas 846 mensagens + 30 mensagens de save/load da 0.3.0). O mod **JUDAS 1 TIRO** foi **cancelado a pedido do autor** e saiu da lista de pendências. Veja [Limitações conhecidas](#limitações-conhecidas).

---

## Novidades da 0.3.0

- **Mod MIRA FIXA (`PS2_FIXED_AIM=1`)** — 7º chip da seção **MODS DE JOGO** (desligado por padrão; `launcher.ini` → `[mods] fixed_aim=off`). Enquanto o jogador está com alvo travado (`[mgr+0x130] != 0` e `[mgr+0x134] != 0`, gerenciador em `[0x802810]`), o runtime mantém o estreitamento do marcador (+0x138) em **1.0** (marcador totalmente fechado/vermelho = mira fixa no ponto crítico) e a janela de **Critical Shot** (+0x320) em 1, para todos os personagens. Validado em jogo no estado `tut7.state` (tutorial de tiro): sem o mod, ao trocar de alvo com R2 o valor +0x138 cai para **0,477** no frame 55640 e volta a 1,0 no frame 55700; com `PS2_FIXED_AIM=1` ele fica em **1,0** em todos os frames e o log registra `[mod] frame 55500: mira fixa ativada (PS2_FIXED_AIM)`.
- **Tradução pt-BR dos diálogos (`PS2_DISC_PATCH`)** — novo patch de dados `patches\bullets-ptbr-disc.bin` (formato `BRDPATCH`, 139.482 bytes: 187 scripts de diálogo, 137.226 bytes de trechos reescritos): os **846 textos** do bloco inglês de diálogos do `FILE.BIN` foram traduzidos para pt-BR (com acentos e `…` suportados pelo charset do jogo) e são aplicados em tempo real pelo runtime (`runtime/src/disc.cpp`, `disc::read`) sobre o disco original — **a ISO e o ELF do disco não são alterados**. O launcher exporta `PS2_DISC_PATCH=<gameDir>\bullets-ptbr-disc.bin` quando o arquivo existe; o `build-game.ps1` copia o patch de `patches\` para a pasta do jogo (`[build-game] traducao pt-BR: bullets-ptbr-disc.bin copiada para a pasta do jogo`). Validado em jogo: intro, hub e missão "Bucho's Underground Shooting Range" com falas como *"Valeu."* (Crow) e *"Ei, esqueceu alguma coisa? Os outros dois saíram faz uns minutos."* (Master) renderizando com acentos.
- **Sem opção de idioma** — removida a opção e o argumento `--language` do launcher, do `launcher.ini` e do plano de execução. O `patches\bullets-pc.pnach` agora força o idioma inglês (id 0) e confirma a tela "Select Language" sozinho (`0x369560 lw a0,($v0)` → `ori a0,zero,0`; `0x36956C andi v0,v0,0x4000` → `ori v0,zero,0x4000`), além de continuar pulando "Current Video Mode". Boot sem nenhum botão chega ao título "PRESS START BUTTON" em ~6.600 frames.
- **Save sem "(8MB)"** — o `patches\bullets-ptbr.pnach` removeu as 26 ocorrências de "(8MB)" das mensagens de save/load; conferido nas telas de SAVE: *"Salvar o jogo?"* (Sim/Não) e *"O SAVE DATA (PC) no slot 1 nao esta formatado. Formatar o SAVE DATA (PC) no slot 1?"*.
- **HD REMASTER** — chave `[launch] hd_remaster` (padrão off) e `PS2_HD_REMASTER=1` no plano de execução; quando ligada, o preset de imagem força **escala 4x**, `look=sharp`, `sharp_2d=sharpest` e `deinterlace=off` (imagem mais nítida, sem desentrelaçamento suave). Validado no launcher/autoteste e no plano de execução; **não** regrava os vídeos FMV da ISO nem os textos gravados como textura.
- **Versão 0.3.0 sem "beta"** — `BulletsRecomp.exe` com **4.722.777 bytes**, `FileVersion 0.3.0.0`, `ProductVersion 0.3.0`, selo/título sem "BETA", 7 chips na grade 4+3; `--selftest`: **23 de 23 PASS**. `patches\0001-runtime-system.patch` regenerado (**23.518 bytes**, inclui `runtime/src/system.cpp` e `runtime/src/disc.cpp`); `scripts\apply-patches.ps1 -Check` confirma os 6 patches já aplicados; `scripts\build-game.ps1 -Iso ... -NoExplore` terminou com **exit 0**, aplicou **2515 patches** no ELF extraído, traduziu as 373 unidades e copiou o `bullets-ptbr-disc.bin` para a pasta do jogo.
- **O que NÃO entrou nesta versão** — o mod **JUDAS 1 TIRO** (primeira luta contra o Judas/Crow morrer com um tiro) não foi implementado: a luta não foi alcançada nos testes e o HP dos inimigos não foi localizado no runtime; o chip não existe na 0.3.0 (pedido **cancelado pelo autor** na 0.4.0; não é mais pendência). Os textos de tutorial/menus/HUD/legendas desenhados como textura continuam em inglês (veja [Limitações conhecidas](#limitações-conhecidas)).

---

## Novidades da 0.2.5

- **Mod TIRO RÁPIDO (`PS2_FAST_SHOOT=1`)** — 6º chip da seção **MODS DE JOGO (APLICADOS AO INICIAR)**, **desligado por padrão** (`launcher.ini` → `[mods] fast_shoot=off`), ao lado de MUNIÇÃO 50, RECARGA RÁPIDA, STAMINA LONGA, ENCHA RÁPIDO e MENOS DANO (a grade do cartão virou 3+3). Com o mod ligado:
  - **segurar o botão de tiro = rajada automática**: enquanto o quadrado (botão de tiro) fica pressionado e a arma está em uso (+0x577 = 1..4, fora de recarga), o runtime repõe o pedido de tiro (+0x554) a cada **5 frames**, e o jogo dispara alternando as duas pistolas (+0x574) até o pente esvaziar. Medido no estado `tut31950.state` (2 balas já usadas, pente 14): segurando o quadrado por 60 frames, **11 disparos** (frames 32007, 32012, 32017, …, 32057, a cada 5 frames) contra **1 disparo** sem o mod; segurando até o fim, **12 disparos** (pente cheio no frame 32062) e recarga completando no frame 32101. A rajada para quando o pente esvazia e volta no próximo toque depois da recarga.
  - **toque com a arma em uso = disparo imediato**: quando o jogo já pediu o tiro (+0x554 != 0), o progresso do disparo (+0x578) vai direto ao limiar (+0x579) e o disparo sai no frame seguinte, em vez de esperar o carregamento de ~13 frames. Em rajada de toques (um toque a cada 10 frames, 12 toques), saíram **12 disparos** (pente esvaziando no frame 32152) contra **9 disparos** sem o mod (intervalo de 13–14 frames); a cada 7 frames, 12 contra 6. O primeiro disparo saindo do estado parado continua igual ao original (7 frames, animação de sacar a arma), e um toque isolado depois de a arma voltar ao estado parado também.
  - os temporizadores das duas pistolas (+0x575/+0x576) sobem 4× mais rápido durante o disparo e na saída do estado 0x0E, encurtando o idle depois da rajada (a arma volta ao estado livre ~10 frames após soltar o botão).
  - **Teste em 19 estados salvos** (tutoriais, hub, SAVE, play, crow, lutas, críticos, lock-on, idle, kill, clube): nenhum crash em nenhum; nos estados de luta/tiro a rajada funciona (disparos a cada 5 frames enquanto o quadrado fica pressionado) e no hub, SAVE, play, crow e tutoriais sem arma o mod não age.
- **Patch e launcher** — `patches\0001-runtime-system.patch` regenerado (**18.690 bytes**; `scripts\apply-patches.ps1 -Check` confirma os **6 patches já aplicados** no backend do commit `8e7b63b`); `BulletsRecomp.exe` **4.717.819 bytes** (`FileVersion 0.2.5.0`, `ProductVersion 0.2.5`), título/pôster/versão **v0.2.5**, cartão *EXTRAS & PROGRESSO* com 6 chips (3+3), changelog novo e `launcher.ini` com `[mods] fast_shoot`; `BulletsRecomp.exe --selftest`: **23 de 23 PASS** (roundtrip e plano de execução agora com `PS2_FAST_SHOOT`, vazio quando desligado e `=1` quando ligado).
- **Tradução pt-BR**: sem avanço além da 0.2.4 nesta versão — continuam traduzidas as **30 mensagens de save/load** e os botões **Sim/Não** (`patches\bullets-ptbr.pnach`); textos do mapa/hub, HUD, menus e diálogos continuam em inglês (veja [Limitações conhecidas](#limitações-conhecidas)).

---

## Novidades da 0.2.4

- **5 mods de jogo no launcher (seção MODS)** — o cartão *EXTRAS & PROGRESSO* ganhou uma fileira **MODS DE JOGO (APLICADOS AO INICIAR)** com 5 chips liga/desliga (todos **desligados** por padrão; gravados em `launcher.ini` → `[mods]`):
  | Chip | Chave em `launcher.ini` | Variável no processo do jogo | Efeito |
  |---|---|---|---|
  | **MUNIÇÃO 50** | `[mods] ammo50` | `PS2_AMMO50=1` | as pistolas do Crow (pente 14) passam a ter **pente 50** |
  | **RECARGA RÁPIDA** | `[mods] fast_reload` | `PS2_FAST_RELOAD=1` | recarga mais rápida: acelera os estados 2/3/4 do gerenciador da arma e antecipa o fim da espera da animação |
  | **STAMINA LONGA** | `[mods] slow_gage_drain` | `PS2_SLOW_GAGE_DRAIN=1` | o **Gun Gage** (barra laranja) perde só 25% do valor a cada gasto (drena 4× mais devagar) |
  | **ENCHA RÁPIDO** | `[mods] fast_gage_fill` | `PS2_FAST_GAGE_FILL=1` | a recarga automática do **Gun Gage** fica 5× mais rápida (limite 150/s), em **qualquer dificuldade** (o "ENHE RAPIDO" do pedido) |
  | **MENOS DANO** | `[mods] low_damage` | `PS2_LOW_DAMAGE=1` | a perda de HP vira 10% do dano recebido (arredondada para cima) para **todos os personagens** |
  - Os mods ficam em `patches\0001-runtime-system.patch` (`runtime/src/system.cpp`, `apply_game_mods`) e só agem no processo do jogo: o gerenciador do jogador fica em `[0x802810]` (+0x570 pente, +0x57A estado, +0x61E fase da recarga) e as barras em `0x7FB700` (4 entradas de 0x18 bytes; entrada 0 = Gun Gage, 1 = HP; +8 velocidade, +0x10 atual). O launcher zera as variáveis `PS2_*` desligadas para não vazarem de uma execução para outra.
- **"MEMORY CARD" → "SAVE DATA" e tradução pt-BR das mensagens de save/load** — o `patches\bullets-ptbr.pnach` substitui o antigo `bullets-save-data.pnach` e reescreve, por mensagem inteira, as **30 mensagens** gravadas no ELF em `0x68EA00..0x68F410` (VA `0x78DA00..0x78E410`, arquivo + `0xFF000`):
  - Traduz as frases de verificação, formatação, criação, gravação e leitura do cartão (ex.: *"Salvar o jogo?"*, *"Verificando o SAVE DATA (8MB)(PC) no slot 1. Nao remova o SAVE DATA (8MB)(PC) do slot 1."*, *"Os dados de jogo foram salvos no SAVE DATA (8MB)(PC) no slot 1."*), usando o charset de 1 byte do jogo (`0x00` espaço, `0x10..0x19` 0–9, `0x21..0x3A` A–Z, `0x41..0x5A` a–z, `0x01..0x1F` pontuação, `0xFF` quebra de linha, `FF FF` terminador) — **sem acentos**, que não existem no conjunto de glifos.
  - Como a rotina do jogo (`0x324E00..0x326400`) copia cada mensagem com o **tamanho fixo original**, cada patch grava o texto novo + `FF FF` + `0x00` até completar o mesmo tamanho do bloco (2476 bytes no total nas 30 mensagens).
  - Também troca os rótulos **Yes/No** dos diálogos de confirmação (tabela de glyphs de 32 bits em VA `0x791C08`/`0x791C18`, slots ingleses) por **Sim/Não**.
  - O patch é aplicado no preparo do port (`pnach.py apply` → `patched\SLES_534.81` + `patches.txt`) e em tempo de execução pelo runner via `--patches` (depois do mempatch PC); o ELF do disco e a ISO não mudam.
- **Versão 0.2.4** no launcher, no manifesto, no VERSIONINFO (`0.2.4.0`) e na lista *NOVIDADES / CHANGELOG* (5 mods, SAVE DATA/tradução, botões Xbox e patch `.pnach` no preparo do port).

---

## Novidades da 0.2.3

- **Tela "Current Video Mode" removida** — `patches\bullets-pc.pnach` (novo patch de código do jogo) pula a tela "Current Video Mode" (PAL 50 Hz / Start Game / Test NTSC / Set Video Mode): depois de escolher o idioma em "Select Language", o jogo segue direto para a história. O `scripts\build-game.ps1` agora passa todos os `patches\*.pnach` ao `port.sh` (`--pnach`), que aplica o patch no ELF extraído antes de traduzir (o ELF do disco e a ISO não são alterados).
- **Botões Xbox em mais telas** — o `pack\xbox` passou de 2 para **4 PNGs próprios** (desenhados por `scripts\make-xbox-pack.ps1`, nada recortado do jogo):
  - `fcaf3eade846e5fd-62b24b5e301ef8b-00001693.png` (1024×32): barra de prompts do mapa/hub — d-pad **Select**, **A** Confirm, **Y** Return.
  - `3b924883f4a07781-b13d5882407f0703-00001a93.png` (1024×64): barra da tela **BATTLE PREPARATION** (e SKILL EDIT) — d-pad **Select**, **A** Confirm, **Y** Exit/Return.
  - `d00740ffb787cabb-9793d609d3a94aca-00001e53.png` (512×128): moldura de janela com barra de seleção azul e aviso **Y Cancel** (substitui a textura original com "△ Cancel").
  - `f2f58ac52812ef61-c4cbd3889b4a09ee-00001e53.png` (512×128): moldura de janela com barra de seleção azul e aviso **A Cancel** (substitui a textura original com "✕ Cancel").
- **Sincronização do pack Xbox por conteúdo** — o launcher compara os PNGs byte a byte (`syncXboxPack`), recopia qualquer arquivo alterado (mesmo com o mesmo tamanho) e remove PNGs obsoletos de `saves\texpack`. O autoteste `pack-xbox` cobre os 4 PNGs, a re-sincronização de um arquivo adulterado e a remoção de um PNG antigo.
- **Versão 0.2.3** no launcher, no manifesto e no VERSIONINFO (`0.2.3.0`); a lista *NOVIDADES / CHANGELOG* do launcher foi atualizada.

---

## Novidades da 0.2.2

- **Launcher redesenhado (1240×700)** — visual novo em aço escuro e vermelho, seguindo o layout aprovado:
  - **Barra de título** "10.000 BULLETS · PC RECOMPILATION · LAUNCHER v0.2.2" com minimizar, maximizar e a **engrenagem**, que abre o menu do port: **Preparar port (compilar da ISO)**, **Cancelar compilação**, **Abrir logs**, **Abrir pasta de saves** e **Abrir no GitHub**.
  - **Coluna esquerda**: pôster do herói com selo de versão, situação e caminho da ISO (**Escolher ISO…** / **Detectar**), estatísticas (tempo de jogo, tamanho de `saves`, FPS alvo, renderizador e status), linha de atividade recente e o botão largo **▶ JOGAR / INICIAR 10.000 BULLETS** (vira **ENCERRAR JOGO** em execução e **COMPILANDO…** durante o build).
  - **Coluna direita**: cartões *OTIMIZAÇÕES & FLUIDEZ* (chaves *Carregamento rápido*, *Modo PC*, *Botões Xbox* e **FPS sem limite**; combos de **taxa de vídeo (60 Hz nativo)**, renderizador, escala, velocidade do EE, qualidade da imagem, nitidez 2D, V-Sync, desentrelaçamento, run-ahead e idioma; chaves *Widescreen 16:9*, *Tela cheia* e *Música do launcher*), *EXTRAS & PROGRESSO* (pontos de habilidade e faixa de música) e *GITHUB UPDATES & COMUNIDADE* (versão, **BUSCAR ATUALIZAÇÕES**, link do repositório e o changelog da versão).
- **60 FPS / 60 Hz+**:
  - **Taxa de vídeo (60 Hz nativo)** — `[video] rate=pal|ntsc` e combo no cartão *OTIMIZAÇÕES & FLUIDEZ*. `pal` (padrão) mantém o relógio original do disco PAL (50 Hz); `ntsc` passa `--ntsc` ao runner e força 59,94 Hz (o jogo roda ~20% mais rápido, como no console em modo NTSC). O badge **FPS ALVO** mostra `50 FPS`, `60 FPS` ou `SEM LIMITE`.
  - **FPS sem limite** — `[launch] unlock_fps=on|off` (chave *FPS sem limite*) → `PS2_NO_LIMIT=1`: o runtime deixa de esperar pelo relógio da tela e pelo dispositivo de som, e o jogo roda o mais rápido que a máquina permitir (60 Hz+). O som fica fora de passo — a opção avisa no log/status.
  - Também configuráveis no launcher: **run-ahead** (`--run-ahead 0..2`), **velocidade do processador EE** (`PS2_EE_SPEED`, 100–400%) e **idioma do jogo** (`--language auto/en/fr/de/it/es`).
- **Build universal sem AVX2** — o patch `patches\0006-no-avx2.patch` remove a detecção automática de AVX2 do `backend\scripts\cxx.sh` (sem `-mavx2` e sem `PS2_AVX2=1`): jogo e runtime agora são compilados para x86-64 sem exigir AVX2 e rodam em qualquer processador x86-64. O build registra `avx2: off (build universal, sem AVX2)`. As instruções AVX que restam no `ps2run.exe` (138 símbolos verificados com `llvm-objdump` durante o desenvolvimento) vêm de bibliotecas com despacho em tempo de execução.
- **Removido o patch de vídeo que não funcionava** — o antigo `patches\game\10000bullets.pnach` atingia `0x3D1E20`, um trecho de menu de debug morto do ELF, e por isso não tirava a tela "Current Video Mode". O patch errado foi retirado nesta versão e substituído na 0.2.3 pelo `patches\bullets-pc.pnach`, que remove a tela pelo fluxo retail (veja [Novidades da 0.2.3](#novidades-da-023)).
- **Versão 0.2.2** no launcher, no manifesto e no VERSIONINFO (`0.2.2.0`).

---

## Novidades da 0.2.1 (correções)

- **Música do launcher corrigida (sem chiado, sem picotar)** — o decodificador dos streams `VDS` em `launcher\core.cpp` tinha dois erros:
  1. **Interleave de canais**: os dados estéreo alternam **blocos de `0x400` bytes (64 blocos ADPCM) por canal** (L, R, L, R…), conforme o campo `+0x14` do cabeçalho VDS; o código antigo alternava bloco a bloco (L/R/L/R a cada 16 bytes), trocando os canais e picotando o som.
  2. **Escala do ADPCM do SPU2**: a fórmula agora é a mesma do hardware/runtime (`backend\runtime\src\iop\spu2.cpp`): residual `((int16_t)(nibble << 12)) >> shift`, predição `(h1*f0 + h2*f1 + 32) >> 6` com os filtros 0–4 (`{0,0},{60,0},{115,-52},{98,-55},{122,-60}`), clamp em `[-32768, 32767]` e histórico `h1/h2` contínuo por canal. A fórmula antiga errava o ganho e o estado do filtro.
  - Resultado nas 20 faixas: **0,000% de amostras cortadas** em todas, correlação L/R entre **+0,579 e +0,956** e RMS entre 0,117 e 0,295. A faixa padrão 3 ("Junk! Junk! Junk!") tem 4.388.608 quadros (91,43 s a 48 kHz), RMS 0,179, correlação L/R **+0,956**, 0,000% de clipping e 98,6% da energia abaixo de 4 kHz (0,9% em 4–8 kHz e 0,5% acima de 8 kHz; na 0.2.0: RMS 0,092, correlação +0,564 e clipping de 0,010%).
  - O marcador de cache subiu para **`saves\music\decoder.txt` = 3**: os `track_*.wav` gerados pelo decodificador antigo são apagados e refeitos sozinhos ao abrir o launcher.
- **Build do port corrigido ("O termo 'powershell.exe' não é reconhecido")** — `scripts\build-game.ps1` rodava `setup-backend.ps1` e `apply-patches.ps1` chamando `powershell.exe` pelo nome **depois** de carregar o `env.ps1` do backend, que reconstrói o PATH só com o toolchain portátil e o Windows (`System32`, sem `WindowsPowerShell\v1.0`). Por isso o **PREPARAR PORT** parava com `build-game.ps1:45` / "Compilação não concluída (código 1)", sem gerar `ps2run.exe`, e o **JOGAR** dizia "Runner não encontrado". Agora `build-game.ps1`, `setup-backend.ps1`, `build.ps1`, `run.ps1` e `build-launcher.ps1` chamam o Windows PowerShell pelo **caminho absoluto** (`%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe`). O `apply-patches.ps1` usa o `git` do MinGit portátil (que o `env.ps1` coloca no PATH) e ganhou o parâmetro `-Check`.
- **Versão 0.2.1** no launcher, no manifesto e no VERSIONINFO do executável (`0.2.1.0`). O `apply-patches.ps1 -Check` confere os patches sem alterar nada.

---

## Novidades da 0.2.0

- **Launcher novo** (`BulletsRecomp.exe` 0.2.0; a 0.2.1 traz as correções de música e build acima, janela 1240×860 redimensionável/maximizável): tema escuro em aço e vermelho, barra de título própria, cabeçalho com logo em duas linhas, selo "PC RECOMPILATION", **última jogada**, estado da versão, **PREPARAR PORT** e **JOGAR**.
- **Painel do herói** com a arte do jogo inteira **centralizada** no quadro, sobre margens escuras lisas (sem espelho da arte, sem título e sem selo sobrepostos), e o bloco de controles na base em degradê: status do port, validação e caminho da ISO, botões **Escolher ISO…** / **Detectar**.
- **Cartões de opções**: *Otimizações & Fluidez* (ligáveis na hora), *Extras & Progresso* (mod de pontos de habilidade e música do launcher) e *GitHub Updates & Comunidade* (versão, novidades, atualização automática, link do repositório). Rodapé com atividade ao vivo e badges reais (port, ISO, tempo de jogo, tamanho de `saves`, GitHub).
- **Música no launcher**: 20 faixas estão gravadas como streams `VDS` (ADPCM PS2) dentro da ISO; o launcher indexa e decodifica a faixa escolhida para `saves\music\track_XX.wav` **na sua máquina** e toca em loop. A decodificação da 0.2.0 saiu com interleave e escala ADPCM errados (som picotado/chiando); **corrigida na 0.2.1**. O cache de WAVs é versionado (`saves\music\decoder.txt`) e os arquivos antigos são refeitos. A faixa padrão é a **3 ("Junk! Junk! Junk!")** — pode trocar com ‹ › ou desligar no cartão de opções. Nenhum áudio do jogo vai para o repositório.
- **Otimizações e extras ao jogar** (via variáveis de ambiente só do processo do jogo):
  - *Carregamento rápido* (`PS2_CD_FAST=1`): leituras de CD/DVD respondem na hora, sem as esperas de tempo do console.
  - *Modo PC*: troca a marca "PlayStation" por "PC" nas **mensagens de memory card/salvamento** gravadas no executável do jogo (mempatch gerado a partir da sua ISO, 80 blocos) e deixa o título da janela só "10.000 Bullets" (`PS2_TITLE_CLEAN=1`).
  - *Botões Xbox*: pack de texturas próprio (`pack\xbox`, 2 PNGs desenhados para este projeto) carregado sobre os prompts de botão (`PS2_TEX_PACK`).
  - *Pontos de habilidade* (`PS2_SKILL_POINTS`): credita uma vez por execução, para cada um dos 5 personagens, o valor escolhido (1.000 a 999.999, limitado a 999.999) assim que o save é carregado e o jogo começa.
- **Renderizador padrão agora é o PCSX2 GS ("Acelerado (Direct3D 12)")**; o renderizador clássico continua disponível no combo.
- **Tempo de jogo e última jogada**: o launcher soma os segundos de jogo e grava a data da última sessão em `launcher.ini`; os dois aparecem no cabeçalho e no badge do rodapé.
- **Atualizações pelo GitHub**: ao abrir (se ligado) e pelo botão **BUSCAR ATUALIZAÇÕES**, o launcher consulta a API pública de releases; se houver versão mais nova, o botão vira **BAIXAR vX** e abre a página do release.
- **Autoteste ampliado**: 23 verificações (antes 16), incluindo mempatch PC, pack Xbox, streams VDS/música (com checagem de decodificação limpa: amostras no limite e RMS) e comparação de versões.

---

## Estado verificado (0.8.6)

Tudo abaixo foi executado nesta máquina em 30/12/2026, **sem abrir o jogo em janela e sem microfone físico** (o jogador não foi aberto nesta rodada): o estúdio foi exercitado no Edge headless (`--headless=new`) via CDP em tempo real, com amostras injetadas na página e um mock da pasta `gravacoes`, e o WAV resultante passou pelo importador real.

| Item | Resultado |
|---|---|
| Estúdio (`scripts\dub\estudio.html` + `--estudio`) | `gravacoes\ESTUDIO.html` gerado com 324 falas, 41 blocos, 0 já em `pack\vozes`, 110.898 bytes; template versionado em `scripts\dub\estudio.html`; `scripts\dub\importar-gravacoes.ps1 -Estudio` e `-EstudioHtml <alt>` saíram com exit 0 (prefixos de TTS `../pack/tts` e `../../pack/tts`) |
| Autoteste da página (`#selftest`, Edge headless) | Funções puras **13 passed, 0 failed** (RIFF/fmt/data, PCM16 ≤1 LSB, clamp/NaN, corte −45 dB + 15/60 ms, limiares 100,5%/110%, silêncio, CRC32 0xCBF43926, ZIP local/central/EOCD e CRC) + UI **10 passed, 0 failed** (card, progresso, bloco, filtros, próxima pendente, bloco 34, IndexedDB round-trip de 96.044 bytes) |
| Fluxo completo no Edge via CDP (`_work\dub\test_browser_cdp.js`) | **15 passed, 0 failed**: `stopRec(true)` → WAV 96.044 bytes (48 kHz mono PCM16), UI `gravada · navegador`, persistência após reload (IndexedDB + áudio tocando), `zipStore` 96.164 bytes, limpeza → `0 de 324`; pasta com mock: `connectDir` listou `B01_F02.wav`, salvou `B01_F01.wav` (48.044 bytes), UI `gravada · salva` / `na pasta` / `2 de 324 falas gravadas · 2 na pasta · 1 no navegador`, regravação substituiu o arquivo; 0 exceções não tratadas |
| Importação do WAV do estúdio | `B01_F01.wav` (3,3 s, gerado pelo `encodeWav`) → `pack_estudio\1\0.wav` 3,175 s, 304.842 bytes, PCM16 mono 48 kHz, pico 0,85, `ratio 1.003` `[ok]`, `src_fmt` PCM 16 bits 1 canal 48000 Hz; `vozes.json` com 1 arquivo/3,2 s. ZIP do `zipStore` validado com `zipfile` (2 entradas, CRC e conteúdo iguais) |
| Launcher 0.8.6 | `scripts\build-launcher.ps1` → `BulletsRecomp.exe` **4.750.480 bytes**, SHA256 `6c3c659a08399bc3…` (`FileVersion 0.8.6.0`, `ProductVersion 0.8.6`); `--selftest` com a ISO real → **23 passed, 0 failed, 0 skipped** (`BulletsRecomp selftest 0.8.6`; `paths`/`launch-plan` continuam conferindo `PS2_VOICE_PACK`/`PS2_TTS_PACK`) |
| `apply-patches.ps1 -Check` | 14 patches já aplicados (0001..0014), exit 0; sem patch novo e sem recompilar o runtime (o `ps2run.exe` da 0.8.5 continua: 92.856.320 bytes) |
| Release | `dist\BulletsRecomp-0.8.6.zip` (**130 arquivos** = 129 da 0.8.5 + `scripts\dub\estudio.html`) publicado na tag `v0.8.6`; **sem** `pack\tts`, `pack\vozes`, `gravacoes` e sem assets do jogo |

### O que ainda NÃO foi verificado na 0.8.6

- **Microfone físico**: `getUserMedia`, medidor (`AnalyserNode`), captura por `ScriptProcessorNode` e permissão de microfone não foram exercitados com um microfone real; o fluxo de finalização foi testado com amostras injetadas em `state.rec.chunks`.
- **Seletor real de pasta**: `showDirectoryPicker` e `FileSystemDirectoryHandle` reais (concessão de permissão, persistência do handle no IndexedDB, escrita em disco) não foram exercitados; o teste usou um mock da API. O fallback sem pasta (IndexedDB + download/ZIP) foi testado no Edge headless.
- **Gravações humanas**: nenhum WAV de dublador foi gravado/fornecido; a qualidade com voz real, ruído de sala e o resultado de `-Fit` em gravações humanas não foram avaliados.
- **Escuta em janela do jogo**: o jogo não foi aberto nesta rodada; o runtime 0.8.5 continua com a validação headless da 0.8.5 (bloco 1, 5 cenários com vozes/TTS sintéticos).
- **Outros 40 blocos, vozes in-game, créditos do OP_0/OP_1 e Fases 2–5 da ROTA A**: continuam pendentes, como na 0.8.5.

## Estado verificado (0.8.5)

Tudo abaixo foi executado nesta máquina em 29–30/12/2026. **O jogo não foi aberto em janela** (a pedido do usuário): a validação do runtime foi headless (`PS2_DUMP_AUDIO` em boot sem save, `--ntsc`, `PS2_FILM_MOVIE=5`, 2800 quadros, dumps alinhados pelo início do filme) e o importador foi testado com WAVs sintéticos.

| Item | Resultado |
|---|---|
| Runtime com gravações (`film.cpp`, 0014) | `patches\0014-film-voice-dub.patch` (10 hunks, 10.216 bytes; só `runtime/src/film.cpp`): `load_tts_pack` lê `PS2_VOICE_PACK` + `PS2_TTS_PACK` e escolhe por fala (voz válida > TTS > original); WAV de voz inválido loga `dub: WAV de voz invalido` e cai para o TTS; log `dub: bloco 1, 4 fala(s) (vozes=2 ..., tts=2 ...) (1 janela(s) de atenuacao)`; `tts_playing` em lista e mistura aditiva para sobreposição; janela de atenuação 26/256 e tempos iguais aos da 0.8.4 |
| Boot headless: vozes + TTS, só vozes, só TTS, sem pack, sobreposição | `_work\dub\test_runtime.py`: 5 cenários passaram. Vozes+TTS: correlação 0,9990 / 0,9971 / 0,9991 / 0,9990 nas 4 falas (voz, voz, fallback TTS, TTS); TTS antigo da fala 1 = 0,0101; depois da janela `max diff vs nopack = 0`. Só vozes: `vozes=2, tts=0`, correlação 0,9990/0,9971; falas sem gravação com correlação 0,0025/0,0011 e ganho do original 1,000; depois de 7,5 s `max diff = 0`. Só TTS: bit a bit igual ao dump da 0.8.4 (`dump_pack2.wav`, 844.032 amostras). Sem pack: bit a bit igual a `dump_nopack2.wav` (844.032 amostras). Sobreposição: fala 0 de 4,5 s não atrasa a fala 1 (correlação 0,9971, erro 0,0000 s) |
| Importador de gravações | `scripts\dub\importar_gravacoes.py` (755 linhas) + `scripts\dub\importar-gravacoes.ps1`: `_work\dub\test_import.py` passou nos 9 grupos de testes — PCM16 48 kHz direto, PCM16 44,1 kHz estéreo, PCM24 48 kHz com silêncio/DC/volume baixo, float32 44,1 kHz estéreo, `--fit` (1,22× em 330 Hz sem mudar o tom; 160% com `--max-fit 1.3` fica `ACIMA +23%`), pico 0,85 (27.850–27.854), idempotência sem `--force`, `--status`, `--only 1`, roteiro HTML (90017 bytes, 41 blocos, 324 falas, 6 gravadas) e CSV (325 linhas), aviso de nome inválido, erro para duplicata / fala inexistente / WAV corrompido (exit 1, nada importado) |
| Launcher 0.8.5 | `scripts\build-launcher.ps1` → `BulletsRecomp.exe` **4.750.480 bytes**, SHA256 `37957061ad4e433f…` (`FileVersion 0.8.5.0`, `ProductVersion 0.8.5`); `--selftest --config <ini com a ISO>` → **22 passed, 0 failed, 1 skipped** (o único skip foi `github-update`, GitHub respondeu HTTP 403; `paths` confere `packVozesDir`; `launch-plan` confere `PS2_VOICE_PACK`/`PS2_TTS_PACK` vazios sem WAVs, só TTS, só vozes e ambos) |
| `apply-patches.ps1 -Check` | 14 patches aplicados (0001..0014), exit 0; num backend limpo no commit `8e7b63b`, os 14 aplicam sem conflito (0001..0013 → `film.cpp` idêntico ao pré-0014; 0014 → idêntico ao `film.cpp` compilado) |
| Release | `dist\BulletsRecomp-0.8.5.zip` (**129 arquivos**) publicado na tag `v0.8.5` com o corpo desta seção; **sem** `pack\tts`, `pack\vozes`, `gravacoes` e sem assets do jogo |

### O que ainda NÃO foi verificado na 0.8.5

- **Gravações de dubladores reais**: nenhum WAV de dublador foi fornecido ainda; o importador foi exercitado com WAVs sintéticos (senoides e cópias reformatadas do TTS) e o runtime com esses arquivos importados. Microfone, ruído de sala, vozes humanas e a qualidade percebida das gravações reais não foram testados.
- **Escuta em janela**: tudo foi conferido por correlação/ganho no WAV do `PS2_DUMP_AUDIO`; não houve escuta em alto-falante nesta rodada.
- **Outros 40 blocos**: só o bloco 1 (`EV1_4\1_01`) foi exercitado no runtime com o pack de teste; os outros blocos usam os mesmos tempos do formato (`scripts\tts\falas_ptbr.json`) e têm WAVs de TTS gerados, mas não foram executados individualmente.
- **Vozes in-game e créditos do OP_0/OP_1**: falas dentro do jogo continuam em inglês; os créditos em vídeo do `OP_0`/`OP_1` seguem em inglês.
- **Fases 2–5 da ROTA A**: não iniciadas.

## Estado verificado (0.8.4)

Tudo abaixo foi executado nesta máquina em 29/12/2026. **O jogo não foi aberto em janela** (a pedido do usuário): a validação da dublagem foi headless (WAVs do pack + `PS2_DUMP_AUDIO` do runtime) e offline.

| Item | Resultado |
|---|---|
| Pack TTS local | `pack\tts\1..41\*.wav`: **324 WAVs** (41 blocos, 858,4 s, 82.421.832 bytes) + `tts.json`; gerado por `scripts\tts\make_tts_pack.py --engine winrt --voice "Microsoft Daniel"` em 48,1 s; 323/324 dentro de 110% da janela da legenda (só `sub 40 #11`: 1,02 s para alvo 0,90 s); as falas #7 dos subs 28 e 29 terminam 0,02 s antes de a próxima começar |
| Runtime TTS (`film.cpp`) | `patches\0013-film-tts-dub.patch`: `load_tts_wav` (RIFF PCM16 mono/estéreo, 8–96 kHz, reamostragem linear para 48 kHz), `load_tts_pack` (WAVs de `<pack>\<bloco>\<i>.wav`; log `[film] tts: bloco 1, 4 fala(s) ... (1 janela(s) de atenuacao)`), agenda em `audio_mix` e atenuação 26/256 na janela `[start − 0,6 s, max(end + 0,30 s, fim do WAV)]`, juntando falas com pausa ≤ 3,5 s |
| Boot headless com e sem pack (`--ntsc`, sem save) | `OP_0` redirecionado para `EV1_4\1_01.PSS` + `PS2_FILM_MOVIE=5`, 2800 quadros, `PS2_DUMP_AUDIO` com `PS2_TTS_PACK=E:\BulletsRecomp\pack\tts` e com `PS2_TTS_PACK` vazio: no filme `EV1_4\1_01` (começa em 27,44 s do dump) as 4 falas entram em 27,726 / 31,559 / 36,726 / 39,893 s do dump (= 0,283 / 4,117 / 9,283 / 12,450 s do filme), correlação 0,999 / 0,998 / 0,999 / 0,999; ganho medido do original na janela 0,1015 nas 4 falas; depois de 15,8 s do filme, `max|pack − nopack| = 0`; antes do filme, 0; pico 28.384, 0 amostras em clipping. `LG_0` (forçado como filme 5, 9,013 s): 2 falas (0,283 s e 4,117 s), correlação 0,996 / 0,999; as falas 3–4 não tocam (começam depois do fim do filme) |
| Áudio sem pack vs. ISO | `PS2_DUMP_AUDIO` sem TTS bate com o áudio extraído da ISO (`_work\tts\film_audio\*.PSS.wav`) com correlação 1,0000 em `LG_0` e `EV1_4\1_01` |
| Launcher 0.8.4 | `scripts\build-launcher.ps1` → `BulletsRecomp.exe` **4.744.822 bytes**, SHA256 `ac02fd6a31b172f7687a168e9866ecb142911401d56c791bf4c2a553e589514d` (`FileVersion 0.8.4.0`, `ProductVersion 0.8.4`); `--selftest --config <ini com a ISO>` → **23 passed, 0 failed, 0 skipped** (`paths` confere `packTtsDir`; `launch-plan` confere `PS2_TTS_PACK` vazio sem WAV e igual a `pack\tts` com WAV) |
| `apply-patches.ps1 -Check` | 13 patches aplicados (0001..0013), exit 0 |
| Release | `dist\BulletsRecomp-0.8.4.zip` (**126 arquivos**) publicado na tag `v0.8.4` com o corpo desta seção; **sem** `pack\tts` (gerado localmente) e sem assets do jogo |

### O que ainda NÃO foi verificado na 0.8.4

- **Escuta em janela**: a dublagem foi conferida pelo WAV do `PS2_DUMP_AUDIO` (correlação e ganho), não com o jogo aberto em janela; a qualidade subjetiva do TTS e o volume relativo música/voz em um alto-falante real não foram ouvidos.
- **Outros 40 blocos**: só o bloco 1 (`EV1_4\1_01`) foi exercitado no runtime; os outros blocos têm os WAVs gerados (324 falas) e usam os mesmos tempos do formato, mas não foram executados individualmente.
- **Vozes in-game e créditos do OP_0/OP_1**: falas dentro do jogo continuam em inglês; os créditos em vídeo do `OP_0`/`OP_1` seguem em inglês.
- **Fases 2–5 da ROTA A**: não iniciadas.

## Estado verificado (0.8.3)

Tudo abaixo foi executado nesta máquina em 29/12/2026. **O jogo não foi aberto** (a pedido do usuário): a validação dos cards é offline (geometria, pixels e comparação com o layout dos atlas originais); o launcher foi recompilado.

| Item | Resultado |
|---|---|
| Pack pt-BR | `pack\ptbr` com **72 PNGs** (70 anteriores + `ec8842f9…` Mansão e `8e32d63b…` Clube; `77729c31…` e `d62700eb…` refeitos em 1024×1024); `scripts\make-ptbr-pack.py` gerou 72 texturas em pasta de teste e em `pack\ptbr`; os outros 68 PNGs não mudaram (`git status`: só 2 modificados + 2 novos) |
| Cards HD (4) | 1024×1024 salvos com flip vertical; após flip: fundo (14,13,22) alpha 0, foto 864×532 em (68,60) idêntica a `scripts\art\cards\*.png` com alpha 127, painéis brancos RGB 255/alpha 0 nas coordenadas originais, glifos RGB branco alpha ≤ 127 nos blocos de texto; 0 pixels fora de foto/painéis; alpha máximo global 127 |
| Layout vs. original | Painéis dos 4 cards com 100% dos pixels claros nos atlas originais 256×256 (Club Orchidea 7.136, Estande 15.902 em 3 retângulos, Mansão 14.112, Clube 14.175); bboxes dos glifos dentro dos blocos originais; foto no mesmo retângulo 17..232 × 15..147 (4×) |
| Arte e gerador | `scripts\art\paint_art.py` (Mansão) + `scripts\art\paint_more.py` (Clube, Club Orchidea, Estande) + `scripts\art\cards\*.png` (864×532); `scripts\make-ptbr-pack.py` compõe os cards; tudo incluído no zip |
| Launcher 0.8.3 | `scripts\build-launcher.ps1` → `BulletsRecomp.exe` **4.738.712 bytes** (`FileVersion 0.8.3.0`, `ProductVersion 0.8.3`, SHA256 `97b2b77c5d459a254db44088ab616110553fc036448d0f78fdf2486929bb8c39`); `--selftest --config <ini com a ISO>` → **23 passed, 0 failed, 0 skipped** (`pack-texturas`: 72 PNGs próprios + 4 Xbox) |
| Release | `dist\BulletsRecomp-0.8.3.zip` (**121 arquivos**) publicado na tag `v0.8.3` com o corpo desta seção |

### O que ainda NÃO foi verificado na 0.8.3

- **Cards HD em jogo**: a validação é offline (geometria, pixels e previews); o jogo não foi aberto. O runtime já carrega packs 4× pelo mesmo nome/hash, mas a renderização dos 4 cards no hub (incluindo os recém-adicionados Mansão e Clube) ainda não foi vista em tela.
- **Falas em pt-BR na janela do jogo**: continua dependendo de confirmação visual na instalação com o patch `bullets-ptbr-disc.bin` da 0.8.2.
- **Dublagem pt-BR por TTS local e Fases 2–5 da ROTA A**: ainda pendentes.

## Estado verificado (0.8.2)

Tudo abaixo foi executado nesta máquina em 29/12/2026. **Nesta correção o jogo não foi aberto** (a pedido do usuário): a validação do patch é offline, sobre a ISO real e a simulação do `disc::read`; o launcher foi recompilado.

| Item | Resultado |
|---|---|
| Causa das falas em inglês | `bullets-ptbr-disc.bin` da 0.8.1 apontava para `0xB582018..0xB5EB9C8` (offset calculado com `340×2048`); `/FILE.BIN` está no LBA 4129 (`0x810800`) e o bloco inglês em `FILE.BIN+0xB4D8000` = ISO `0xBCE8800`. Nenhuma entrada do patch antigo cruzava o bloco inglês (0 de 199) |
| Patch novo | `patches\bullets-ptbr-disc.bin`: **199 entradas, 121.284 bytes** (118.884 bytes de dados), sha1 `b4637d8aa6e870e3c1e71e5441d7d1c1217f5a8f`; faixa `0xBCE8818..0xBD521C8` dentro de `ISO 0xBCE8800..0xBD52800`; ordenado, sem sobreposição; round-trip 0 divergências |
| Validação contra a ISO | `J:\JOGOS PS2\10.000 Bullets (Europe) (En,Fr,De,Es,It).iso` (2.237.923.328 bytes); ISO 9660: `/FILE.BIN` LBA 4129 (544.788.480 bytes); bloco de 212 setores em `0xBCE8800` idêntico a `_work\en_block.bin`; bytes originais das 199 entradas conferem com a ISO; simulação do `disc::read` (setor a setor e agrupada) = `_work\en_block_ptbr.bin` byte a byte |
| Launcher 0.8.2 | `scripts\build-launcher.ps1` → `BulletsRecomp.exe` **4.738.712 bytes** (`FileVersion 0.8.2.0`, `ProductVersion 0.8.2`); `--selftest --config <ini com a ISO>` → **23 passed, 0 failed, 0 skipped** |
| Release | `dist\BulletsRecomp-0.8.2.zip` (**113 arquivos**) publicado na tag `v0.8.2` com o corpo desta seção |

### O que ainda NÃO foi verificado na 0.8.2

- **Falas em pt-BR na janela do jogo**: a validação desta rodada é offline; o jogo não foi aberto. Para a correção valer, a instalação precisa do patch novo em `backend\games\10000bullets\bullets-ptbr-disc.bin` (o `build-game.ps1` copia de `patches\` ao preparar o port; o zip já traz o arquivo novo).
- **Arte HD dos cards de destino, dublagem pt-BR por TTS local e Fases 2–5 da ROTA A**: ainda pendentes.

## Estado verificado (0.8.1)

Tudo abaixo foi executado nesta máquina em 29/12/2026. **Nesta correção o jogo não foi aberto** (a pedido do usuário): a validação do áudio é offline, sobre os dados reais da ISO e uma simulação fiel do decoder; o runtime e o runner foram recompilados.

| Item | Resultado |
|---|---|
| Causa do bug | `SSbd` = blocos de 512 bytes (256 amostras `int16`) alternando L, R, L, R...; o decoder da 0.8.0 lia pares de `int16` como quadros L/R. No `LG_0` bruto, salto médio ~3.660–3.725 nos limites dos blocos contra ~700 dentro do bloco |
| Formato dos 46 filmes | Varredura dos 46 `.PSS` da ISO (até 4 MiB por arquivo): **46/46** com `SShd` versão 1, 48000 Hz, 2 canais, bloco 512 e `SSbd` múltiplo de 1024 bytes; maior offset de `SShd` = 73.765 bytes (`OP_0.PSS`, 18.424.832 bytes de SSbd = 4.606.208 quadros = 95,963 s) |
| Decoder novo (simulação) | `SSbd` de `LG_0` (432.640 quadros, 9,013 s) e `ENDING2` (14.880.000 quadros, 310,000 s) com chunks aleatórios (1, 3, 7, 255, 513, 1060, 4073, 8191 bytes): saída idêntica, amostra a amostra, ao deinterleave direto (blocos pares = L, ímpares = R); limites de bloco suaves depois do deinterleave (~682 vs ~683 no `LG_0`, ~182 vs ~167 no `ENDING2`) |
| Build | `ninja ps2runtime` em `backend\build\runtime-native-2778075151` e `ninja ps2run` em `backend\build\native-10000bullets`: exit 0; `ps2run.exe` **92.841.472 bytes**; as 4 DLLs do FFmpeg copiadas ao lado |
| Patches | `scripts\apply-patches.ps1 -Check` → **12 patches já aplicados** no backend atual; clone limpo do commit `8e7b63b` recebeu os 12 (`12 patch(es) aplicado(s) agora`) e ficou igual ao backend nos 31 arquivos dos patches (ignorando CRLF); backend no estado 0.8.0 (0001..0011 antigos) foi resetado e reaplicou os 12, com o `0012` por último, ficando igual ao backend |
| Launcher 0.8.1 | `scripts\build-launcher.ps1` → `BulletsRecomp.exe` **4.738.712 bytes**; `--selftest --config <ini com a ISO>` → **23 passed, 0 failed, 0 skipped** |
| Release | `dist\BulletsRecomp-0.8.1.zip` (**113 arquivos**) publicado na tag `v0.8.1` com o corpo desta seção |

### O que ainda NÃO foi verificado na 0.8.1

- **Áudio dos filmes em jogo/janela**: não houve nova execução do `ps2run.exe` nesta rodada (o jogo não foi aberto a pedido do usuário); a correção foi validada pelos dados reais dos 46 filmes e pela simulação do decoder, e o runner foi recompilado. A escuta em janela e a conferência do WAV do `PS2_DUMP_AUDIO` contra o `SSbd` deinterleave ficam para a próxima vez que o jogo for aberto.
- **Dublagem pt-BR e Fases 2–5 da ROTA A**: ainda não iniciadas.

## Estado verificado (0.8.0)

Tudo abaixo foi executado nesta máquina (Windows 11, Ryzen 7 5700G, 32 GB RAM, RTX 3060, Direct3D 12) em 29/12/2026, com o runner reconstruído após o patch 0011 (`backend\build\native-10000bullets\ps2run.exe`, **92.840.960 bytes**, 4 DLLs do FFmpeg ao lado).

| Item | Resultado |
|---|---|
| Build do port | `scripts\build-game.ps1 -Iso "J:\JOGOS PS2\10.000 Bullets (Europe) (En,Fr,De,Es,It).iso" -NoExplore`: exit 0, **3.096 patches** (3.096 no executável), 373 unidades, 52 programas VU, `patches.txt` com os 16 words dos 4 stubs do player; runtime (`film.cpp`, `film_subs.cpp`, `kernel.cpp`, `spu2.cpp`, `gs.cpp`) e `ps2run.exe` compilados sem erros com o FFmpeg LGPL |
| `LG_0.PSS` (filme 2) | 383 packs, 270 quadros, 9,013 s, 4.504.376 B de ES; `fim: quadro 269, relogio 9.013 s de 9.013 s`, `close` limpo (no boot real e nos testes com redirect) |
| `OP_0.PSS` real, sem redirect | 4.077 packs, 2.879 quadros, 95,963 s, 47.983.207 B de ES, **0 erros de envio**; `fim: quadro 2878`, `close` limpo e o jogo reabriu `OP_0` em seguida (fluxo do título), sem travar |
| `OP_1.PSS` (filme 1, redirect + `PS2_FILM_MOVIE=1`) | 5.115 packs, 5.648 quadros, 188,459 s, 47.113.604 B de ES, 0 erros; `fim: quadro 5647`, `close` limpo e reabertura do fluxo |
| `ENDING1.PSS` (filme 3, redirect + `PS2_FILM_MOVIE=3`) | 13.595 packs, 9.600 quadros, 320,000 s, 159.999.953 B de ES, 0 erros; `fim: quadro 9599`, `close` limpo |
| `ENDING2.PSS` (filme 4, redirect + `PS2_FILM_MOVIE=4`) | 13.170 packs, 9.300 quadros, 310,000 s, 154.999.942 B de ES, 0 erros; `fim: quadro 9299, relogio 310.000 s de 310.000 s`, `close` limpo; 11 legendas do bloco 41 disparadas |
| `EV1_4\1_01.PSS` (filme 5, bloco 1) | 2.530 packs, 1.785 quadros, 59,531 s, 29.779.646 B de ES, 0 erros; legendas do bloco 1 nos quadros 5 e 120 e `fim`/`close` limpos |
| `EV5_8\8_08.PSS` (filme 45, bloco 39) | 1.508 packs, 1.064 quadros, 35,504 s, 17.733.212 B de ES, 0 erros; `fim`/`close` limpos |
| Áudio do ENDING2 | WAV 48 kHz estéreo s16 (`PS2_DUMP_AUDIO`): primeiros **2,4369 s** bit a bit iguais a `ending2_audio_ssbd.bin` (posição 1.374.912 amostras = 28,644 s); em execução headless acelerada (~15×, emulador ~920–1.000 fps vs worker ~355 fps) um underrun de ~0,2 s insere silêncio, sem perder nem duplicar amostras |
| Legendas e vídeo (PPM 640×448) | Folhas de quadros do ENDING2 (`dump_full4`: créditos rolando, cena noturna, legendas do bloco 41 em quadros 7440..9210) e de `EV1_4\1_01`/`EV5_8\8_08`; texto branco com contorno preto, acentos (`ç`, `ã`, `é`, `…`), quebra em até 2 linhas e centralização conferidos visualmente |
| Janela — PCSX2 | `win_e2` (ENDING2 após o LG_0, ~29 s de boot): janela 976×760 a 60 fps, `[window] presented by PCSX2's renderer`, capturas em +1,5 s e +4,0 s com o filme correto; `win_sub` (bloco 1 no `LG_0`) com as duas legendas; `win_ws` em `--widescreen` (1296×760, preenchendo o cliente 16:9); `win_1t` com `PS2_ONE_THREAD=1`; `win_int` com redimensionamento por `MoveWindow` (1280×760) e `win_menu` com F1 abrindo o menu sobre o filme e o filme voltando ao fechar |
| Janela — SDL/clássico | `win_sdl` (`PS2_SDL_RENDERER=1`): `[window] presenting through SDL`, quadros e legendas do bloco 1 nas capturas de +1,0 s e +4,5 s, indicando `PS2_GS=pcsx2` no ambiente não impede o caminho SDL do host |
| Skip | Headless (`--press 2300:start:10` no ENDING2): `close (pedido do jogo): 1 quadros na fila, relogio 8.075 s` e reabertura do filme, sem deadlock; em janela (`--press 1900:start:10`): `close ... relogio 1.753 s` e o jogo seguiu |
| Patches | `scripts\apply-patches.ps1 -Check` → **11 patches já aplicados** no backend atual; worktree limpo do commit `8e7b63b` recebeu os 11 patches (`11 patch(es) aplicado(s) agora`), `-Check` confirmou os 11 e o conteúdo dos 11 arquivos ficou igual ao backend (ignorando CRLF) |
| FFmpeg | `scripts\setup-ffmpeg.ps1` executado de novo com o prefixo presente → `[ffmpeg] ja presente em backend\third_party\ffmpeg`, exit 0; `backend\third_party\ffmpeg` com 4 DLLs (105.343.043 B no total com headers/libs) |
| Launcher 0.8.0 | `scripts\build-launcher.ps1` → `BulletsRecomp.exe` **4.738.200 bytes**; `--selftest --config <ini com a ISO>` → **23 passed, 0 failed, 0 skipped** (com `launcher.ini` antigo sem a ISO válida: 18 passed, 0 failed, 5 skipped) |

### O que ainda NÃO foi verificado na 0.8.0

- **Os outros 39 filmes**: só os 7 listados acima foram executados até o fim; os demais `EV1_4`/`EV5_8` e variações não foram abertos individualmente. As legendas foram conferidas visualmente nos blocos 1 e 41; os outros 39 blocos têm os dados extraídos, mas não foram todos vistos em tela.
- **PAL 50 Hz**: todos os testes de filme usaram `--ntsc` (59,94 Hz); o ritmo/áudio dos filmes em PAL não foi remedido.
- **Sessão completa pelo launcher**: o `ps2run.exe` novo foi testado por scripts em quick-dir separado (`_work\ending_rep`); não foi refeita uma sessão de jogo clicando em **JOGAR** no launcher 0.8.0 nem uma instalação limpa do zero (clone + download do FFmpeg + build). O `setup-ffmpeg.ps1` foi executado com o prefixo já presente e o worktree limpo validou só a aplicação dos patches.
- **Fora do Windows**: as legendas usam GDI; em build não-Windows a camada de legenda fica vazia (o alvo do projeto é Windows x64).
- **Créditos pré-renderizados**: nomes e textos gravados dentro do MPEG-2 (ex.: `<Cast>`, nomes dos dubladores) continuam em inglês, pois fazem parte do vídeo original.
- **Fases 2–5 da ROTA A**: não iniciadas nesta versão.

## Estado verificado (0.7.0)

Tudo abaixo foi executado nesta máquina (Windows 11, Ryzen 7 5700G, 32 GB RAM, RTX 3060, Direct3D 12) em 29/12/2026, com o runner reconstruído do zero (runtime limpo a partir dos fontes + 373 unidades regeneradas com o modelo de ciclos + `ps2run.exe` de 92.902.400 bytes).

| Item | Resultado |
|---|---|
| Testes de IPU (5) | `ps2idctexacttest`: 4.485.684 blocos, 0 diferentes; `ps2ipubdecintratest`: 0 falhas; `ps2ipuoutendtest`: 0 falhas; `ps2ipuoutslicetest`: 0 falhas; `ps2ipurandomtest`: 0 falhas (198.551 comandos, 32.905 slices inteiros, 37.393 códigos quebrados, 93.645 esperas) |
| Filme no boot — 5.200 quadros (limpo, sem marcas) | `fix_5200.log`: exit 0 em 114,1 s; 25.586.155.971 ciclos; IPU `7:1994` CSC, `out 155.161.936 qwords, busy 0 decoding 0`; `[ee] halted: frame limit reached` |
| Filme no boot — 21.000 quadros (ENDING2 inteiro) | `fix_21000.log`: exit 0 em 298,2 s; 103.328.716.287 ciclos; IPU `7:9570` CSC (270 do LG_0 + 9.300 imagens do ENDING2), `out 699.602.400 qwords, busy 0 decoding 0`; `[ee] halted: frame limit reached`, sem freeze |
| Ritmo por imagem (marcas) | `val6_5200.log`: LG_0 período médio 524,43 linhas (cauda 905.933); ENDING2 525,24 / mediana 525,19 linhas (hist 525×1.566, 526×156; cauda média 920.901); CSC 7:1994 |
| Estados salvos da 0.6.0 (v14) no runtime novo (v15) | `hub.state` e `combat1.state` carregados (`[state] loaded frame 10400`/`65500`), 300 quadros cada, exit 0 (16,2 s/16,4 s; 2 capturas 640×512 cada; logs `smoke070\hub.log`/`combat1.log`); em `combat1.state` o log `[mod] frame 65500: recarga do gage 7 -> 35/s` confirma a correção do ENCHA RÁPIDO com estado salvo |
| Boot no-save mínimo (sem mods, quick-dir novo) | `_work\boottest_fix1\run.log`: 300 quadros em 6,9 s, exit 0, 1.476.041.551 ciclos, `[ee] halted: frame limit reached`, `[vu] 56 VU1 programs`, nenhum `[mem] read at unmapped`/`missing code` |
| HUD 3 dígitos (regressão pós-correção) | `fin_fix_mg500`: `PS2_AMMO500=1` + capacidade forçada em 60 (mempatch de teste), estado `combat1.state`; exit 0 em 29,4 s; log `[mod] frame 65500: pente 60 -> 500 (PS2_AMMO500, metralhadoras)`; capturas em `_work\fin_fix_mg500_hud_sheet.png`: ×06 (f65508, borrão da rolagem), ×118 (f65600), ×166 (f65640), ×237 (f65700), ×356 (f65800), ×475 (f65900), ×491 estável (f65920–f66300), 3 dígitos sem sobrepor ícone/barra. `fin_fix_crow50`: `PS2_AMMO50=1`, exit 0 em 8,1 s, `[mod] frame 65500: pente 14 -> 50 (PS2_AMMO50)`, capturas em `_work\fin_fix_crow50_hud_sheet.png`: ×06 (f65508) → ×23 (f65520) → ×41 estável (f65540–f66000), 2 dígitos. Contra as capturas antigas da 0.5.0, f65508 ficou idêntico (0 px) e nos quadros seguintes houve pequenas diferenças de cena/HUD por timing (ex.: ×166 em vez de ×165 em f65640); o layout e a leitura dos dígitos foram conferidos nas folhas novas |
| Patches (9) | `apply-patches.ps1 -Check`: 9 já aplicados no backend atual, 9 aplicáveis num clone limpo do `8e7b63b`, 0001..0006 aplicados + 0007..0009 aplicáveis no estado 0.6.0; a aplicação real num clone limpo e num clone 0.6.0 resultou no mesmo conteúdo byte a byte do backend (21 arquivos) |
| Launcher 0.7.0 | `build-launcher.ps1` → `BulletsRecomp.exe` 4.738.200 bytes, `FileVersion 0.7.0.0`, `ProductVersion 0.7.0`; `--selftest --config` com ISO válida: **23 passed, 0 failed, 0 skipped**; no repositório sem ISO configurada: 18 passed, 0 failed, 5 skipped |

### O que ainda NÃO foi verificado na 0.7.0

- **Filmes em pt-BR e player nativo (Fase 1)**: não implementado; os `.PSS` continuam pelo IPU e sem tradução (créditos, narração, legendas). `ENDING1.PSS`, `OP_0.PSS`, `OP_1.PSS` e os filmes `EV1_4`/`EV5_8` não foram revalidados nesta rodada — o teste de 21.000 quadros cobre `LG_0` e `ENDING2` (com `OP_0` redirecionado para `ENDING2`).
- **Modo PAL 50 Hz**: a validação de ritmo foi em `--ntsc` (59,94 Hz); o ritmo em PAL não foi remedido.
- **Slow motion em gameplay**: o modelo de ciclos corrige o período do loop de espera/imagens no boot e nos créditos; não foi feita uma medição de desempenho/áudio dentro de gameplay (missões, combate) nesta rodada.
- **Capturas de tela do ENDING2**: a validação de 21.000 quadros conferiu IPU/CSC/estado final e ausência de freeze pelos contadores do log; não foi gerada uma folha de quadros do filme inteiro.
- **Launcher**: a interface não mudou além do texto de versão/changelog; os testes de tela das versões anteriores continuam valendo.

## Estado verificado (0.6.0)

Tudo abaixo foi executado e conferido nesta máquina (Windows 11, Ryzen 7 5700G, 32 GB RAM, RTX 3060, Direct3D 12) em 28/12/2026.

| Item | Resultado |
|---|---|
| Pack pt-BR (70 PNGs) | `scripts\make-ptbr-pack.py` regenerado em pasta temporária: **70 PNGs**, idênticos byte a byte ao `pack\ptbr` (70/70 iguais); `pack\xbox`: 4 PNGs com os 4 nomes de prompt em comum (sobrescrevem o pt-BR quando o chip está ligado) |
| Launcher 0.6.0 (build) | `scripts\build-launcher.ps1` compilou `BulletsRecomp.exe` com **4.738.200 bytes**; `FileVersion 0.6.0.0`, `ProductVersion 0.6.0`; strings novas do changelog (UTF-16) presentes no exe |
| Autoteste (`BulletsRecomp.exe --selftest`) | **23 de 23 PASS**, 0 failed, 0 skipped; `pack-texturas`: ptbr=70/70, iguais=70, png=70, vazouXbox=nao, resync=ok, comXbox=70/70 (4/4 do Xbox), semXbox=70, removeuX=sim |
| Patches do backend | `scripts\apply-patches.ps1 -Check` → **6 patches já aplicados** (0001..0006) |
| Build do port | `scripts\build-game.ps1 -Iso "J:\JOGOS PS2\10.000 BULLETS.iso" -NoExplore`: exit 0, **3.069 patches** (3.069 no executável), 373 unidades, 52 programas VU, `traducao pt-BR: bullets-ptbr-disc.bin copiada para a pasta do jogo` |
| Tabelas no ELF patched | Conferidos os bytes de `patched\SLES_534.81`: verbo **ADQUIRIU**, 22 nomes em Latin-1 (Dragão, Finta, Passo Sombrio, Mundo Ideal, Escudo Mágico, Tiro Guiado, Tiro Cego, Tiro Caótico, Automático, Fúria, Escopeta, Granada, Morte Fatal, Tiro de Faca, Força Mágica, Medidor+, Vida+, Tempo de Bala, Gancho, Escopeta, Acrobata, `xxx`), `FF` dentro da capacidade de cada slot e `0x31F48C` = `2e 00 04 24` (`Nv`); Sim/Não com `C3` (ã) |
| Diálogos/estados de gameplay | `e_st_story1`/`play6`/`fight1`/`shoot1`/`combat1` (`states_sheet.png`): HUD ESQUIVA/CEGAR/VAGA 1/BALA 1/CHUTE/PULO e falas de tutorial em pt-BR |
| Tutoriais 1–8 | `e_tut1n`..`e_tut8n` (`tut_sheet.png`): todos os banners e textos em pt-BR |
| Título, opções e botões | `v_title` (07740): NOVO JOGO / CARREGAR JOGO / OPÇÕES; `v_option` (08050): OPÇÕES, DIFICULDADE/NORMAL, VOLUME BGM/SFX, AJUSTE DE ÁUDIO/MONAURAL/ESTÉREO, VIBRAÇÃO/SIM/NÃO, CONFIGURAR BOTÕES, SAIR, "Define a dificuldade do jogo."; `v_controls` (08650): "Configura os botões do controle." e prompts Escolha/Confirmar/Sair |
| Save/Load | `v_save` (14300): SALVAR / VAGA 1 / slots **SALVAR** e **SEM DADOS**; `v_load` (08550) e `e_yn` (08400): **"Carregar? Sim / Não"** (acento do "Não" conferido em zoom) |
| Preparação/level-up | `v_prep` (15000), `e_tutmenu` e `v_rank` (16400/16800/17400): PREPARAÇÃO DE BATALHA, AUMENTAR NÍVEL/VAGA DE HABIL./OPÇÕES/SAIR, grade e descrições (ESQUIVA etc.), prompts, "Aumentar nível da habilidade?" e atualização Nv1→Nv2/Pontos 5000→2000 em pt-BR |
| Pausa | `e_p1` (28900..29750): **PAUSA / SAIR / REINICIAR** (persiste pausado); `e_p3` (29400..30500): selecionando SAIR e confirmando, diálogo **Repetir? / Sim / Não** sobre a pausa |
| STAGE RESULT | `e_resfinal` (29650): **RESULTADO**, cabeçalhos **MELHOR / TOTAL / RANGO / PONTO**, rótulos **MÁX COMBO / ABATES**, diálogo **Repetir? / Sim / Não / Voltar à seleção de personagem.**, **PONTOS DE PERÍCIA** |
| Batalha Livre — seleção de fase | `e_chsel` (30700..34000): **SELEÇÃO DE FASE DE BATALHA LIVRE**, FASE 01/02, **ABATES**, **COMBO MÁX.**, "Derrote 180 inimigos!", "Selecione a fase." e prompts Escolha/Confirmar/Sair |

### O que ainda NÃO foi verificado na 0.6.0

- **Mensagem de habilidade adquirida (`0x31DC60`)**: as tabelas foram traduzidas no pnach e conferidas nos bytes do ELF patched, mas a tela não foi alcançada em jogo (o fluxo "AUMENTAR NÍVEL" do hub só mostra o diálogo de confirmação e a atualização de nível; um teste forçando os chamadores no STAGE RESULT não exibiu a mensagem). Falta uma captura em tela.
- **Rótulos do resultado**: dos 11 rótulos da tabela `0x78CC48`, só **MÁX COMBO** e **ABATES** aparecem na tela de derrota usada nas capturas; os outros 9 (PONTOS FASE, TEMPO, TAXA ABT., TAXA CRÍTICA, TAXA DRAGÃO, RAJADAS, BÔNUS, SEM DANO, PERFEITO) não têm captura (dependem de uma fase concluída).
- **Texturas do pack ainda sem captura**: radar (`a708d904`), "Carregando..." (`51420f40`), "-NOVO-" (`6a9301f5`), créditos (`76b0f850`), "JAPÃO" (`4ffe3d97`) e as molduras "Cancelar" (`d00740ff`/`f2f58ac5`).
- **Fora do alcance (vídeos FMV)**: créditos, narração de abertura ("My first memory was of blood, flowing…", "My first thoughts were of revenge.", "That's how it all began.", "It's probably gonna end the same way." — exibida durante o filme `MOVIE\EV1_4\1_01.PSS`, fora do alcance de texto do ELF/RAM/ISO) e legendas de cenas fora do bloco de diálogos (ex.: holograma "You ready, Crow?"), além do copyright original do título.
- **Pendências herdadas**: mensagem #27 ("Carregando os dados de jogo...") sem captura; SAVE/LOAD rápido sem medição em janela real; modo ATAQUE/DESAFIO aparentemente inacessível pelo menu (só TUTORIAL/BATALHA LIVRE/SAIR selecionáveis); HUD real de Alice/Volis/Black Alis e gameplay além do tutorial de tiro/chefes/final não testados nesta rodada.

## Estado verificado (0.5.0)

Tudo abaixo foi executado e conferido nesta máquina (Windows 11, Ryzen 7 5700G, 32 GB RAM, RTX 3060, Direct3D 12) em 27–28/12/2026.

### Verificado na 0.5.0

| Item | Resultado |
|---|---|
| Launcher 0.5.0 (build) | `scripts\build-launcher.ps1` compilou `BulletsRecomp.exe` com **4.736.707 bytes**; `FileVersion 0.5.0.0`, `ProductVersion 0.5.0`; 8 chips de mods (4+4, novo **MUNIÇÃO 500/80**), título/selo `v0.5.0` e changelog atualizados |
| Autoteste (`BulletsRecomp.exe --selftest`) | **23 de 23 PASS**, exit 0, 0 failed, 0 skipped; `config-roundtrip`/`launch-plan` cobrem `modAmmo500`/`PS2_AMMO500` (vazio quando desligado, `=1` quando ligado) além dos outros 7 mods, packs de textura, mempatch, música VDS e GitHub (relatou "última release: v0.4.0, atual 0.5.0, sem atualização") |
| Backend e patches | `patches\0001-runtime-system.patch` idêntico a `git -C backend diff HEAD -- runtime/include/ps2/card_io.hpp runtime/src/disc.cpp runtime/src/iop/sio2.cpp runtime/src/system.cpp` (**31.892 bytes**; 8 mods + `PS2_DISC_PATCH` + save/load rápido do cartão); `scripts\apply-patches.ps1 -Check` → **6 patches já aplicados**; `git -C backend diff --check` sem erros; o debug temporário (`PS2_READWATCH`/`PS2_EXECWATCH`/`PS2_REGPROBE` em `interp.cpp`, `PS2_PATCH_DEBUG` em `system.cpp`) foi removido e não aparece no `ps2run.exe` |
| Build do port | `scripts\build-game.ps1 -Iso "J:\JOGOS PS2\10.000 BULLETS.iso" -NoExplore`: exit 0, **2607 patches** (2510 + 97 do HUD) no ELF extraído e no `patches.txt`, 373 unidades, 52 programas VU, `runtime: built 2 files` |
| HUD 3 dígitos — 500 | `fin_mg500`: `PS2_AMMO500=1` + capacidade forçada em 60 (patch de teste `1 00AD24E0 4 3C`); log `[mod] frame 65500: pente 60 -> 500 (PS2_AMMO500, metralhadoras)`; capturas ×06 (65508), ×118 (65600), ×165 (65640), ×237 (65700), ×356 (65800), ×475 (65900) e ×491 estável (65920–66300) no layout de 3 dígitos, sem sobrepor o ícone da bala (termina em x≈302) nem a barra de vida (começa em x≈308) |
| HUD 3 dígitos — 80 (Alice) | `fin_alice80`: `PS2_AMMO500=1` + capacidade forçada em 10 (`1 00AD24E0 4 A`); log `[mod] frame 65500: pente 10 -> 80 (PS2_AMMO500, pistolas da Alice)`; capturas ×06 (65508), ×22 (65520), ×46 (65540), ×70 (65560) e ×71 estável (65580–65800) no layout original de 2 dígitos |
| Mod MUNIÇÃO 50 (Crow real) | `fin_crow50`: `combat1.state` sem forçar capacidade (Crow, pente 14), `PS2_AMMO50=1`; log `[mod] frame 65500: pente 14 -> 50 (PS2_AMMO50)`; capturas ×06 (65508), ×22 (65520) e ×41 estável (65540–66000) em 2 dígitos |
| HUD sem mod (2 dígitos) | `fin_nomod_hud` (patches atuais, sem mod) comparado com `hud3_base2` (build anterior, ELF original, sem patch de HUD): 12 quadros (65508..65620), região do HUD com **0 pixels** de diferença > 8 (diferença máxima ≤ 8 em 4 quadros, ruído de animação fora do HUD) — layout e dígitos originais preservados |
| Tela preta (Clube/Japão) | `bullets-ptbr-disc.bin` remontado: 199 entradas, 121.284 bytes, sha1 `1627dc346e24`, round-trip mismatches=0; validado Mansion/Club/Range e LOAD pelo título (sem tela preta) |
| SAVE/LOAD rápido | Código presente em `card_io.hpp`/`sio2.cpp`/`window.cpp`, incluído no `0001-runtime-system.patch` e no `ps2run.exe` reconstruído; **ainda sem medição em janela real** |

### Verificado na 0.4.0 (histórico)

| Item | Resultado |
|---|---|
| Launcher 0.4.0 (build) | `scripts\build-launcher.ps1` compilou `BulletsRecomp.exe` com **4.733.806 bytes**; `FileVersion 0.4.0.0`, `ProductVersion 0.4.0`; versão e notas de changelog atualizadas |
| Autoteste (`BulletsRecomp.exe --selftest`) | **23 de 23 PASS**, exit 0, 0 failed, 0 skipped; `pack-texturas` confere **22 PNGs** de `pack\ptbr` (sempre aplicados, inclusive com `xboxButtons=false`), **4 PNGs** de `pack\xbox` (ao ligar o chip), remoção dos PNGs do Xbox ao desligar, remoção de PNG obsoleto e re-sincronização de PNG adulterado; `launch-plan` exporta `PS2_TEX_PACK` com um PNG em `saves\texpack` e deixa vazio sem PNG; `paths` resolve `pack\ptbr` e `pack\xbox` |
| Backend e patches | `patches\0001-runtime-system.patch` idêntico a `git -C backend diff HEAD -- runtime/src/system.cpp runtime/src/disc.cpp` (**27.023 bytes**; 7 mods + `PS2_DISC_PATCH`); `scripts\apply-patches.ps1 -Check` → **6 patches já aplicados**; último build (`scripts\build-game.ps1 -Iso ... -NoExplore`): exit 0, **2510 patches** no ELF extraído, `patches.txt` gerado |
| Packs de textura | `pack\ptbr` gerado por `scripts\make-ptbr-pack.py`: **22 PNGs**; `pack\xbox` regenerado por `scripts\make-xbox-pack.ps1`: **4 PNGs** com rótulos em pt-BR; previews de acentos e larguras conferidos |
| Pack pt-BR em jogo — boot/título | `pk_boot` (frames 6480..6950): arte original do título e **"PRESSIONE START"**; log `[gs] texture pack: 22 replacements in ptbr` |
| Pack pt-BR em jogo — hub/mapa/menus | `pk_hub` (11200), `pk_move2` (24560), `pk_move3` (33560): ITÁLIA, MOVER, EDITAR HABIL., SALVAR, CARREGAR, "Escolha o destino." e "Club Orchidea" com arte própria da boate; `pk_play3` (45060) e `pk_dest2` (42560) idem |
| Pack pt-BR em jogo — banners do tutorial | `pk_tut1` (28030) "Pressione o botão de ataque / para dar um ataque normal."; `pk_tut2` (32600) "Se as balas acabarem..."; `pk_tut3` (33900) "Pressione o botão de pulo..."; `pk_dest2` (42560) "O movimento é controlado / pelo analógico esquerdo."; `pk_tut5` (49830) "Pressione o botão de mira..."; `pk_tut6` (52030) "Pressione o botão de troca..."; `pk_tut7` (55530) "Quando um inimigo estiver travado..."; `pk_tut8` (58530) "Com a mira travada no alvo..."; painel, tiras laterais e ícones próprios sem emendas |
| Pack pt-BR em jogo — HUD e avisos | `pk_tut2`/`pk_tut3` (32600/33900) e `pk_play6`: HUD com ESQUIVA, CEGAR, VAGA 1, BALA 1, CHUTE e PULO; `pk_skip` (19000, a partir de `stage3.state`): janela **"Pular tutorial? Sim / Não"**; prompts **"APERTE!"** nos banners |
| Pack Xbox pt-BR em jogo | pasta de teste `packtest` (22 pt-BR + 4 Xbox; log `[gs] texture pack: 26 replacements in packtest`): `xb_hub` (11200/11260) com a barra **"Escolha / Confirmar / Voltar"**, `xb_move2`, `xb_dest2`, `xb_ptbr1` (diálogo pt-BR) e `xb_tut1`; as molduras "Cancelar" ainda não apareceram em captura |
| Tradução (estado) | **Diálogos** (846 mensagens, 187 scripts, `PS2_DISC_PATCH`), **30 mensagens de save/load** e botões Sim/Não (`bullets-ptbr.pnach`), **22 texturas** próprias em pt-BR (`pack\ptbr`) e **4 texturas** Xbox opcionais em pt-BR (`pack\xbox`). Fora: créditos/cenas em vídeo `.PSS`, legendas de holograma fora do bloco de diálogos e as texturas ainda sem captura de tela |

### Verificado na 0.3.0 (histórico)

| Item | Resultado |
|---|---|
| Launcher 0.3.0 (build) | `scripts\build-launcher.ps1` compilou `BulletsRecomp.exe` com **4.722.777 bytes**; `FileVersion 0.3.0.0`, `ProductVersion 0.3.0`; 7 chips de mods (4+3, novo **MIRA FIXA**), chave **HD REMASTER**, sem opção de idioma, selo/título sem "BETA" e changelog atualizado |
| Autoteste (`BulletsRecomp.exe --selftest`) | **23 de 23 PASS**, exit 0, 0 failed, 0 skipped (`config-roundtrip` com `modFixedAim`/`hdRemaster`, `config-legado` sem `language`, `launch-plan` com `PS2_FIXED_AIM`/`PS2_HD_REMASTER`/`PS2_DISC_PATCH` e sem `--language`) |
| Patches do backend e build do port | `patches\0001-runtime-system.patch` regenerado de `git -C backend diff HEAD -- runtime/src/system.cpp runtime/src/disc.cpp` (**23.518 bytes**); `scripts\apply-patches.ps1 -Check` → **6 patches já aplicados**; `scripts\build-game.ps1 -Iso "J:\JOGOS PS2\10.000 BULLETS.iso" -NoExplore` → **exit 0**, **2515 patches** no ELF extraído, 373 unidades, `avx2: off`, `traducao pt-BR: bullets-ptbr-disc.bin copiada para a pasta do jogo` |
| Boot sem botões + patch pt-BR (runner final) | 6.800 frames sem nenhum `--press`: título "PRESS START BUTTON" no frame 6600; log `[disc] PS2_DISC_PATCH: 187 trecho(s), 137226 bytes` e `[ee] halted: frame limit reached`, exit 0 |
| Tradução pt-BR dos diálogos em jogo | Fluxo hub → MOVE → destino "Bucho's Underground Shooting Range" → diálogo do bar com **"Valeu."** (Crow) e **"Ei, esqueceu alguma coisa? Os outros dois saíram faz uns minutos."** (Master) renderizando acentos; missão carrega o vídeo de abertura, a tela "Skip Tutorial? Yes/No" e o tutorial de tiro |
| Save sem "(8MB)" em jogo | Tela SAVE: **"Salvar o jogo?"** (Sim/Não) e **"O SAVE DATA (PC) no slot 1 nao esta formatado. Formatar o SAVE DATA (PC) no slot 1?"** (Sim/Não), sem "(8MB)" |
| Mod MIRA FIXA — valores em memória | Estado `tut7.state` + `--press 55560:r2:6` (troca de alvo): sem mod, `[mgr+0x138]` = 1,0 (frame 55600) → **0,477** (55640) → 1,0 (55700) e `[mgr+0x320]` = 0; com `PS2_FIXED_AIM=1`, `[mgr+0x138]` = **1,0** em 55600/55640/55700/55800 e `[mgr+0x320]` = **1**, log `[mod] frame 55500: mira fixa ativada (PS2_FIXED_AIM)` |
| HD REMASTER | Autoteste `config`: com `hdRemaster` ligado, `normalizeConfig` devolve `scale=4`, `look=sharp`, `sharp2d=sharpest`, `deinterlace=off`; plano de execução exporta `PS2_HD_REMASTER=1` (vazio quando desligado) |
| Tradução (fora do bloco de diálogos) | **Parcial**: 846 mensagens de diálogo (BRDPATCH) + 30 mensagens de save/load e botões Sim/Não (`bullets-ptbr.pnach`); textos em textura (tutorial, menus, HUD) e legendas das cenas de holograma continuam em inglês |

### Verificado na 0.2.5

| Item | Resultado |
|---|---|
| Patch do runtime e backend | `patches\0001-runtime-system.patch` regenerado de `git -C backend diff HEAD -- runtime/src/system.cpp` (**18.690 bytes**); `scripts\apply-patches.ps1 -Check` → **6 patches já aplicados** no backend do commit `8e7b63b`; runtime (`backend\build\runtime-native-2778075151`, `PS2_EE_LIVE=1`) e runner (`backend\build\native-10000bullets\ps2run.exe`) reconstruídos com ninja |
| Mod TIRO RÁPIDO — segurar o botão | `tut31950.state` + `--press 32000:square:60` + `PS2_FAST_SHOOT=1`: **11 disparos** (frames 32007, 32012, …, 32057, a cada 5 frames; `+0x56C` sobe de 3 a 13) contra **1 disparo** sem o mod; log `[mod] frame 32011: rajada automatica (PS2_FAST_SHOOT)`. Segurando 240 frames: **12 disparos** (pente cheio no frame 32062), recarga completando no frame 32101 (`+0x56C` volta a 0) e nenhum disparo enquanto o pente está vazio |
| Mod TIRO RÁPIDO — toques | 12 toques de 1 frame a cada 10 frames: **12 disparos** com o mod (pente esvaziando no frame 32152) contra **9** sem o mod (disparos a cada 13–14 frames); a cada 7 frames: **12 contra 6**. Toque isolado a partir do estado parado (frames 32000, 32060, 32120, 32180): mesmos frames de disparo do original (32007, 32076, 32136, 32196) |
| Mod TIRO RÁPIDO — 19 estados salvos | `--press <frame+30>:square:45` + `PS2_FAST_SHOOT=1`: exit 0 e sem crash em todos; rajada (`+0x56C` subindo a cada 5 frames) em `tut31950`, `crit3_29450`, `fight2_34450`, `fight3_35750`, `fight4_36450`, `lock34950`, `walk32950`, `idleA_37500` e `kill1_37950`; nenhum efeito em `hub`, `hubchk`, `save_dialog`, `play`, `crow2`, `tut23950`, `tut25950`, `tut29950`, `crit2_28450` e `club15600` |
| Launcher 0.2.5 (build) | `scripts\build-launcher.ps1` compilou `BulletsRecomp.exe` com **4.717.819 bytes**; `FileVersion 0.2.5.0`, `ProductVersion 0.2.5`; 6 chips na grade 3+3 (novo **TIRO RÁPIDO**) e changelog atualizado |
| Autoteste (`BulletsRecomp.exe --selftest`) | **23 de 23 PASS**, exit 0, 0 failed, 0 skipped (`config-roundtrip`, `config-defaults` e `config-legado` com `modFastShoot`/`[mods] fast_shoot`; `launch-plan` com `PS2_FAST_SHOOT` vazio quando desligado e `=1` quando ligado) |
| Interface do launcher | Tela principal capturada: título/pôster **v0.2.5**, 6 chips de mods, *VERSÃO 0.2.5 · BETA* e changelog com a linha do **TIRO RÁPIDO**; `launcher.ini` ganhou `[mods] fast_shoot=off` ao fechar |
| Tradução pt-BR | Igual à 0.2.4 (30 mensagens de save/load + Sim/Não); nenhum texto novo traduzido nesta versão |

### Verificado na 0.2.4 (histórico)

| Item | Resultado |
|---|---|
| Patches do backend e pnach | `scripts\apply-patches.ps1 -Check` confirma os **6 patches já aplicados** no backend do commit `8e7b63b` (o `0001-runtime-system.patch` foi regenerado depois da limpeza dos hooks temporários). `pnach.py apply` com `bullets-pc.pnach` + `bullets-ptbr.pnach` gerou **2513 patches** em `patches.txt` e o `patched\SLES_534.81` (5 palavras do `bullets-pc` + 30 mensagens pt-BR + 2 slots Sim/Não) |
| Runtime e runner sem instrumentação | Removidos os hooks temporários de teste (`PS2_TEST_HUD`/`PS2_TEST_EVENT`/`PS2_TEST_SET`/`testHook` de `system.cpp`; `PS2_TRACE_2D`/`dbgf` das unidades geradas `unit_00B0.cpp`/`unit_00B1.cpp`); runtime e `ps2run.exe` reconstruídos sem erros (só o aviso pré-existente de `recurse`) |
| Launcher 0.2.4 (build) | `scripts\build-launcher.ps1` compilou: `BulletsRecomp.exe` com **4.715.942 bytes**; `FileVersion 0.2.4.0`, `ProductVersion 0.2.4`; versão e changelog atualizados |
| Autoteste (`BulletsRecomp.exe --selftest`) | **23 de 23 PASS**, exit 0, 0 failed, 0 skipped (inclui `config-roundtrip` com `[mods]`, `launch-plan` com os 5 mods → `PS2_*`, `mempatch-pc` com 80 blocos, `pack-xbox`, `musica-vds`, GitHub) |
| Mods 1 e 2 em jogo (runtime limpo) | `PS2_AMMO50=1` no estado `tut31950.state`: log `[mod] frame 31950: pente 14 -> 50 (PS2_AMMO50)`; `PS2_FAST_RELOAD=1` com 70 disparos: log `[mod] frame 32353: recarga acelerada (PS2_FAST_RELOAD)` (sem o mod, não há a linha) |
| Mods 3, 4 e 5 | Com os hooks de teste (antes da limpeza): `PS2_SLOW_GAGE_DRAIN=1` → dreno 40 → 10 (25%); `PS2_LOW_DAMAGE=1` → dano 50 → 5 (10%); `PS2_FAST_GAGE_FILL=1` → recarga do gage 7 → 35/s. No runtime limpo, `PS2_FAST_GAGE_FILL=1` em `fight4_36450.state` continua registrando `[mod] frame 36450: recarga do gage 7 -> 35/s`; o código dos mods 3 e 5 não mudou (só os hooks de teste saíram) |
| Tradução pt-BR e SAVE DATA em jogo | Fluxo de **SAVE** a partir do hub (estado `hub.state`, renderizador PCSX2 GS headless): *"Salvar o jogo?"* + **Sim/Não**; *"Verificando o SAVE DATA (8MB)(PC) no slot 1. Nao remova o SAVE DATA (8MB)(PC) do slot 1."*; *"O SAVE DATA (8MB)(PC) no slot 1 nao esta formatado. Formatar o SAVE DATA (8MB)(PC) no slot 1?"*; criação (*"Criando dados de \"10.000 BULLETS\" no SAVE DATA (8MB)(PC)..."); lista de arquivos; *"Salvar jogo neste arquivo?"*; *"Deseja sobrescrever os dados salvos anteriores?"*; *"Salvando os dados de jogo no SAVE DATA (8MB)(PC). Nao remova o SAVE DATA (8MB)(PC) do slot 1."*; *"Os dados de jogo foram salvos no SAVE DATA (8MB)(PC) no slot 1."*; e o cartão foi gravado (`[mc] card file written`) |
| Tradução pt-BR e SAVE DATA em jogo (LOAD) | Boot completo com cartão salvo: menu **LOAD** → *"Carregar?"* + **Sim/Não** → lista de arquivos → *"Iniciar com este arquivo?"* + **Sim/Não** → *"Jogo carregado."* → mapa/hub com o save carregado; no caminho de cartão sem formato, *"O SAVE DATA (8MB)(PC) no slot 1 nao esta formatado."* com **Cancel** (textura) |
| Interface do launcher | Tela principal capturada (`launcher_mods.png`): título **v0.2.4**, cartão *EXTRAS & PROGRESSO* com os 5 chips de mods (desligados), *VERSÃO 0.2.4 · BETA* e as 4 linhas novas do changelog |

### Verificado na 0.2.3 (histórico)

| Item | Resultado |
|---|---|
| Patches do backend e patch de código | `scripts\apply-patches.ps1 -Check` confirma os **6 patches já aplicados** no backend do commit `8e7b63b`. `scripts\build-game.ps1 -Iso ... -NoExplore` passou `--pnach patches/bullets-pc.pnach`, aplicou as 5 palavras no ELF extraído (`0x369578=0819D717`, `0x36957C=0000A021`, cave `0x675C5C=02602021`, `0x675C60=080DA5EB`, `0x675C64=00000000`) em `backend\games\10000bullets\patched\SLES_534.81`, traduziu 373 unidades, registrou `avx2: off (build universal, sem AVX2)` e terminou com **exit 0** |
| Runtime e runner sem instrumentação | A instrumentação temporária `[gpu] texmap` foi removida de `backend\runtime\src\gs\gpu\gpu.cpp` (`git diff` vazio nesse arquivo) e o runtime/runner foram reconstruídos. `ps2run.exe` gerado com **92.794.368 bytes**; busca binária: **sem** `[gpu] texmap`, `g_dbg_pack_name`, `TEMP DEBUG` ou `[dbg]` |
| Launcher 0.2.3 (build) | `scripts\build-launcher.ps1` compilou com MinGW-w64 g++ 16.2: `BulletsRecomp.exe` com **4.696.842 bytes**; `FileVersion 0.2.3.0`, `ProductVersion 0.2.3`; versão e changelog atualizados no launcher |
| Autoteste (`BulletsRecomp.exe --selftest`) | **23 de 23 PASS**, exit 0, 0 failed, 0 skipped: `pack-xbox` confere os **4 PNGs** próprios sincronizados, a assinatura PNG, a re-sincronização de um PNG adulterado (mesmo tamanho) e a remoção de PNG obsoleto de `saves\texpack`; os demais testes (launch-plan com `--ntsc`/`PS2_NO_LIMIT=1`, config, mempatch PC, música VDS, GitHub) continuam passando |
| Jogo em si (0.2.3, runner final) | Execução headless com o renderizador PCSX2 GS e `patches\bullets-pc.pnach`: escolher o idioma em "Select Language" leva **direto à história** (sem a tela "Current Video Mode"); o pack Xbox carrega `[gpu] texture pack loaded: 4 replacements` e o log não tem nenhuma linha `[gpu] texmap` (debug removido) |
| Fluxo alcançado em jogo (headless, PCSX2 GS) | Título → Select Language → narração/"Chapter 1" → diálogos → **mapa/hub** (abas MOVE / SKILL EDIT / SAVE / LOAD, destinos como "Club Orchidea"); **SKILL EDIT** e **BATTLE PREPARATION** ("Select character."); **SAVE** com "Save game data? Yes/No", checagem do cartão ("Checking memory card (8MB)..."), aviso "There is no '10.000 BULLETS' save data... Create new save data?", criação do save e **tela de arquivos SAVE/SLOT** ("File 1..15 — NO DATA", "Which file do you wish to save game data to?", "Save game data in this file? Yes/No") |
| Botões Xbox em captura | Pack de 4 PNGs carregado em `sv6`/`sv7`/`sv8`. Logs: `sv6` 118.122 lookups, 8.110 hits, 3 decodificados (`fcaf`, `f2f5`, `3b92`); `sv7` 83.750 lookups, 10.454 hits, 3 decodificados (`f2f5`, `fcaf`, `d007`); `sv8` 114.625 lookups, 13.143 hits, 3 decodificados (`f2f5`, `fcaf`, `d007`). Conferido nas capturas: barra do mapa/hub e da lista SAVE com **d-pad Select / A Confirm / Y Return ou Y Exit**; barra de BATTLE PREPARATION com **d-pad Select / A Confirm / B Exit**; ícones verdes/vermelhos/amarelos de Xbox no lugar dos glifos de PlayStation |
| Interface do launcher | Layout 1240×700, barra de título com engrenagem, pôster, cartões e popups validados por captura e driver de UI na 0.2.2 (a 0.2.3 altera versão, textos do changelog e o pack/sincronização); tela principal continua sendo desenhada pelo mesmo código |

### Verificado na 0.2.1 (histórico; música, mempatch e patches do backend continuam os mesmos)

| Item | Resultado |
|---|---|
| Patches do backend (`patches\0001..0005` na época) | `scripts\apply-patches.ps1` aplicava os 5 patches em clone limpo do commit `8e7b63b` e era idempotente; `-Check` confere sem alterar; `setup-backend.ps1` e `build-game.ps1` chamam o script sozinhos |
| Build do port depois do `env.ps1` | o `build-game.ps1` corrigido chamava o Windows PowerShell pelo caminho absoluto e terminou com **exit 0**, gerando `ps2run.exe` e `disc\SLES_534.81` |
| Runner com os patches | no log: `[env] PS2_ variables set: PS2_CD_FAST=1 PS2_MEMPATCH=mempatch_pc.txt PS2_SKILL_POINTS=5000 PS2_TEX_PACK=texpack PS2_TITLE_CLEAN=1 ...`, `[mempatch] 80 lines, 11005 bytes applied`, `[gs] texture pack: 2 replacements in texpack`, janela com título "10.000 Bullets" |
| Mempatch PC | `generatePcMempatch` gera 80 blocos idênticos à referência validada em jogo; o autoteste valida os 80 blocos, endereços, padding e o caso negativo |
| Mod de pontos de habilidade | Com `PS2_SKILL_POINTS=7000` num teste de log: `[skill] frame 6974: +7000 pontos ...` e a memória do jogo passou a ler `0x00002EE0` (12.000 = 5.000 do save + 7.000) no primeiro personagem |
| Música (decodificador 3) | 20 faixas da ISO decodificadas pelo código C++ do launcher: **0,000% de clipping** em todas, RMS 0,117–0,295 e correlação L/R +0,579 a +0,956. Faixa 3 (`track_02.wav`, extraída de `MODULES\FILE.BIN`): 4.388.608 quadros, 91,43 s a 48 kHz, 17.554.476 bytes, RMS 0,179, correlação L/R +0,956, 0,000% de clipping, 98,6% da energia abaixo de 4 kHz. A faixa 3 foi confirmada como "Junk! Junk! Junk!" comparando o onset do stream decodificado com a prévia oficial do álbum (score 0,251 contra 0,114 da segunda colocada) |
| Clicar em **JOGAR** no launcher (E2E 0.2.1, com `saves\` vazio) | O launcher abriu, decodificou a faixa 3, gerou `saves\mempatch_pc.txt`, sincronizou `pack\xbox` → `saves\texpack`; o `ps2run.exe` iniciou, o launcher minimizou, a janela "10.000 Bullets" abriu na tela **Select Language** com o renderizador PCSX2, +5.000 pontos e botões Xbox; fechar a janela do jogo encerrou com código 0, o launcher restaurou, gravou o tempo jogado e a última jogada |
| Interface do launcher 0.2.1 | Telas conferidas por captura (layout 1240×860, painel do herói, popups, alternância de otimizações, combo de pontos, troca de faixa, música, maximizar/restaurar, Detectar, hover e link do GitHub) |

### O que ainda NÃO foi verificado (e pendências conhecidas da 0.5.0)

- **Mods MUNIÇÃO 500/80 e HUD de 3 dígitos**: validados em capturas com o estado `combat1.state` (Crow, pente 14) tendo a capacidade do gerenciador forçada em 60 ou 10 por um patch de teste temporário (`1 00AD24E0 4 3C`/`A`, a mesma palavra `+0x570` que o mod altera). O caminho real do Crow (14 → 50, sem forçar nada) foi testado. **Falta** abrir um save real de Alice (pente 10) ou de Volis/Black Alis (pente 60) e conferir 80/500 em jogo, incluindo tiro/recarga reais e a transição do HUD de 3 para 2 dígitos ao gastar munição abaixo de 100.
- **SAVE/LOAD rápido**: implementado e compilado (`card_io.hpp`, `sio2.cpp`, `window.cpp`), mas **não medido em janela real** nesta rodada (tempo de gravação/carregamento e comportamento do áudio após o trecho acelerado).
- **Mensagem de save #27** ("Carregando os dados de jogo. / Nao desligue nem feche o jogo.") foi reescrita no `bullets-ptbr.pnach`, mas ainda **não tem captura de tela** confirmando o texto PC-nativo.
- **Mod JUDAS 1 TIRO (cancelado a pedido do autor)**: a primeira luta contra o Judas/Crow morrer com um tiro foi pedida, mas **não entrou na 0.3.0**. Nos testes não foi possível chegar à luta contra o Judas (a exploração chega ao hub, à missão "Bucho's Underground Shooting Range" e ao tutorial de tiro) nem localizar com segurança o HP dos inimigos no runtime para um mod validável; o chip foi retirado do launcher em vez de entregar um botão sem efeito. Na 0.4.0 o pedido foi **cancelado pelo autor**: não é mais pendência nem entra nos planos.
- **Tradução pt-BR — o que falta**: os **846 diálogos** (`bullets-ptbr-disc.bin`), as **30 mensagens de save/load** (`bullets-ptbr.pnach`) e as **22 texturas** de `pack\ptbr` cobrem diálogos, tutoriais, HUD, hub/mapa, menus, destinos e avisos. **Continuam em inglês/originais**: créditos e textos pré-renderizados dentro dos vídeos FMV (`MOVIE\*.PSS`, que não são editados), legendas de cenas fora do bloco de diálogos (ex.: holograma *"You ready, Crow?"*), a arte original da tela de título (© Taito Corp. 2005) e as barras de prompt/janelas de "Cancel" quando o chip **Botões Xbox** está desligado. **Ainda sem captura em tela** (presentes no pack e carregadas pelo renderizador): banner do radar (`a708d904`), contador "ABATES" (`ecd7bec9`), "Carregando..." (`51420f40`), "-NOVO-" (`6a9301f5`), créditos (`76b0f850`), "JAPÃO" (`4ffe3d97`) e as molduras "Cancelar" (`d00740ff`/`f2f58ac5`). Além disso, `--load-state` restaura a RAM já com textos carregados antes do patch — por isso capturas a partir de estados salvos sem o patch podem mostrar falas antigas em inglês; em jogo normal os textos são lidos do disco já traduzidos.
- **HD REMASTER parcial**: é um preset de renderização (escala 4x, `sharp`, `sharpest` 2D, sem desentrelaçamento). **Não** há pack HD próprio de texturas/menus/HUD, nem regravação/upscale dos vídeos FMV (`MOVIE\*.PSS`), que continuam na resolução original; a nitidez do resultado em jogo com o preset ligado não foi medida por captura nesta rodada (só o autoteste e o plano de execução). O pack Xbox atual tem 4 PNGs em resolução nativa.
- **Mod MIRA FIXA**: validado pelos valores de memória do gerenciador (marcador +0x138 em 1.0 e janela de Critical Shot +0x320 = 1 durante todo o período com alvo travado, contra a queda natural para 0,477 sem o mod) e pelo log `[mod]`; não foi jogado manualmente com teclado/controle nem testado em todos os personagens individualmente (o bloco de mira é o mesmo gerenciador compartilhado).
- **Rótulo "(8MB)"**: as 26 ocorrências foram removidas do `bullets-ptbr.pnach` e as telas de SAVE conferidas em captura; outras telas/idiomas que mencionem "(8MB)" fora das 30 mensagens não foram varridos.
- **Gameplay além do tutorial de tiro**: o fluxo chega ao título, hub, diálogos, seleção de destino, missão "Bucho's Underground Shooting Range", cutscene de abertura, "Skip Tutorial?" e tutorial de tiro (R1/R2, marcador, Critical Shot, tiro); missões seguintes, luta contra o Judas, chefes e final não foram alcançados nem verificados nesta rodada. Os mods 3 (STAMINA LONGA) e 5 (MENOS DANO) continuam validados só por hooks temporários (antes removidos), sem evento natural de dreno/dano em combate.
- **Mod TIRO RÁPIDO em jogo com inimigos reais e pelo launcher**: verificado em execuções headless com 19 estados salvos e `--press` (acima), não com o jogo aberto pelo botão **JOGAR** nem com o teclado/controle em mãos.
- **Mods 3 (STAMINA LONGA) e 5 (MENOS DANO)**: validados com hooks temporários de teste que simulavam um dreno de Gun Gage e um dano de HP (já removidos do runtime); nos testes headless não foi obtido um evento **natural** de dreno de gage ou de perda de HP em combate para reconfirmar sem os hooks (o código dos mods não mudou). Os mods 1 (MUNIÇÃO 50), 2 (RECARGA RÁPIDA) e 4 (ENCHA RÁPIDO) foram reconfirmados no runtime limpo pelos logs `[mod]`.
- **Botões Xbox em todas as telas do jogo**: **parcial** — o pack cobre 4 texturas (barras de prompt 1024×32 e 1024×64 e duas molduras 512×128 com "Cancelar"). As barras foram conferidas em captura no mapa/hub (`xb_hub`, com "Escolha / Confirmar / Voltar"); as molduras com "Cancelar" foram carregadas pelo renderizador (`26 replacements` com os dois packs), mas ainda não apareceu uma captura com a janela de cancelar na tela. Outras telas (título, pausa, opções, HUD) podem manter glifos de PlayStation. Com o chip desligado, as barras e molduras originais (em inglês) voltam.
- **Gravação/recarga de save pelo launcher**: o fluxo completo (formatar, criar, salvar, sobrescrever e carregar) foi verificado em execuções headless com o cartão virtual na pasta de teste e `--patches games\10000bullets\patches.txt`; não foi refeito clicando em **JOGAR** no launcher nem com o `saves\memcard.ps2` real. Mensagens de erro/raras (falha de verificação, espaço insuficiente, corrupção, falha ao salvar/carregar) foram conferidas no ELF e nos patches, mas não provocadas em jogo.
- **Gameplay de ação** (andar atirando, inimigos, missões, HUD de jogo) e o avanço além do hub/BATTLE PREPARATION continuam não verificados; a exploração completa da 0.1.0 foi feita no renderizador clássico.
- **Opções de ritmo (NTSC 60 Hz e FPS sem limite)**: verificadas no launcher (configuração e argumentos/ambiente do plano de execução), mas ainda não em jogo; em NTSC o jogo roda ~20% mais rápido e com FPS sem limite o som fica fora de passo.
- **Outras combinações**: widescreen, tela cheia, run-ahead, velocidade do EE, idiomas forçados, renderizador clássico na 0.2.x, sessões longas, outras GPUs/Windows e controles (os testes enviaram teclado).
- **Ver o saldo de pontos de habilidade na tela de habilidade** (o crédito foi conferido na memória do jogo em teste de log).
- **Atualização disponível**: o botão **BAIXAR vX** abrindo a página do release só será exercitado quando existir uma release mais nova que a instalada.
- **Música**: só a faixa 3 foi identificada ("Junk! Junk! Junk!"); as outras 19 não têm nome.
- **Setup completo numa instalação limpa** (download do zero do backend + toolchain) não foi refeito nesta rodada; o log do usuário mostrou o setup concluindo na 0.2.1, e o `build-game.ps1` + `apply-patches.ps1` foram testados de novo na 0.2.4 com o backend já presente.

---

## Como funciona

1. O **launcher** valida a ISO escolhida (ISO 9660, `CD001` no setor 16, `SYSTEM.CNF`, `BOOT2`, serial **SLES-53481**, `VMODE = PAL`, volume e tamanho).
2. **Preparar port** chama `scripts\build-game.ps1`, que:
   - aplica/revalida os patches do projeto no backend (`scripts\apply-patches.ps1`);
   - garante o FFmpeg LGPL shared em `backend\third_party\ffmpeg` (`scripts\setup-ffmpeg.ps1`, baixa uma vez se faltar);
   - roda o pipeline `scripts/port.sh` do backend: extrai o executável PS2 (`SLES_534.81`), aplica os `patches\*.pnach` no ELF extraído (`backend\games\10000bullets\patched\SLES_534.81`, gerado a partir do disco sem alterar a ISO), traduz o código MIPS de 373 unidades para C++ (`backend\generated\10000bullets`), faz a exploração headless (`--frames 3600 --rounds 8`) e compila o runner `backend\build\native-10000bullets\ps2run.exe`;
   - na primeira vez baixa o backend (clone raso de ~24 MB) e o toolchain portátil (~975 MB);
   - usa o **caminho absoluto** do Windows PowerShell para chamar `setup-backend.ps1`/`apply-patches.ps1` (o `env.ps1` do backend limpa o PATH e tira `powershell.exe` do caminho; na 0.2.0 isso fazia o build parar com `O termo 'powershell.exe' não é reconhecido`, corrigido na 0.2.1).
3. **Jogar** prepara o `saves\keys.ini` (bloco gerenciado), gera o mempatch PC a partir do ELF, mescla os packs de textura (`pack\ptbr` sempre + `pack\xbox` com o chip Botões Xbox) em `saves\texpack` e executa o `ps2run.exe` com o ELF original (`disc\SLES_534.81`), a sua ISO (`--disc`), `--game-dir`, `--quick-dir saves`, `--memcard saves\memcard.ps2`, `--patches games\10000bullets\patches.txt` (patches `.pnach` gerados pelo build), `--window`/`--fullscreen` e as opções escolhidas: `--run-ahead N`, `--ntsc` (taxa NTSC 60 Hz) e, só no processo filho, `PS2_CD_FAST`, `PS2_MEMPATCH`, `PS2_TITLE_CLEAN`, `PS2_SKILL_POINTS`, `PS2_TEX_PACK` (pack pt-BR/Xbox), `PS2_DISC_PATCH` (patch pt-BR dos diálogos), `PS2_VOICE_PACK` (gravações de dubladores em `pack\vozes`, quando há WAVs; prioridade fala a fala), `PS2_TTS_PACK` (pack de dublagem TTS local em `pack\tts`, quando há WAVs; reserva para as falas sem gravação), `PS2_PRESENT_MODE`, `PS2_EE_SPEED`, `PS2_NO_LIMIT` (FPS sem limite), `PS2_VU_CXX`, `PS2_WINDOW_TITLE`, `PS2_HD_REMASTER` (preset HD) e os mods `PS2_AMMO50`, `PS2_AMMO500`, `PS2_FAST_RELOAD`, `PS2_SLOW_GAGE_DRAIN`, `PS2_FAST_GAGE_FILL`, `PS2_LOW_DAMAGE`, `PS2_FAST_SHOOT` e `PS2_FIXED_AIM` (só quando ligados). Enquanto o jogo roda, o launcher fica minimizado e a música para; ao fechar o jogo, ele volta, grava o tempo jogado e religa a música.
4. Em modo janela, o runtime usa **tradução ao vivo** (`ee-live`, `vu1-live`, `iop-live` em `backend\games\10000bullets\`): código que o build não conhece é traduzido em segundo plano com o `clang++` do toolchain portátil. É isso que permite passar do ponto onde a exploração headless para (veja [Limitações conhecidas](#limitações-conhecidas)).

O build inteiro é feito com o toolchain portátil que o próprio backend baixa (llvm-mingw/clang 23.1.1, CMake 4.4.4, Ninja 1.13.2, Python 3.13.16, MinGit e BusyBox) — não é preciso instalar Visual Studio, CMake, Python etc.

### Patches do backend (`patches/`)

| Patch | O que faz | Variável/uso |
|---|---|---|
| `0001-runtime-system.patch` | `runtime/src/system.cpp`: `PS2_MEMPATCH` (aplica bytes no programa carregado, um patch por linha), `PS2_SKILL_POINTS` (+N pontos aos 5 personagens, uma vez por execução) e os **8 mods** de jogo (`PS2_AMMO50`, `PS2_AMMO500`, `PS2_FAST_RELOAD`, `PS2_SLOW_GAGE_DRAIN`, `PS2_FAST_GAGE_FILL`, `PS2_LOW_DAMAGE`, `PS2_FAST_SHOOT`, `PS2_FIXED_AIM`); `runtime/src/disc.cpp`: `PS2_DISC_PATCH` (aplica um patch `BRDPATCH` de bytes na leitura do disco); `runtime/include/ps2/card_io.hpp` + `runtime/src/iop/sio2.cpp`: marcação de atividade do memory card para o **SAVE/LOAD rápido** | Modo PC, pontos, mods, tradução pt-BR dos diálogos e save/load rápido |
| `0002-cd-fast.patch` | Leituras de CD/DVD respondem na hora, sem as esperas de 400 µs + 250 µs por setor | `PS2_CD_FAST=1` |
| `0003-title-clean.patch` | Título da janela apenas com o nome do jogo, sem linha de velocidade/avisos | `PS2_TITLE_CLEAN=1` |
| `0004-tex-dump.patch` | `PS2_TEX_DUMP` também no renderizador PCSX2 (dump de texturas no formato de pack) | diagnóstico/desenvolvimento |
| `0005-tex-pack.patch` | `PS2_TEX_PACK`: substituição de texturas no PCSX2 GS (PNG próprio sem libpng) | Packs de textura (pt-BR/Xbox) |
| `0006-no-avx2.patch` | Remove a detecção automática de AVX2 de `backend\scripts\cxx.sh` (sem `-mavx2` e sem `PS2_AVX2=1`; mantém `-ffp-contract=off`); build x86-64 universal | Toda a build (sem AVX2) |
| `0007-runtime-fixes.patch` | `runtime/src/system.cpp`: `g_pad_latched` no **TIRO RÁPIDO** (vale para pad normal, replay e gravação); **ENCHA RÁPIDO** reconhece estado salvo com o mod já aplicado (`35`/`150`/s) e registra o `[mod]`; `kStateVersion = 15` (estados 4–14 continuam carregando) | Mods TIRO RÁPIDO/ENCHA RÁPIDO e estados salvos |
| `0008-ipu-pcsx2.patch` | `runtime/src/ipu/ipu.cpp` e `tables.hpp` portados do PCSX2 (VLC/DCT/IDCT, CSC, PACK, FIFOs de 8 QWC/BP/FP, temporização e estado), `runtime/src/memory.cpp` (leitura de 64 bits do IPU em uma operação), avisos em `NOTICE.txt`/`runtime/src/ipu/NOTICE` e hashes de referência de `tests/ipu_random.cpp` atualizados | Correção do congelamento nos créditos e do ritmo dos filmes `.PSS` |
| `0009-ee-cycle-model.patch` | Modelo de custo de ciclos do EE (`cycle_cost` em `recomp/r5900.hpp`, `recomp/codegen.cpp`, `runtime/src/interp.cpp`, `runtime/src/ee_tier1.{hpp,cpp}`) para o loop de espera do jogo bater ~525 linhas por imagem | Ritmo do EE/filmes; todas as 373 unidades recompiladas |
| `0010-pad-hid-hang.patch` | `host/window.cpp`: testa as interfaces HID presentes com timeout antes do `SDL_Init`; se alguma não responde, sobe com HIDAPI/DirectInput/RawInput desligados só naquela execução (`PS2_PAD_SAFE=1` força, `PS2_PAD_SAFE=0` pula) | Correção do travamento em "Jogo em execução" com controle/dispositivo HID pendurado |
| `0011-film-player.patch` | `runtime/include/ps2/film.hpp`, `runtime/src/film.cpp`, `runtime/src/film_subs.cpp/.hpp` (player nativo de `.PSS` + legendas pt-BR), gateway HLE em `runtime/src/kernel.cpp`, mistura de áudio em `runtime/src/iop/spu2.cpp`, tamanho da janela em `runtime/src/gs/gs.{cpp,hpp}`, overlay/prioridade do menu em `host/window.cpp`, FFmpeg no `CMakeLists.txt` e `.gitignore` | Fase 1: filmes `.PSS` pelo FFmpeg LGPL e legendas pt-BR |
| `0012-film-audio-deinterleave.patch` | `runtime/src/film.cpp`: o PCM `SSbd` dos filmes é remontado em blocos de 512 bytes por canal (L/R alternados; `canais` e `bloco` vêm do `SShd`) e emitido como quadros estéreo entrelaçados | Correção do áudio dos filmes `.PSS` (0.8.1) |
| `0013-film-tts-dub.patch` | `runtime/src/film.cpp`: dublagem pt-BR dos filmes (`PS2_TTS_PACK`): `load_tts_wav` (WAV PCM 16 bits mono/estéreo, 8–96 kHz, reamostrado para 48 kHz), `load_tts_pack` (WAVs de `<pack>\<bloco>\<i>.wav` pelo bloco de legenda do filme), mistura das falas em `audio_mix` (em `start_frame/30 − 0,05 s`, nos dois canais) e atenuação do áudio original para 26/256 (−19,9 dB) na janela de cada fala (começa 0,6 s antes, termina em `end_frame/30 + 0,30 s` ou no fim do WAV, junta falas com pausa ≤ 3,5 s) | Dublagem pt-BR dos filmes (0.8.4) |
| `0014-film-voice-dub.patch` | `runtime/src/film.cpp`: `load_tts_pack` lê `PS2_VOICE_PACK` (gravações) e `PS2_TTS_PACK` (TTS) e escolhe por fala (gravação válida > TTS > sem dublagem); WAV de voz inválido loga `dub: WAV de voz invalido` e cai para o TTS; log `dub: bloco N, K fala(s) (vozes=..., tts=...)`; `tts_playing` vira lista de falas ativas e a mistura em `audio_mix` é aditiva (sobreposição de falas não corta a anterior) | Dublagem com gravações de dubladores reais, prioridade sobre o TTS (0.8.5) |

Além dos patches do backend, os arquivos `patches\*.pnach` são patches de **dados/código do jogo** no formato `.pnach` (PCSX2) aplicados ao ELF extraído antes da tradução:

| Patch | O que faz | Como é aplicado |
|---|---|---|
| `bullets-pc.pnach` | **Pula "Select Language" e "Current Video Mode"** (`0x3693D0`/`0x3693D4` viram `jr ra` / `addu v0,zero,zero`, retorno 0 = concluído; o idioma fica no padrão do ELF, inglês id 0) e **desenha o HUD de munição em 3 dígitos** (**108 linhas**: 11 palavras em `0x675C10..0x675C38` substituem a cópia otimizada que ocupava a cava por uma cópia byte a byte equivalente; cava `0x675C5C..0x675DCF`; stubs em `0x151FBC`/`0x1524C0`, sub-rotina `UPDATE` em `0x675CF8`, tabela de 3 descritores em `0x675D90`, laços de 2→3 dígitos; ≥ 100 usa 3 dígitos, < 100 mantém o layout original de 2 dígitos) | `scripts\build-game.ps1` passa cada `patches\*.pnach` ao `port.sh` via `--pnach`; o `port.sh` aplica no ELF antes de traduzir (o ELF do disco e a ISO não são alterados) e gera `patches.txt`; o runner reaplica via `--patches` (**3.096 patches** no total, incluindo os do `bullets-ptbr.pnach` e do `bullets-film.pnach`) |
| `bullets-ptbr.pnach` | Traduz para pt-BR as **30 mensagens de save/load** do ELF (`0x68EA00..0x68F410`, VA `0x78DA00..0x78E410`; cada bloco é reescrito no mesmo tamanho, com terminador `FF FF` e preenchimento `0x00`), troca "MEMORY CARD" → "SAVE DATA"/"SAVE DATA (PC)" (as 26 ocorrências de **"(8MB)"** foram removidas; 7 blocos foram reescritos para o texto PC-nativo "SAVE DATA (PC)", sem "(8MB)") e os botões **Yes/No → Sim/Não** (tabela de 32 bits em `0x791C08`/`0x791C18`). Sem acentos; 30 mensagens + 2 slots | Mesmo caminho do `bullets-pc.pnach` (o `pnach.py apply` expandiu os blocos `bytes` em patches de 1 byte: 2510 linhas) |
| `bullets-ptbr-disc.bin` | Tradução pt-BR dos **diálogos**: formato `BRDPATCH` (`"BRDPATCH"` + uint32 contagem + `{uint64 offset absoluto no disco, uint32 tamanho, bytes}`), **199 entradas, 121.284 bytes**, sha1 `b4637d8aa6e8` (remontado por regiões de script do bloco inglês do `FILE.BIN`, em `ISO+0xBCE8800..0xBD52800`; 846 mensagens; round-trip sem divergências). Aplicado em tempo real por `disc::read` quando `PS2_DISC_PATCH` aponta para o arquivo (a ISO não é alterada) | `scripts\build-game.ps1` copia o arquivo para `backend\games\<name>\bullets-ptbr-disc.bin`; o launcher exporta `PS2_DISC_PATCH` |
| `bullets-film.pnach` | **Player nativo de filmes `.PSS`**: 4 stubs MIPS de 4 palavras (`li v1,N; syscall; jr ra; nop`, 16 palavras no total) em `0x2DE548` (open → `0x100`), `0x2DEB48` (step → `0x101`), `0x2DE938` (close → `0x102`) e `0x2DC380` (OSD/legendas → `0x104`, no-op) | Mesmo caminho dos outros `.pnach`: `build-game.ps1` passa por `--pnach` ao `port.sh` e o runner aplica via `--patches` |

O backend é clonado no commit fixado e os patches são aplicados por cima; o repositório não redistribui o backend nem o código recompilado.

---

## Estrutura do projeto

```text
BulletsRecomp/
├── BulletsRecomp.exe          launcher nativo (gerado pelo build; não vai para o Git)
├── launcher.ini               configurações do launcher (gerado; caminho da ISO desta máquina)
├── launcher/
│   ├── core.hpp / core.cpp    INI, ISO, keys.ini, mempatch PC, packs de textura (pt-BR/Xbox), música VDS, GitHub, plano de execução, ProcessRunner
│   ├── main.cpp               interface Win32/GDI+ 1240×700 (barra de título com engrenagem, pôster, cartões, popups, música)
│   ├── selftest.cpp           autoteste (--selftest)
│   ├── resources.rc           ícone, manifesto, VERSIONINFO e a arte do herói (RCDATA)
│   ├── app.manifest           DPI / Windows 10-11
│   ├── app.ico                ícone (gerado por scripts\make-icon.ps1)
│   └── art/
│       ├── hero_source.jpg    arte fornecida pelo autor (293×633)
│       └── hero.png           pôster composto 768×1016 (gerado por scripts\make-hero.ps1)
├── pack/ptbr/                 72 PNGs próprios da tradução pt-BR das texturas (banners, HUD, menus, mapa, avisos, título, opções, controles, save/load, preparo, pausa, resultado, prompts e os 4 cards de destino HD 1024×1024)
├── pack/xbox/                 4 PNGs próprios dos botões Xbox em pt-BR (barras de prompt e molduras "Cancelar")
├── pack/tts/                  (local, fora do Git e do zip) dublagem pt-BR dos filmes: <bloco>/<índice>.wav (41 pastas, 324 WAVs PCM 48 kHz mono) + tts.json, gerados por scripts\tts\make_tts_pack.py
├── pack/vozes/                (local, fora do Git e do zip) gravações de dubladores já importadas: <bloco>/<índice>.wav (PCM 16 bits mono 48 kHz) + vozes.json, gerados por scripts\dub\importar_gravacoes.py; têm prioridade sobre pack\tts
├── gravacoes/                 (local, fora do Git e do zip) WAVs crus dos dubladores (B01_F01.wav ...) + ROTEIRO.html/ROTEIRO.csv/ESTUDIO.html gerados pelo importador
├── patches/                   14 patches do backend ps2nr (GPL-3.0) + bullets-pc.pnach, bullets-ptbr.pnach, bullets-film.pnach e bullets-ptbr-disc.bin (dados/código do jogo e tradução pt-BR)
├── scripts/
│   ├── setup-backend.ps1      baixa o backend (commit fixado) + toolchain portátil + aplica patches + compila ferramentas
│   ├── apply-patches.ps1      aplica os patches em patches\ de forma idempotente
│   ├── build-game.ps1         gera e compila o runner nativo a partir da ISO
│   ├── setup-ffmpeg.ps1       baixa o FFmpeg LGPL shared (player nativo de filmes) para backend\third_party\ffmpeg
│   ├── run-port.sh            wrapper bash que joga toda a saída do port.sh num log
│   ├── build-launcher.ps1     compila o BulletsRecomp.exe com MinGW-w64
│   ├── make-hero.ps1          compõe launcher\art\hero.png a partir de hero_source.jpg
│   ├── make-ptbr-pack.py      gera os PNGs de pack\ptbr (banners, HUD, ícones, menus, destinos; compõe os 4 cards HD a partir de scripts\art\cards)
│   ├── art/                   arte HD própria dos cards de destino: paint_art.py (Mansão), paint_more.py (Clube, Club Orchidea, Estande) e cards\*.png 864×532
│   ├── tts/                   dublagem pt-BR dos filmes: make_tts_pack.py (gerador TTS local), make-tts-pack.ps1 (atalho), sapi_synth.ps1 (voz SAPI) e falas_ptbr.json (41 blocos, 324 falas)
│   ├── dub/                   dublagem com vozes reais: importar_gravacoes.py (importador + roteiro HTML/CSV + estúdio + status), estudio.html (template do estúdio) e importar-gravacoes.ps1 (atalho; converte gravacoes\B01_F01.wav para pack\vozes e gera roteiro/estúdio)
│   ├── make-xbox-pack.ps1     gera os PNGs de pack\xbox
│   ├── make-icon.ps1          gera launcher\app.ico
│   ├── build.ps1              build completo (backend + jogo + launcher)
│   └── run.ps1                abre o launcher (compila antes se o .exe não existir)
├── backend/                   clone raso de exoteric33/ps2-native-recomp + patches + toolchain + build (fora do Git)
│   ├── games/10000bullets/    ELF extraído, VU, logs de exploração e caches *-live
│   ├── generated/10000bullets/ C++ gerado a partir do ELF (~93 MB, fora do Git)
│   ├── third_party/ffmpeg/    FFmpeg LGPL shared (4 DLLs + headers/libs; baixado pelo setup-ffmpeg.ps1, fora do Git)
│   └── build/native-10000bullets/ps2run.exe  runner nativo (fora do Git)
├── saves/                     dados de execução (fora do Git)
│   ├── keys.ini               opções de imagem/som + teclas (o launcher grava; o F1 no jogo também)
│   ├── mempatch_pc.txt        mempatch do modo PC gerado a partir do ELF
│   ├── texpack/               packs de textura sincronizados para o jogo (pack\ptbr sempre + pack\xbox com o chip ligado)
│   ├── music/                 index.txt, decoder.txt (versão do decodificador) + track_XX.wav decodificados da sua ISO
│   ├── logs/                  launcher-*.log, build-*.log, ps2run_*.log
│   ├── states/                gravação de inputs e estados rápidos
│   └── memcard.ps2            memory card virtual (criado quando o jogo grava nele)
├── .gitignore
└── README.md
```

Tudo o que é derivado do jogo (`backend/`, `BulletsRecomp.exe`, `saves/`, logs, `launcher.ini`) fica fora do controle de versão; o pack de dublagem TTS local (`pack/tts/`, ~82 MB), as gravações de dubladores (`pack/vozes/`), os WAVs crus e o roteiro (`gravacoes/`) também.

---

## Requisitos

- **Windows 10/11 x64** em qualquer processador x86-64 (o build é universal, sem exigir AVX2; Direct3D 12; o backend também aceita Vulkan/OpenGL via `PS2_GPU_BACKEND`).
- **ISO PAL de 10.000 Bullets** (serial `SLES-53481`) que você possua. A ISO usada nos testes: 1.452.408.832 bytes, volume `PS2`, `SYSTEM.CNF` com `BOOT2 = cdrom0:\SLES_534.81;1`, `VER = 1.01`, `VMODE = PAL`.
- **Git para Windows** no PATH (usado na primeira vez para baixar o backend; o `bash` do toolchain portátil vem depois junto com o backend).
- **MinGW-w64 (g++ 13+ e windres)** apenas se for recompilar o launcher. O release traz o `BulletsRecomp.exe` pronto; o `scripts\build-launcher.ps1` procura o g++ em `C:\mingw64\mingw64\bin`, `C:\msys64\mingw64\bin`, `C:\mingw64\bin`, `C:\msys64\ucrt64\bin` ou no PATH. O launcher usa GDI+ e WinHTTP (bibliotecas padrão do Windows).
- **Espaço em disco**: ~1 GB do toolchain portátil + ~0,9 GB de backend/build + ~105 MB do FFmpeg LGPL (cerca de 2,1 GB no total).
- Internet na primeira preparação (download do backend, do toolchain portátil ~975 MB e do FFmpeg LGPL shared ~105 MB) e para a verificação de atualizações. O FFmpeg fica em `backend\third_party\ffmpeg` e pode ser baixado à parte com `scripts\setup-ffmpeg.ps1` (ou copiando um prefixo com `bin\`, `lib\` e `include\`; `FFMPEG_URL` aponta para outro zip).

---

## Instalação e build

### Opção A — pelo launcher (recomendado)

1. Baixe o release (ou clone o repositório) e mantenha a pasta do projeto com `BulletsRecomp.exe`, `scripts\`, `pack\`, `patches\` e `launcher\`.
2. Abra o **`BulletsRecomp.exe`**.
3. Na coluna esquerda (ao lado do pôster), clique em **Escolher ISO…** e selecione sua ISO PAL (`SLES-53481`), ou em **Detectar**: ele procura em discos locais (C:–N:) nas pastas `JOGOS PS2`, `PS2`, `ISOs`, `Games`, `Jogos` e na raiz por um `.iso` de mais de 400 MB com "bullet", "10.000" ou "10000" no nome e que passe na validação.
4. Abra a **engrenagem** (canto superior direito da barra de título) e clique em **Preparar port (compilar da ISO)**. Na primeira vez o launcher chama `scripts\build-game.ps1`, que baixa o backend e o toolchain (~1 GB), aplica os patches e compila o runner. O progresso aparece no status/atividade recente e em `saves\logs\build-*.log`.
5. Quando o status mostrar **Pronto para jogar**, clique no botão largo **▶ JOGAR / INICIAR 10.000 BULLETS**.

### Opção B — pela linha de comando

```powershell
# build completo (backend + patches + jogo + launcher); na primeira vez baixa backend e toolchain
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build.ps1 -Iso "D:\ISOs\10.000 BULLETS.iso"

# abrir o launcher depois
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\run.ps1

# só o jogo
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build-game.ps1 -Iso "D:\ISOs\10.000 BULLETS.iso"

# só o launcher
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\build-launcher.ps1

# regenerar a arte do herói e os packs de textura (opcional; o pack pt-BR usa Python 3 + Pillow)
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\make-hero.ps1
python scripts\make-ptbr-pack.py
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\make-xbox-pack.ps1
```

Parâmetros úteis:

| Script | Parâmetros |
|---|---|
| `scripts\build.ps1` | `-Iso <iso>`, `-Name <nome>` (padrão `10000bullets`), `-Setup` (força reconfigurar backend), `-RebuildGame`, `-RebuildLauncher`, `-SkipGame`, `-SkipLauncher`, `-NoExplore`, `-Widescreen`, `-Frames <N>` (padrão 3600), `-Rounds <N>` (padrão 8) |
| `scripts\build-game.ps1` | `-Iso <iso>` (obrigatório), `-Name`, `-Frames`, `-Rounds`, `-NoExplore`, `-Widescreen`, `-LogFile <arquivo>` |
| `scripts\setup-ffmpeg.ps1` | `-Force` (baixa de novo); `FFMPEG_URL` opcional para outro zip com layout `bin/`, `lib/`, `include/` |
| `scripts\setup-backend.ps1` | `-Repo`, `-Commit`; baixa o commit fixado do backend e o toolchain, aplica os patches e compila as ferramentas |
| `scripts\apply-patches.ps1` | `-Backend <pasta>` (padrão `backend`), `-Check` (só confere, não altera) |
| `scripts\build-launcher.ps1` | `-Compiler <g++.exe>`, `-Windres <windres.exe>`, `-Output <arquivo>` |
| `scripts\make-hero.ps1` | `-Source <jpg>`, `-Out <png>` |
| `scripts\make-ptbr-pack.py` | `-OutDir <pasta>` (padrão `pack\ptbr`), `-Preview <pasta>`; requer Python 3 com Pillow |
| `scripts\make-xbox-pack.ps1` | `-OutDir <pasta>` (padrão `pack\xbox`), `-Preview <arquivo>` |
| `scripts\tts\make-tts-pack.ps1` | `-Voice <voz>` (padrão `Microsoft Daniel` via OneCore/WinRT; ex.: `"Microsoft Maria"`), `-Engine auto\|winrt\|sapi`, `-Only "1,2"` (blocos), `-Force` (regenera), `-Out <pasta>`, `-ListVoices`; requer Python 3 (com os pacotes `winrt-*` para OneCore; sem eles cai para o SAPI `Microsoft Maria Desktop`) |
| `scripts\dub\importar-gravacoes.ps1` | `-In <pasta>` (padrão `gravacoes`), `-Out <pasta>` (padrão `pack\vozes`), `-Only "1,2"` (blocos), `-Force` (substitui fala já importada), `-Fit` (acelera sem mudar o tom, WSOLA, até 98% do alvo), `-MaxFit 1.30`, `-Status` (cobertura), `-Roteiro` / `-RoteiroHtml <arquivo>` (roteiro HTML), `-Csv` / `-CsvArquivo <arquivo>` (roteiro CSV), `-Estudio` / `-EstudioHtml <arquivo>` (estúdio de gravação em HTML, padrão `gravacoes\ESTUDIO.html`); requer Python 3 com numpy (o mesmo da geração TTS). Equivalente direto: `python scripts\dub\importar_gravacoes.py [--in ...] [--out ...] [--fit] [--status] [--roteiro [html]] [--csv [csv]] [--estudio [html]]` |
| `scripts\run.ps1` | `-Wait` (espera o launcher fechar) |

Sem `-Iso`, o `build.ps1` usa o caminho salvo em `launcher.ini`. O `build-game.ps1` também roda o `setup-backend.ps1` sozinho se o backend/toolchain ainda não existirem, e sempre reaplica os patches (idempotente) num backend já existente. Nesta máquina, o build completo a partir de uma pasta limpa levou cerca de 8 minutos, já incluindo o download do toolchain (~975 MB).

O backend fica em `backend/` e é ignorado pelo Git. Para atualizar futuramente, troque o commit em `scripts\setup-backend.ps1` (`-Commit`) e rode com `-Setup`; se algum patch deixar de aplicar, o `apply-patches.ps1` avisa e interrompe o setup.

---

## Usando o launcher

O `BulletsRecomp.exe` é um executável Win32 nativo (Unicode, GDI+, sem dependências de runtime) com uma janela só de **1240×700 lógicos**, redimensionável e escalada pela área útil; **F11** ou o botão da barra de título maximiza/restaura, e a janela é arrastada pela barra de título própria.

- **Barra de título** — "10.000 BULLETS · PC RECOMPILATION · LAUNCHER v0.8.0", botões minimizar / maximizar / fechar e a **engrenagem**, que abre o menu com **Preparar port (compilar da ISO)**, **Cancelar compilação**, **Abrir logs**, **Abrir pasta de saves** e **Abrir no GitHub**.
- **Coluna esquerda** — pôster do herói com o selo "PC RECOMPILATION v0.8.0"; situação da ISO (`ISO válida · SLES-53481 · tamanho` ou o erro), **Current ISO:** com o nome do arquivo e os botões **Escolher ISO…** e **Detectar**; estatísticas **TEMPO DE JOGO**, **SAVES**, **FPS ALVO** (`50 FPS`, `60 FPS` ou `SEM LIMITE`), **VULKAN / D3D12** e **STATUS** (`Pronto para jogar`, `Port não compilado — use a engrenagem`, `Compilando o port…`, `Jogo em execução`, `Aguardando ISO`, `ISO inválida`); a linha de atividade recente (última linha do log/status); e o botão largo **▶ JOGAR / INICIAR 10.000 BULLETS**, que vira **ENCERRAR JOGO / FECHAR O JOGO EM EXECUÇÃO** durante o jogo e **COMPILANDO…** durante o build.
- **Cartão OTIMIZAÇÕES & FLUIDEZ** (marcado *APLICADO AO JOGO*) — chaves *Carregamento rápido*, *Modo PC*, *Botões Xbox* e **FPS sem limite**; combos **TAXA DE VÍDEO (60 Hz NATIVO)** (`PAL 50 Hz (original)` / `NTSC 60 Hz nativo (59,94 Hz, +20%)`), **RENDERIZADOR**, **ESCALA INTERNA**, **VELOCIDADE DO PROCESSADOR (EE)** (100–400%), **QUALIDADE DA IMAGEM**, **NITIDEZ DOS GRÁFICOS 2D**, **APRESENTAÇÃO (V-SYNC)**, **DESENTRELAÇAMENTO** e **RUN-AHEAD (LATÊNCIA)** (0–2 quadros); e as chaves *Widescreen 16:9*, *Tela cheia*, *Música do launcher* e **HD REMASTER** (preset de imagem nítida: escala 4x, sharp, sharpest 2D, sem desentrelaçamento). Não há mais opção de idioma: o idioma é fixo (inglês base + tradução pt-BR dos diálogos e das texturas). Tudo é gravado na hora em `launcher.ini` e aplicado no próximo **JOGAR** (o `saves\keys.ini` é regravado ao jogar).
- **Cartão EXTRAS & PROGRESSO** (subtítulo *MODS & MÚSICA*) — combo **PONTOS DE HABILIDADE (MOD)** (0, +1.000, +5.000, +10.000, +50.000, +99.999 ou +999.999); a fileira **MODS DE JOGO (APLICADOS AO INICIAR)** com os **8 chips** liga/desliga (grade 4+4) **MUNIÇÃO 50**, **MUNIÇÃO 500/80**, **RECARGA RÁPIDA**, **STAMINA LONGA**, **ENCHA RÁPIDO**, **MENOS DANO**, **TIRO RÁPIDO** e **MIRA FIXA** (todos desligados por padrão; valem no próximo **JOGAR**); seletor de música do launcher (‹ › e o nome da faixa, ex.: "Faixa 3 de 20 — Junk! Junk! Junk!") e os botões **Mod Manager** e **Conquistas / Troféus: 0/42** (este último avisa que as conquistas ainda não são monitoradas).
- **Cartão GITHUB UPDATES & COMUNIDADE** — versão (`VERSÃO 0.8.0`), texto de estado, botão **BUSCAR ATUALIZAÇÕES** (ou **BAIXAR vX**), chave *Atualizações automáticas*, link **Abrir no GitHub ↗** e a lista **NOVIDADES / CHANGELOG** desta versão (player nativo de filmes `.PSS` com FFmpeg LGPL no lugar do IPU, legendas pt-BR dos filmes em 41 blocos/324 textos, créditos em vídeo em 640×448, overlay na janela PCSX2/SDL/clássico com 4:3/16:9 e menu F1 prioritário, Launcher 0.8.0 e Fases 2–5 pendentes).

Comportamento importante:

- As opções de imagem/som são aplicadas como um bloco gerenciado dentro de `saves\keys.ini` (marcador `# --- opcoes aplicadas pelo BulletsRecomp launcher ---`). O resto do `keys.ini` (teclas, comentários, ajustes feitos pelo F1 no jogo) é preservado.
- **JOGAR** usa o runner já compilado; se ele não existir, o launcher pergunta se quer preparar e compilar o port agora.
- Durante build ou jogo, **Cancelar compilação** / fechar a janela encerra o processo filho (e seus descendentes) por um Job Object do Windows. A janela do jogo também pode ser fechada pelo "X", encerrando de forma limpa.
- O launcher grava logs em `saves\logs\launcher-AAAAMMDD-HHMMSS.log` (sessão, validação de ISO, música, build, atualização e saída do jogo) e `saves\logs\build-AAAAMMDD-HHMMSS.log`.

---

## Configurações

### `launcher.ini` (ao lado do `BulletsRecomp.exe`)

| Seção / chave | Padrão | Valores | Onde é aplicado |
|---|---|---|---|
| `[game] iso` | — | caminho da ISO PAL | validação e `--disc` |
| `[game] name` | `10000bullets` | nome da pasta do jogo no backend | `backend\games\<name>`, `native-<name>` |
| `[video] renderer` | **`pcsx2`** | `pcsx2` (Acelerado, Direct3D 12) ou `classic` (Clássico) | `keys.ini` → `renderer` |
| `[video] scale` | **1** | 1..4 (clássico) / 1..8 (PCSX2) | `keys.ini` → `scale` |
| `[video] look` | **`sharp_edges`** | `sharp_edges`, `sharp`, `crisp`, `crisp_edges`, `soft`, `soft_edges` | `keys.ini` → `look` |
| `[video] sharp_2d` | **`sharp`** | `soft`, `sharp`, `sharpest` | `keys.ini` → `sharp_2d` |
| `[video] deinterlace` | **`auto`** | `auto`, `off`, `blend` | `keys.ini` → `deinterlace` |
| `[video] widescreen` | **off** | `on`/`off` | `keys.ini` → `widescreen` + `--widescreen` |
| `[video] fullscreen` | **off** | `on`/`off` | `--fullscreen` / `--window` |
| `[video] present_mode` | **`auto`** | `auto`, `fifo`, `mailbox`, `immediate` | `PS2_PRESENT_MODE` |
| `[video] rate` | **`pal`** | `pal` (50 Hz original) ou `ntsc` (60 Hz nativo, 59,94 Hz, jogo ~20% mais rápido) | `--ntsc` |
| `[audio] volume` | **100** | 0–100 | `keys.ini` → `volume` |
| `[audio] mute` / `mute_background` | **off** | `on`/`off` | `keys.ini` → `mute` / `mute_in_background` |
| `[advanced] run_ahead` | **0** | 0–2 quadros | `--run-ahead N` |
| `[advanced] ee_speed` | **100** | 100–400 (%) | `PS2_EE_SPEED` |
| `[launch] fast_load` | **on** | `on`/`off` | `PS2_CD_FAST=1` |
| `[launch] pc_mode` | **on** | `on`/`off` | `PS2_MEMPATCH` + `PS2_TITLE_CLEAN=1` |
| `[launch] xbox_buttons` | **on** | `on`/`off` | inclui o pack `pack\xbox` (botões Xbox em pt-BR) na mescla de `saves\texpack` junto com `pack\ptbr`; `PS2_TEX_PACK=saves\texpack` |
| `[launch] unlock_fps` | **off** | `on`/`off` (FPS sem limite, 60 Hz+) | `PS2_NO_LIMIT=1` |
| `[launch] hd_remaster` | **off** | `on`/`off` (HD REMASTER: escala 4x, sharp, sharpest 2D, deinterlace off) | preset de imagem + `PS2_HD_REMASTER=1` |
| `[mods] skill_points` | **5000** | 0 (desligado) ou 1..999999 | `PS2_SKILL_POINTS` |
| `[mods] ammo50` | **off** | `on`/`off` (MUNIÇÃO 50: pistolas do Crow 14 → 50) | `PS2_AMMO50=1` |
| `[mods] ammo500` | **off** | `on`/`off` (MUNIÇÃO 500/80: metralhadoras 60 → 500 e pistolas da Alice 10 → 80, com HUD de 3 dígitos) | `PS2_AMMO500=1` |
| `[mods] fast_reload` | **off** | `on`/`off` (RECARGA RÁPIDA) | `PS2_FAST_RELOAD=1` |
| `[mods] slow_gage_drain` | **off** | `on`/`off` (STAMINA LONGA) | `PS2_SLOW_GAGE_DRAIN=1` |
| `[mods] fast_gage_fill` | **off** | `on`/`off` (ENCHA RÁPIDO) | `PS2_FAST_GAGE_FILL=1` |
| `[mods] low_damage` | **off** | `on`/`off` (MENOS DANO) | `PS2_LOW_DAMAGE=1` |
| `[mods] fast_shoot` | **off** | `on`/`off` (TIRO RÁPIDO: rajada segurando o botão de tiro) | `PS2_FAST_SHOOT=1` |
| `[mods] fixed_aim` | **off** | `on`/`off` (MIRA FIXA: marcador e Critical Shot travados com alvo) | `PS2_FIXED_AIM=1` |
| `[launcher] music` | **on** | `on`/`off` | música do launcher |
| `[launcher] music_track` | **2** | 0..19 (índice; 2 = faixa 3, "Junk! Junk! Junk!") | faixa tocada (`track_XX.wav`) |
| `[launcher] auto_update` | **on** | `on`/`off` | consulta ao GitHub ao abrir |
| `[launcher] play_seconds` | **0** | segundos acumulados | **TEMPO DE JOGO** no launcher |
| `[launcher] last_played` | **0** | segundos desde 1970 (0 = nunca) | gravado ao iniciar o jogo (mantido no INI; não exibido no layout) |

Observações:

- Um `launcher.ini` antigo (formato 0.1.0, com `renderer=classic`, ou da 0.2.x) é lido normalmente e recebe os padrões novos para as chaves ausentes (`launch.hd_remaster=off`, `video.rate=pal`, `launch.unlock_fps=off`, `fast_load`, `pc_mode`, `xbox_buttons`, `mods.ammo50..fixed_aim=off` (incluindo `ammo500`), `skill_points`, `music`, `music_track`, `auto_update`, `play_seconds`, `last_played`). Valores inválidos são normalizados (ex.: `classic` limita a escala a 4x; `rate` diferente de `ntsc` vira `pal`; pontos e faixa dentro dos limites).
- **Sem opção de idioma**: a chave `[advanced] language` e o argumento `--language` não existem mais; o jogo roda no idioma base (inglês) e o `bullets-ptbr.pnach` + `PS2_DISC_PATCH` + os packs de textura aplicam a tradução pt-BR por cima.
- `PS2_SCALE`, `PS2_GS` e `PS2_SHARP_2D` definidas no ambiente vencem o `keys.ini` (comportamento do backend, útil para depuração). O launcher limpa variáveis `PS2_*` que ele mesmo gerencia antes de iniciar o jogo, para não vazar opções desligadas.
- `saves\keys.ini` guarda as opções de imagem/som e todos os atalhos/controles; pode ser editado à mão ou pelo F1 dentro do jogo. O bloco do launcher fica no topo; as linhas abaixo continuam suas.

---

## Otimizações, modo PC e mods

- **Carregamento rápido** (`PS2_CD_FAST=1`): o `cdvd.cpp`/`cdvdfsv.cpp` respondem às leituras de CD/DVD imediatamente, sem as esperas de tempo de acesso do console (400 µs + 250 µs por setor). Não altera dados do disco; só remove a espera.
- **Taxa de vídeo NTSC 60 Hz nativo** (`[video] rate=ntsc` → `--ntsc`): o disco é PAL (50 Hz). Em `pal` (padrão) o jogo roda no ritmo original; em `ntsc` o relógio de campos vai para 59,94 Hz e o jogo roda cerca de 20% mais rápido (como o modo NTSC do console). É só uma opção do launcher; não altera a ISO nem o ELF.
- **FPS sem limite (60 Hz+)** (`[launch] unlock_fps=on` → `PS2_NO_LIMIT=1`): o runtime remove a espera pelo relógio da tela e pelo dispositivo de som (veja `host/window.cpp`), e o jogo roda o mais rápido que a máquina permitir. O som fica fora de passo; a opção é explícita e vem desligada por padrão.
- **HD REMASTER** (`[launch] hd_remaster=on` → `PS2_HD_REMASTER=1`): ao ligar, o preset de imagem define **escala 4x**, `look=sharp`, `sharp_2d=sharpest` e `deinterlace=off` (renderização mais nítida, sem suavização de desentrelaçamento); ao desligar, voltam as opções de imagem escolhidas. Não altera arquivos do jogo nem regrava vídeos FMV.
- **Modo PC**:
  - *Mempatch*: o launcher lê o ELF extraído (`backend\games\10000bullets\disc\SLES_534.81`), localiza a região das mensagens de memory card/salvamento e gera `saves\mempatch_pc.txt` substituindo a marca "PlayStation" por "PC" (80 blocos; endereços virtuais calculados pelos cabeçalhos do ELF). O runtime aplica os bytes na memória logo após carregar o programa — **o arquivo do jogo e a ISO não são modificados**. Isso troca apenas os textos gravados no executável (mensagens de memory card/save); logos e textos desenhados como imagem não são alterados. No boot, o `patches.txt` (com `bullets-ptbr.pnach`) é aplicado **depois** do mempatch: as 30 mensagens da região inglesa ficam com a tradução pt-BR (que já diz "SAVE DATA (8MB)(PC)") e as mensagens das outras línguas continuam recebendo "PC" pelo mempatch.
  - *Título limpo* (`PS2_TITLE_CLEAN=1`): a janela do jogo fica só com "10.000 Bullets".
- **Tradução pt-BR das texturas (`pack\ptbr` → `saves\texpack`)**: **72 PNGs próprios** desenhados do zero por `scripts\art\paint_*.py` (cards HD) e `scripts\make-ptbr-pack.py` (demais telas), com os 4 cards de destino em 1024×1024 (4×) desde a 0.8.3 (nada copiado das texturas do jogo; os dumps de UI saem invertidos na vertical e o alpha fica limitado a 127, a convenção do pack do renderizador PCSX2), aplicados sempre que o jogo roda (`PS2_TEX_PACK=saves\texpack`):
  - **9 banners de tutorial** (512×256): ataque normal (`6b37b9b5`), recarga com START+BAIXO (`2429bef5`), pulo (`220c5403`), analógico esquerdo (`7f85b9d2`), botão de mira (`56aaf70e`), botão de troca (`d152087a`), marca de alvo (`5a85db2d`), Tiro Crítico (`dbdcd99b`) e radar (`a708d904`), com painel, tiras laterais e ícones próprios;
  - **HUD** (`b4c77967`): ESQUIVA, CEGAR, VAGA 1/2/3, BALA 1/2/3, ESCALAR, DRAGÃO, CHUTE, KUNGFU, ESCOPETA, PULO, DESORDEM, GUIADO, FLAUTA, FÚRIA, GRANADA, FACA, ESCUDO, MORTE, PERFEITO e ENERGIA;
  - **mapa/hub/menus**: `16ae1996` (MOVER, EDITAR HABIL., SALVAR, CARREGAR), `14a76de9` ("Escolha o destino.", "Configure as habilidades.", "Salvar jogo.", "Carregar jogo."), `9d05fbc8` ("Pular tutorial? Sim/Não"), `4ffe3d97` (ITÁLIA/JAPÃO), `6a9301f5` ("-NOVO-" e pinos), `139aeb32` ("Personagens inimigos", "APERTE!" e caixas/ícones L1/L2/R1/R2/X/quadrado/triângulo/círculo), `77729c31` (Club Orchidea), `d62700eb` (Estande/Bucho e Butch), `ec8842f9` (Mansão) e `8e32d63b` (Clube) — os 4 cards de destino em HD 4× (1024×1024, arte própria + rótulos pt-BR em máscara);
  - **avisos**: `7bd66655` ("PRESSIONE START"), `51420f40` ("Carregando..."), `ecd7bec9` (dígitos + "ABATES") e `76b0f850` (papéis dos créditos, ex.: Vidente, Homem, Mestre, Dono do Pub, Informante, Atendente).
  - **título, opções, controles, save/load, preparo de batalha, pausa, resultado, habilidades e prompts PlayStation** (0.6.0: `386ea4ea`, `1c21dc3b`, `d81d50d0`, `5cab72c1`, `cfb12d8b`, `2d436f22`, `7833f089`, `b4c77967` e os 4 prompts `fcaf3ead`/`3b924883`/`d00740ff`/`f2f58ac5`).
  - Os PNGs usam os mesmos nomes, tamanhos e orientação dos dumps do renderizador (`<hash>-<hash>-<palhash>.png`), e `pack\ptbr` é mesclado em `saves\texpack` pelo launcher (`syncTexturePacks`) antes de cada **JOGAR**.
- **Botões Xbox** (`[launch] xbox_buttons=on`, padrão): `pack\xbox` tem **4 PNGs próprios** (desenhados por `scripts\make-xbox-pack.ps1`, sem assets do jogo), agora com os rótulos em pt-BR:
  - `fcaf3eade846e5fd-62b24b5e301ef8b-00001693.png` (1024×32): barra de prompts do mapa/hub — d-pad **Escolha**, **A** Confirmar, **Y** Voltar;
  - `3b924883f4a07781-b13d5882407f0703-00001a93.png` (1024×64): barra de prompts de BATTLE PREPARATION, SKILL EDIT e da lista de arquivos SAVE/LOAD — d-pad **Escolha**, **A** Confirmar, **Y** Sair (e "Trocar personagem" onde a original tem "Change character");
  - `d00740ffb787cabb-9793d609d3a94aca-00001e53.png` (512×128): moldura de janela com barra de seleção azul e aviso **Y Cancelar** (substitui a original com "△ Cancel");
  - `f2f58ac52812ef61-c4cbd3889b4a09ee-00001e53.png` (512×128): moldura de janela com barra de seleção azul e aviso **A Cancelar** (substitui a original com "✕ Cancel").
  - Ao jogar, o launcher mescla `pack\ptbr` + `pack\xbox` em `saves\texpack` comparando o **conteúdo byte a byte** (recopia arquivos alterados e apaga PNGs obsoletos; com o chip desligado, tira os PNGs do Xbox e mantém só o pack pt-BR) e o renderizador PCSX2 usa os PNGs como substituição de texturas (`[gs] texture pack: 26 replacements` com os dois packs). **Cobertura**: as barras de prompt foram conferidas em captura no hub ("Escolha / Confirmar / Voltar"); as molduras de "Cancelar" e outros glifos de PlayStation em telas não mapeadas (título, pausa, opções, HUD) continuam parciais. **Com o chip desligado**, as barras de prompt e as janelas de "Cancel" voltam a ser as originais do jogo, em inglês.
- **Pontos de habilidade** (`PS2_SKILL_POINTS`): no cartão *Extras & Progresso* escolha 0 (desligado), +1.000, +5.000, +10.000, +50.000, +99.999 ou +999.999 (máx.). O patch credita o valor **uma vez por execução** em cada um dos 5 personagens, assim que o jogo está em andamento e os pontos do save foram carregados, respeitando o teto de 999.999 por personagem. Se o jogo for reaberto, o bônus é aplicado de novo sobre o valor carregado.
- **Mods de jogo (seção MODS do cartão *EXTRAS & PROGRESSO*)**: **8 chips** independentes, **desligados por padrão**; cada um vira uma variável de ambiente só do processo do jogo (`apply_game_mods` em `runtime/src/system.cpp`), sem alterar arquivos do jogo:
  - **MUNIÇÃO 50** (`PS2_AMMO50=1`): quando o gerenciador do jogador (`[0x802810]`) está com pente 14 (pistolas do Crow), o pente (+0x570) passa a 50.
  - **MUNIÇÃO 500/80** (`PS2_AMMO500=1`): com pente 60 (metralhadoras de Volis/Black Alis) o pente (+0x570) passa a 500; com pente 10 (pistolas da Alice) passa a 80. O HUD de munição (`0x1519A0`/`0x152318`) ganhou o patch de 3 dígitos em `bullets-pc.pnach` para mostrar valores ≥ 100 sem sobrepor a barra de vida.
- **HUD de munição em 3 dígitos**: o patch `bullets-pc.pnach` (108 linhas, incluindo a substituição equivalente de `0x675C10..0x675C38` que libera a cava do HUD) mantém o layout original de 2 dígitos para valores < 100 e usa 3 descritores (centena x=270, dezena x=281, unidade x=292, largura 12) para valores ≥ 100, tanto no desenho parado quanto durante a rolagem do contador.
- **SAVE/LOAD rápido**: em modo janela, enquanto o memory card está gravando/formatando/verificando, os quadros passam sem a espera do relógio de 50/60 Hz (~85 quadros para gravar, ~110 para formatar/criar; ~0,2 s em vez de 1,7–2,5 s), com o áudio atrasado descartado no fim do trecho (`card_io.hpp`, `sio2.cpp`, `window.cpp`).
  - **RECARGA RÁPIDA** (`PS2_FAST_RELOAD=1`): nos estados de recarga 1..4 (+0x57A), acelera a interpolação (+0x57C), o contador (+0x580) e antecipa o fim da espera da animação quando o pente já foi reabastecido (fase +0x61E = 2).
  - **STAMINA LONGA** (`PS2_SLOW_GAGE_DRAIN=1`): na barra do Gun Gage (`0x7FB700`, entrada 0), cada queda do valor atual é reduzida a 25% do gasto (drena 4× mais devagar), gravando o valor de volta no short (+0x10) e no float (+0x14).
  - **ENCHA RÁPIDO** (`PS2_FAST_GAGE_FILL=1`): multiplica por 5 a velocidade de recarga automática do Gun Gage (+8 short e +0xC float, limite 150/s), em qualquer dificuldade.
  - **MENOS DANO** (`PS2_LOW_DAMAGE=1`): na barra de HP (`0x7FB700`, entrada 1), cada dano recebido vira 10% do valor (arredondado para cima), para todos os personagens.
  - **TIRO RÁPIDO** (`PS2_FAST_SHOOT=1`): nos estados de disparo (+0x577 = 1..4, fora de recarga +0x57A = 0), com tiro pedido (+0x554 != 0) o progresso (+0x578) vai direto ao limiar (+0x579), então o disparo sai no frame seguinte (rotina 0x385F98 do jogo, que troca a pistola +0x574, gasta munição e toca o som). Segurando o botão de tiro (quadrado no pad padrão, ou a máscara +0x110 do jogo), o runtime repõe +0x554 = 1 e +0x578 = limiar a cada 5 frames enquanto houver munição (+0x56C < +0x570), dando uma rajada automática; os temporizadores das pistolas (+0x575/+0x576) sobem 4× mais rápido nos estados 1..4 e 0x0E. A recarga (+0x57A) e a saída do estado parado (+0x577 = 0) não são alteradas.
  - **MIRA FIXA** (`PS2_FIXED_AIM=1`): enquanto o gerenciador do jogador (`[0x802810]`) está com o bloco de mira ativo (+0x130 != 0) e alvo válido (+0x134 != 0), o runtime grava +0x138 = **1.0** (estreitamento do marcador no máximo: o anel de mira fica fechado/vermelho) e +0x320 = **1** (janela do **Critical Shot**), mantendo a mira fixa no ponto crítico para qualquer personagem. Sem o mod, ao trocar de alvo (R2) o valor +0x138 cai (0,477 no teste) até o marcador fechar de novo.
  - Os valores atuais/máximos das barras também são mantidos em sincronia nos campos short e float, que é o que o HUD e o jogo leem.
- **Tradução pt-BR dos diálogos** (`PS2_DISC_PATCH`): o `bullets-ptbr-disc.bin` é um patch de bytes aplicado na leitura do disco (`disc::read` em `runtime/src/disc.cpp`), sem tocar na ISO. Para cada entrada (`offset` absoluto no disco, `tamanho`, `bytes`), as leituras que cruzam o trecho recebem os bytes traduzidos; o `FILE.BIN` continua original no disco. O patch foi gerado por scripts próprios a partir do bloco inglês de diálogos (`FILE.BIN+0xB4D8000` = ISO `0xBCE8800`, 212 setores; 199 regiões de script; 846 mensagens; 118.884 bytes reescritos) e validado contra a ISO e com round-trip sem divergências. Na 0.8.2 os offsets foram corrigidos (o gerador usava o setor 340 em vez do LBA 4129 do `FILE.BIN`).

---

## Música do launcher

- A trilha de 10.000 Bullets está dentro da ISO como **20 streams `VDS`** (ADPCM PS2) no arquivo `MODULES\FILE.BIN`. O launcher localiza esses streams **na sua ISO** (índice em `saves\music\index.txt`), decodifica a faixa escolhida para `saves\music\track_XX.wav` (a taxa do stream, ~48 kHz, estéreo, 16 bits) e toca em loop com `PlaySound`.
- **Decodificação (decodificador 3, corrigida na 0.2.1)**: o cabeçalho VDS traz em `+0x14` o interleave de **0x400 bytes = 64 blocos ADPCM por canal**; os dados alternam chunks de 0x400 bytes para o canal esquerdo e direito (e não blocos de 16 bytes alternados). Cada bloco de 16 bytes tem shift e filtro no primeiro byte e 28 amostras de 4 bits; a amostra é `clamp((((int16_t)(nibble << 12)) >> shift) + ((h1*f0 + h2*f1 + 32) >> 6))`, com os filtros 0–4 do SPU2 (`{0,0}, {60,0}, {115,-52}, {98,-55}, {122,-60}`) e histórico contínuo por canal — a mesma fórmula do runtime do jogo (`backend\runtime\src\iop\spu2.cpp`). A 0.2.0 alternava bloco a bloco e usava uma escala errada, o que picotava e chiava a música.
- **Faixa padrão: índice 2 → faixa 3 → `track_02.wav` = "Junk! Junk! Junk!"** (91,43 s, 16,7 MB, 4.388.608 quadros, RMS 0,179, correlação L/R +0,956, 0% de clipping). A identificação foi feita comparando os envelopes dos streams decodificados da ISO com as prévias oficiais do álbum; **nenhum áudio é baixado da internet** e nenhum arquivo de música vai para o repositório. As outras 19 faixas tocam, mas não foram identificadas por nome.
- Na primeira vez com uma ISO nova, a decodificação leva alguns segundos; depois o WAV em cache é reutilizado. O cache é versionado por `saves\music\decoder.txt` (versão 3): se o marcador estiver ausente ou diferente, o launcher apaga os `track_*.wav` antigos e decodifica de novo com o decodificador atual (os WAVs ruins da 0.2.0 são refeitos sozinhos). A música para enquanto o jogo roda e volta ao encerrar. Sem ISO válida, o launcher mostra "Aguardando ISO para tocar" e registra no log.
- O seletor ‹ › do cartão *Extras & Progresso* troca de faixa (com a música ligada) e o valor fica gravado em `launcher.ini` (`music_track`). A chave *Música do launcher* liga/desliga.

---

## Atualizações pelo GitHub

- O launcher consulta a API pública de releases do repositório `paulocesarjesus2016-crypto/10000-Bullets-Recomp-PC` via WinHTTP (sem dependências externas) quando *Atualizações automáticas* está ligado, e também pelo botão **BUSCAR ATUALIZAÇÕES**.
- A comparação de versões é numérica (`v0.2.0` > `v0.1.0`; `0.2.0-beta` é tratada como `0.2.0`). Se a release mais nova for maior que a versão instalada, o cabeçalho mostra "ATUALIZAÇÃO DISPONÍVEL: vX", o botão do cartão vira **BAIXAR vX** e abre a página do release no navegador; o download/instalação continua manual (baixe o zip e substitua os arquivos, mantendo `backend\` e `saves\`).
- Sem internet ou com erro na API, o estado fica "SEM CONEXÃO COM O GITHUB" (e o autoteste marca a consulta como `SKIP`, não como falha).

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
| `backend\games\10000bullets\vu1\`, `vu1-live\`, `iop-live\`, `ee-live\` | Programas VU e caches da tradução ao vivo |
| `backend\games\10000bullets\explore.log`, `shots\` | Log e quadros da exploração headless do build |
| `backend\games\10000bullets\patched\SLES_534.81`, `patches.txt` | ELF com os `patches\*.pnach` aplicados (pula "Select Language" e "Current Video Mode", HUD de munição em 3 dígitos com 108 linhas, traduz as 30 mensagens de save/load sem "(8MB)" e troca Yes/No por Sim/Não, além dos 4 stubs do player de filmes; **3.096 patches** em `patches.txt`) — gerados pelo build, fora do Git |
| `backend\games\10000bullets\bullets-ptbr-disc.bin` | Cópia do patch pt-BR dos diálogos (aplicado em tempo real quando o launcher exporta `PS2_DISC_PATCH`) |
| `pack\tts\` | Dublagem pt-BR local dos filmes (41 blocos, 324 WAVs PCM 48 kHz mono, ~82 MB) — gerada por `scripts\tts\make_tts_pack.py`; fora do Git e do zip; o launcher exporta `PS2_TTS_PACK` quando há WAVs |
| `pack\vozes\` | Gravações de dubladores importadas (`<bloco>\<índice>.wav`, PCM 16 bits mono 48 kHz) + `vozes.json` — geradas por `scripts\dub\importar_gravacoes.py` a partir de `gravacoes\`; fora do Git e do zip; o launcher exporta `PS2_VOICE_PACK` quando há WAVs e o runtime as usa com prioridade sobre `pack\tts` |
| `gravacoes\` | WAVs crus dos dubladores (`B01_F01.wav` ...), `ROTEIRO.html`/`ROTEIRO.csv` (gerados por `--roteiro`/`--csv`) e `ESTUDIO.html` (estúdio de gravação gerado por `--estudio`, ~111 KB, editável no navegador; grava e salva os WAVs nessa pasta), e `pack` de destino padrão do importador; fora do Git e do zip |
| `saves\keys.ini` | Opções de imagem/som + teclas |
| `saves\mempatch_pc.txt` | Mempatch do modo PC (80 blocos, gerado do ELF) |
| `saves\texpack\` | Packs de textura sincronizados pelo launcher: 72 PNGs de `pack\ptbr` sempre + 4 PNGs de `pack\xbox` com o chip Botões Xbox ligado; PNGs obsoletos são apagados |
| `saves\music\index.txt`, `decoder.txt`, `track_XX.wav` | Índice dos streams VDS, versão do decodificador e faixas decodificadas da sua ISO |
| `saves\logs\launcher-*.log` | Log do launcher (sessão, ISO, música, atualização, build, jogo) |
| `saves\logs\build-*.log` | Log da compilação do jogo pedida pelo launcher |
| `saves\logs\ps2run_*.log` | Log do runtime/jogo (útil para relatar problemas) |
| `saves\states\run_*` | Gravação de inputs (`.inputs`) e estados rápidos (`.ps2`) |
| `saves\memcard.ps2` | Memory card virtual de 8 MB (criado/gravado quando o jogo altera o cartão) |
| `build-game.log`, `setup.log` | Logs dos scripts de linha de comando |

---

## Limitações conhecidas

- **Tradução pt-BR (cobertura da 0.8.5)** — estão em pt-BR os **846 diálogos** (199 entradas, 121.284 bytes, `bullets-ptbr-disc.bin`, aplicados no bloco inglês certo a partir da 0.8.2), as **30 mensagens de save/load** (sem acentos, charset de 1 byte do jogo), os botões **Sim/Não**, as **tabelas do STAGE RESULT** e as **mensagens de habilidade adquirida** no `bullets-ptbr.pnach`, as **72 texturas próprias** de `pack\ptbr` (tutoriais 1–8, HUD, hub/mapa, título, opções, controles, save/load, preparação de batalha, pausa, resultado, prompts PlayStation em pt-BR e os **4 cards de destino em HD 4×** — Club Orchidea, Estande/Bucho e Butch, Mansão e Clube etc.), o `pack\xbox` opcional (4 texturas) as **legendas dos filmes `.PSS`** (41 blocos, 324 textos, `film_subs.cpp`, desde a 0.8.0) a **dublagem pt-BR por TTS local** das mesmas 324 falas (`pack\tts`, gerado na máquina; `PS2_TTS_PACK`, desde a 0.8.4) e, desde a 0.8.5, o **pipeline de gravações de dubladores** (`gravacoes\` → `pack\vozes`, `PS2_VOICE_PACK`), com prioridade fala a fala sobre o TTS. **Ficam de fora** os textos pré-renderizados dentro dos vídeos MPEG-2 (`MOVIE\*.PSS`): créditos, nomes dos dubladores e o copyright “©TAITO CORP. 2005” do título. **Ainda sem captura em tela**: a mensagem de habilidade adquirida (`0x31DC60`), os 9 rótulos do resultado que não aparecem na tela de derrota, a mensagem #27 (“Carregando os dados de jogo...”) e as texturas radar (`a708d904`), “Carregando...” (`51420f40`), “-NOVO-” (`6a9301f5`), créditos (`76b0f850`), “JAPÃO” (`4ffe3d97`), molduras “Cancelar” (`d00740ff`/`f2f58ac5`) e os 4 cards de destino em HD 4× (validados offline contra o layout original, mas ainda sem captura em jogo). Veja [O que ainda NÃO foi verificado na 0.8.0](#o-que-ainda-não-foi-verificado-na-080).
- **Estúdio de gravação (0.8.6)**: o `gravacoes\ESTUDIO.html` é uma página única (sem servidor nem internet) que usa o microfone do navegador (`getUserMedia`) e a File System Access API (`showDirectoryPicker`) para salvar WAVs em `gravacoes\`; em navegador sem essas APIs (Firefox/Safari, arquivo `file://` com APIs bloqueadas), caem para o IndexedDB do navegador e download individual/ZIP se o IndexedDB existir; se nada disso existir, é preciso baixar cada WAV antes de fechar a página. A gravação sai crua (PCM16 mono na taxa do `AudioContext`), sem normalizar e sem cortar silêncio — o importador faz isso depois. O estúdio **não** substitui o TTS nem o importador; sem gravar nada, tudo fica como na 0.8.5. Validado no Edge headless com amostras injetadas e mock de pasta (sem microfone físico e sem seletor real).
- **Dublagem pt-BR dos filmes com gravações de dubladores (0.8.5)**: o runtime aceita gravações reais (`PS2_VOICE_PACK`, `pack\vozes\<bloco>\<índice>.wav`) com prioridade fala a fala sobre o TTS; onde não há gravação entra o TTS de `pack\tts` e, sem nenhum dos dois, o áudio original do filme. O importador `scripts\dub\importar_gravacoes.py` só lê **WAV** (não há `ffmpeg.exe` no pacote; MP3/OGG/M4A precisam ser convertidos para WAV antes) e grava PCM 16 bits mono 48 kHz; o alvo de duração de cada fala é a janela da legenda `(fim − início)/30 s`, com 10% de tolerância (acima disso a fala entra na janela seguinte, e `--fit` acelera com WSOLA até 1,30× por padrão sem mudar o tom). **Ainda não há nenhuma gravação real de dublador**: o pipeline foi validado headless com WAVs sintéticos e cópias reformatadas do TTS; sem gravações o jogo continua com o TTS (quem já tem `pack\tts`) ou com o áudio original. O áudio original (inglês + música) segue atenuado a ~10% durante a janela de cada fala dublada; falas que se sobrepõem tocam somadas. A validação foi headless (correlação/ganho no `PS2_DUMP_AUDIO`): não houve escuta em janela nem teste dos outros 40 blocos no runtime.
- **Dublagem pt-BR dos filmes (TTS local, 0.8.4)**: cobre as 324 falas das legendas dos filmes; o pack `pack\tts` (~82 MB) é gerado localmente e **não vai no zip** (em outra instalação, rode `scripts\tts\make-tts-pack.ps1` uma vez; exige Python 3 e as vozes pt-BR do Windows). A voz é sintetizada (padrão `Microsoft Daniel`; `Microsoft Maria` disponível) — soa robótica e não imita as vozes originais; enquanto a fala toca, o áudio original (inglês + música) é atenuado a ~10% do volume (−19,9 dB) e continua audível de fundo (a música também fica atenuada durante a janela). Os **créditos, nomes e textos gravados dentro do vídeo MPEG-2** (`OP_0`/`OP_1`, copyright do título) continuam em inglês, e as **falas dentro do jogo** (gameplay) continuam em inglês — a voz in-game fica para o próximo capítulo. A validação da 0.8.4 foi headless (correlação dos WAVs no `PS2_DUMP_AUDIO`); ainda não houve escuta em janela nem teste dos outros 40 blocos no runtime.
- **Fase 1 da ROTA A (0.8.0) — o que ainda falta**: as Fases 2–5 (I/O, áudio, renderização e kernel/EE nativos) ainda não começaram. Dos 46 filmes da tabela, 7 foram executados até o fim (`LG_0`, `OP_0`, `OP_1`, `ENDING1`, `ENDING2`, `EV1_4\1_01`, `EV5_8\8_08`); os outros 39 não foram abertos individualmente. As legendas foram conferidas visualmente nos blocos 1 e 41; os outros blocos têm os dados extraídos, mas não foram todos vistos em tela. Os testes de filme usaram `--ntsc` (59,94 Hz); o ritmo PAL 50 Hz não foi remedido. As legendas usam GDI (Windows); em build não-Windows a camada fica vazia. Veja [O que ainda NÃO foi verificado na 0.8.0](#o-que-ainda-não-foi-verificado-na-080).
- **JUDAS 1 TIRO (cancelado a pedido do autor)**: o mod pedido para a primeira luta contra o Judas/Crow morrer com um tiro não faz parte da 0.3.0 (a luta não foi alcançada nos testes e o HP dos inimigos não foi localizado; o chip foi retirado do launcher). Na 0.4.0 o pedido foi **cancelado pelo autor** e não é mais pendência.
- **HD REMASTER (parcial)**: é o preset de renderização (4x, sharp, sharpest 2D, deinterlace off); não inclui pack HD do restante das texturas/menus/HUD (desde a 0.8.3 só os 4 cards de destino do hub têm arte HD 4×; as demais texturas do pack seguem 256 px como no atlas original) nem upscale/regravação dos vídeos FMV (`MOVIE\*.PSS`), que seguem na resolução original.
- **Mods 3 e 5 (STAMINA LONGA e MENOS DANO)**: o efeito foi conferido com hooks temporários de teste (dreno de 40 → 10 no Gun Gage e dano de 50 → 5 no HP), já removidos do runtime; não foi obtido um evento natural de dreno de gage ou de perda de HP nos testes automatizados para reconfirmar sem os hooks. Os mods 1 (MUNIÇÃO 50), 2 (RECARGA RÁPIDA), 4 (ENCHA RÁPIDO) e o 8º (MUNIÇÃO 500/80) foram reconfirmados no runtime limpo pelos logs `[mod]` e capturas do HUD (500/80 com capacidade forçada no `combat1.state`; veja [Estado verificado](#estado-verificado-050)).
- **Botões Xbox**: o pack cobre 4 texturas (barras de prompt 1024×32 e 1024×64 e duas molduras 512×128 com "Cancelar"). Com o chip **Botões Xbox** ligado (padrão), `pack\xbox` sobrescreve os 4 nomes com a arte de botões Xbox em pt-BR; desligado, ficam as versões com glifos de PlayStation em pt-BR do próprio `pack\ptbr` (mesmos 4 nomes, desenhadas por `make_ps_prompts`). As barras foram conferidas em captura (Escolha / Confirmar / Voltar / Sair); as molduras "Cancelar" foram carregadas pelo renderizador, mas não houve captura com a janela de cancelar em tela.
- **TIRO RÁPIDO (limites)**: a rajada só age no estado de disparo do jogador (+0x577 = 1..4) com munição e fora de recarga; o primeiro tiro ao sacar a arma do estado parado e um toque isolado depois de a arma baixar seguem o tempo original (7 frames para sacar; ~16 frames entre toques isolados), e depois que o pente esvazia a rajada não recomeça sozinha ao fim da recarga — é preciso soltar e tocar de novo. O mod foi exercitado com `--press` (teclado/script) em 19 estados salvos, não com um controle físico nem contra inimigos reais.
- **Versão 0.5.0**: a validação nova em jogo (headless, PCSX2 GS, build estático) foi o **HUD de munição em 3 dígitos** e os **mods de munição** (500/80 com capacidade forçada no `combat1.state`, 50 no Crow real, e 2 dígitos sem mod idêntico ao baseline). A validação de texturas pt-BR/Xbox, boot/título, hub/mapa, banners, HUD e SAVE/LOAD continua sendo a da 0.4.0 (dados de tradução inalterados; o `bullets-ptbr-disc.bin` foi corrigido para a tela preta do Clube/Japão). O **SAVE/LOAD rápido** ainda não foi medido em janela real; Alice/Volis/Black Alis reais, o gameplay além do tutorial de tiro (missões seguintes, inimigos em combate real, chefes, luta contra o Judas, final) e o jogo aberto pelo botão **JOGAR** com teclado/controle não foram testados nesta rodada.
- **Exploração headless para em `0x000FD050`**: o build estático (`port.sh --frames`) explora o jogo sem janela e termina com `missing code at 0x000FD050` (rodada 2 e 3, sem novos pontos de entrada). Em janela, o runtime registra `0x000FD050 lies outside the program... no library queued` e segue por conta própria; depois aparece `0x000FD05C` e o jogo continua normalmente. Não é um erro fatal.
- **Tradução ao vivo**: em janela, código não coberto pelo build é traduzido durante a execução com o `clang++` portátil (`vu1-live`, `iop-live`, `ee-live`). As primeiras execuções podem ter pequenas pausas para compilar esses blocos.
- **Memory card**: o cartão só é gravado quando o jogo faz alterações (flushing após ~50 quadros ou ao encerrar). Nos testes headless com cartão virtual novo o jogo formatou, criou os dados, salvou/sobrescreveu e recarregou o save; um cartão criado por um teste com estado carregado (`--load-state`) pode ficar sem o superbloco e ser tratado como "unformatted" — use o cartão criado desde o boot.
- **Modo PC parcial**: o mempatch troca as mensagens de card/salvamento gravadas como texto no executável (nas outras línguas; a região inglesa é sobrescrita pela tradução pt-BR do `bullets-ptbr.pnach`); textos/logos desenhados como imagem continuam iguais aos do disco original.
- **Renderizador PCSX2 como padrão**: a 0.2.x ainda não tem uma verificação de ponta a ponta até o gameplay nesse renderizador; se algo renderizar errado, troque em *Renderizador* para **Clássico (renderer próprio)** e relate.
- **Opções de ritmo (NTSC 60 Hz e FPS sem limite)**: foram verificadas no launcher (configuração e argumentos/ambiente do plano de execução), mas ainda não em jogo; em NTSC o jogo roda ~20% mais rápido e com FPS sem limite o som fica fora de passo.
- **Música**: só a faixa 3 foi identificada ("Junk! Junk! Junk!"); as demais (0–19) não têm nome. Sem ISO válida não há música.
- **Atualização**: o launcher avisa e abre a página do release; não baixa nem instala sozinho.
- **O jogo não é distribuído**: é obrigatório ter a própria ISO PAL `SLES-53481`. Outros discos/regiões são rejeitados pela validação e pelo runtime.

---

## Solução de problemas

- **"ISO de outro jogo" / "SYSTEM.CNF não encontrado"** — a ISO precisa ser a versão PAL de 10.000 Bullets, serial `SLES-53481`, com setor de 2048 bytes. ISO compactada (`.zip`, `.7z`) não é aceita diretamente pelo launcher.
- **"Git não encontrado"** ao preparar o backend — instale o Git para Windows e reabra o terminal/launcher.
- **Falha ao aplicar patches** — rode `powershell -NoProfile -ExecutionPolicy Bypass -File scripts\apply-patches.ps1 -Check` para ver qual patch não aplica; normalmente indica que o backend em `backend/` não está no commit `8e7b63b` (apague `backend/` ou rode `scripts\setup-backend.ps1` de novo).
- **Na 0.2.0-beta, "O termo 'powershell.exe' não é reconhecido" ao preparar o port / "Runner não encontrado" ao jogar** — bug corrigido na **0.2.1** (o `build-game.ps1` chamava `powershell.exe` pelo nome depois de o `env.ps1` do backend limpar o PATH). Baixe o zip da 0.6.0, substitua os arquivos mantendo `backend\` e `saves\`, e use a engrenagem → **Preparar port** de novo; o backend e o toolchain já baixados são reaproveitados.
- **Atualizando da 0.8.5 para a 0.8.6** — copie o zip novo por cima (mantendo `backend\`, `saves\`, `launcher.ini`, `pack\tts`, `pack\vozes` e `gravacoes` se você já tiver). **Não há patch de backend novo nem runner novo**: o `ps2run.exe` da 0.8.5 continua valendo (só o launcher mudou de versão/notas e `scripts\dub\` ganhou o estúdio). Para gerar a página do estúdio, rode uma vez na pasta do jogo `powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\importar-gravacoes.ps1 -Estudio` (ou `-Roteiro -Csv -Estudio`) e abra `gravacoes\ESTUDIO.html` no Edge/Chrome: clique em **Conectar pasta gravações** e escolha a pasta `gravacoes`, ouça/siga o texto, grave e depois rode `... scripts\dub\importar-gravacoes.ps1 -Fit` e abra o jogo (o launcher 0.8.6 exporta `PS2_VOICE_PACK` sozinho quando `pack\vozes` tem WAVs). O zip **não traz** `pack\tts`, `pack\vozes` nem WAVs de gravação; sem `pack\vozes` continua o TTS.
- **Atualizando da 0.8.4 para a 0.8.5** — copie o zip novo por cima (mantendo `backend\`, `saves\`, `launcher.ini`, `pack\tts` e, se você já tiver, `pack\vozes` e `gravacoes`) e clique na engrenagem → **Preparar port (compilar da ISO)**: o preparo aplica o `patches\0014-film-voice-dub.patch` (incremental sobre o `film.cpp` do 0011/0012/0013; o `apply-patches.ps1` reaplica os 14) e recompila o runtime/runner; o `ps2run.exe` antigo não conhece `PS2_VOICE_PACK` até esse preparo. Para usar gravações de dubladores: gere o roteiro com `powershell -NoProfile -ExecutionPolicy Bypass -File scripts\dub\importar-gravacoes.ps1 -Roteiro`, grave os WAVs como `B01_F01.wav ...` em `gravacoes\` e rode `... scripts\dub\importar-gravacoes.ps1 -Fit` (ou `-Status` para ver a cobertura); o launcher 0.8.5 exporta `PS2_VOICE_PACK` sozinho quando `pack\vozes` tem WAVs e `PS2_TTS_PACK` quando `pack\tts` tem WAVs. **O zip não traz nenhum dos dois packs**; sem `pack\vozes`, quem já tinha `pack\tts` continua com o TTS (e quem não tinha, com o áudio original).
- **Atualizando da 0.8.3 para a 0.8.4** — copie o zip novo por cima (mantendo `backend\`, `saves\`, `pack\tts` e `launcher.ini`) e clique na engrenagem → **Preparar port (compilar da ISO)**: o preparo aplica o `patches\0013-film-tts-dub.patch` (incremental sobre o `film.cpp` do 0011/0012; o `apply-patches.ps1` reaplica os 13) e recompila o runtime/runner; o `ps2run.exe` antigo continua sem dublagem até esse preparo. O zip **não traz `pack\tts`** (são 324 WAVs gerados na sua máquina): se a pasta ainda não existir na instalação, rode `powershell -NoProfile -ExecutionPolicy Bypass -File scripts\tts\make-tts-pack.ps1` uma vez (na instalação desta máquina o pack já está pronto). Sem `pack\tts`, o launcher exporta `PS2_TTS_PACK` vazio e os filmes continuam com o áudio original.
- **Atualizando da 0.8.1 para a 0.8.2** — copie o zip novo por cima (mantendo `backend\`, `saves\` e `launcher.ini`). O `patches\bullets-ptbr-disc.bin` novo já vai no zip; para o jogo usar o novo, clique na engrenagem → **Preparar port (compilar da ISO)** (o `build-game.ps1` copia `patches\bullets-ptbr-disc.bin` para `backend\games\10000bullets\bullets-ptbr-disc.bin`) ou simplesmente substitua `backend\games\10000bullets\bullets-ptbr-disc.bin` pelo arquivo de `patches\` — não há patch de backend novo nem mudança no runner, então o `ps2run.exe` da 0.8.1 continua servindo. `launcher.ini`, saves, texturas e legendas continuam os mesmos.
- **Atualizando da 0.8.2 para a 0.8.3** — copie o zip novo por cima (mantendo `backend\`, `saves\` e `launcher.ini`). O `pack\ptbr` agora tem **72 PNGs** (os cards `ec8842f9…` Mansão e `8e32d63b…` Clube entraram e `77729c31…`/`d62700eb…` foram refeitos em 1024×1024) e a arte fonte vai em `scripts\art\`. Não há patch de backend novo nem mudança no runner: o `ps2run.exe` da 0.8.2 continua servindo e o launcher re-sincroniza `saves\texpack` sozinho no próximo **JOGAR** (copia os 72 PNGs do pt-BR, remove obsoletos e mantém os 4 do Xbox se o chip estiver ligado). `launcher.ini`, saves, diálogos, legendas e pnach continuam os mesmos.
- **Atualizando da 0.8.0 para a 0.8.1** — copie o zip novo por cima (mantendo `backend\`, `saves\` e `launcher.ini`) e clique na engrenagem → **Preparar port (compilar da ISO)**: o preparo aplica o `patches\0012-film-audio-deinterleave.patch` (como o 0012 é incremental sobre o `film.cpp` do 0011, o `apply-patches.ps1` restaura os arquivos dos patches ao commit do backend e reaplica os 12), recompila o runtime/runner e o áudio dos filmes passa a sair correto. Até esse preparo o `ps2run.exe` antigo continua com o áudio errado; `launcher.ini`, saves, tradução e legendas continuam os mesmos.
- **Atualizando da 0.7.0 para a 0.8.0** — copie o zip novo por cima (mantendo `backend\`, `saves\` e `launcher.ini`) e clique na engrenagem → **Preparar port (compilar da ISO)**: o preparo aplica o `patches\0011-film-player.patch` (além do `0010` desta linha), baixa o FFmpeg LGPL shared (~105 MB) para `backend\third_party\ffmpeg` via `scripts\setup-ffmpeg.ps1`, regenera `patched\SLES_534.81` + `patches.txt` com o novo `bullets-film.pnach` (**3.096 patches**) e recompila runtime/runner. O `ps2run.exe` antigo continua sem o player nativo e com os `.PSS` pelo IPU até esse preparo; depois dele os filmes e as legendas pt-BR já funcionam. O `launcher.ini` e os saves continuam os mesmos.
- **Atualizando da 0.6.0 para a 0.7.0** — copie o zip novo por cima (mantendo `backend\`, `saves\` e `launcher.ini`) e clique na engrenagem → **Preparar port (compilar da ISO)**: o preparo aplica os patches novos (`0007-runtime-fixes.patch`, `0008-ipu-pcsx2.patch` e `0009-ee-cycle-model.patch`) no backend que já está no commit `8e7b63b` e recompila o runtime e as 373 unidades com o modelo de ciclos novo (o `ps2run.exe` antigo continua com o congelamento nos créditos até esse preparo). O download do backend/toolchain já existente é reaproveitado e os estados salvos v14 continuam carregando (viram v15 ao salvar). Não há mudança na tradução pt-BR nem nos packs; os vídeos `.PSS` continuam sem tradução até a Fase 1.
- **Atualizando da 0.5.0 para a 0.6.0** — copie o zip novo por cima (mantendo `backend\` e `saves\`) e clique na engrenagem → **Preparar port (compilar da ISO)**: o `patches\bullets-ptbr.pnach` cresceu (tabelas do STAGE RESULT, mensagens de habilidade adquirida e "Não" com acento) e o total vai a **3.069 patches**; o pack `pack\ptbr` passou de 22 para **70 PNGs** (o launcher re-sincroniza `saves\texpack` sozinho ao jogar, removendo os antigos). Não é preciso baixar nada além do zip: scripts, pack e pnach novos vão junto.
- **Atualizando da 0.4.0 para a 0.5.0** — copie o zip novo por cima (mantendo `backend\` e `saves\`) e clique na engrenagem → **Preparar port (compilar da ISO)**: é preciso recompilar o runtime/runner com o `patches\0001-runtime-system.patch` novo (mod MUNIÇÃO 500/80 + save/load rápido do cartão) e regerar `patched\SLES_534.81` + `patches.txt` (o `bullets-pc.pnach` ganhou as 97 linhas do HUD de 3 dígitos; total **2607 patches**). O `bullets-ptbr-disc.bin` corrigido (199 entradas, 121.284 bytes) é copiado para a pasta do jogo pelo preparo. O `launcher.ini` antigo ganha `[mods] ammo500=off` sozinho e o chip novo aparece desligado.
- **Atualizando da 0.3.0 para a 0.4.0** — (histórico) copie o zip por cima e abra o `BulletsRecomp.exe`: ao clicar em **JOGAR**, o launcher mescla `pack\ptbr` (22 texturas) e `pack\xbox` (4 texturas em pt-BR) em `saves\texpack` e remove PNGs antigos sozinho.
- **Atualizando da 0.2.5 para a 0.3.0** — copie o zip novo por cima (mantendo `backend\` e `saves\`) e clique na engrenagem → **Preparar port (compilar da ISO)**: é preciso recompilar o runtime/runner com o `patches\0001-runtime-system.patch` novo (mod MIRA FIXA e `PS2_DISC_PATCH`) e regenerar `patched\SLES_534.81` + `patches.txt` (o `bullets-pc.pnach` agora também pula "Select Language" e o `bullets-ptbr.pnach` removeu o "(8MB)"); o preparo copia `bullets-ptbr-disc.bin` para a pasta do jogo. `launcher.ini` antigo ganha `[launch] hd_remaster=off` e `[mods] fixed_aim=off` sozinho, e a chave `language` deixa de ser usada.
- **Atualizando da 0.2.4 para a 0.2.5** — copie o zip novo por cima (mantendo `backend\` e `saves\`) e clique na engrenagem → **Preparar port (compilar da ISO)**: é preciso recompilar o runtime/runner com o `patches\0001-runtime-system.patch` novo (mod TIRO RÁPIDO); o `patched\SLES_534.81` e o `patches.txt` podem ser regerados pelo mesmo preparo. O chip **TIRO RÁPIDO** fica desligado por padrão e `launcher.ini` antigo ganha `[mods] fast_shoot=off` sozinho.
- **Atualizando da 0.2.3 para a 0.2.4** — copie o zip novo por cima (mantendo `backend\` e `saves\`) e clique na engrenagem → **Preparar port (compilar da ISO)**: é preciso recompilar o runtime/runner (novo `patches\0001-runtime-system.patch` com os 5 mods) e regenerar `backend\games\10000bullets\patched\SLES_534.81` + `patches.txt` com o `patches\bullets-ptbr.pnach` (o antigo `bullets-save-data.pnach` saiu do projeto). Os chips de mods ficam desligados por padrão; `launcher.ini` antigo ganha `[mods] ammo50..low_damage=off` sozinho.
- **Atualizando da 0.2.2 para a 0.2.3** — copie o zip novo por cima (mantendo `backend\` e `saves\`) e clique na engrenagem → **Preparar port (compilar da ISO)**: é preciso recompilar o runner para aplicar o `patches\bullets-pc.pnach` (tela "Current Video Mode" removida) e usar o pack Xbox novo. O `apply-patches.ps1` e o `build-game.ps1` geram `backend\games\10000bullets\patched\SLES_534.81` e `patches.txt`; se o runner antigo reclamar de algo, apague esses dois arquivos e rode o preparo de novo.
- **Música picotada ou chiando na 0.2.0-beta** — a 0.2.0 decodificava o interleave e a escala ADPCM do SPU2 de forma errada. Na **0.2.1** o decodificador foi corrigido e o cache é refeito sozinho ao abrir (`saves\music\decoder.txt` = 3); se quiser forçar, apague `saves\music\track_*.wav` e `saves\music\decoder.txt` com o launcher fechado.
- **Falha ao compilar o launcher** — instale o MinGW-w64 (g++ 13+) ou passe `-Compiler` e `-Windres` para `scripts\build-launcher.ps1`. No release o `BulletsRecomp.exe` já vem compilado.
- **Build demorado na primeira vez** — é o download do toolchain portátil (~1 GB) e a compilação de 373 unidades C++ + runtime. Acompanhe em `saves\logs\build-*.log` ou `build-game.log`.
- **Jogo lento/engasgando** — feche outros programas pesados; a tradução ao vivo compila blocos na primeira execução. Em *OTIMIZAÇÕES & FLUIDEZ* dá para trocar o renderizador e a escala, e desligar opções.
- **Sem música no launcher** — confira a chave *Música do launcher* (cartão *OTIMIZAÇÕES & FLUIDEZ*) e o estado da ISO na coluna esquerda; veja em `saves\logs\launcher-*.log` a linha `[música]`.
- **Quero 60 FPS / 60 Hz+** — em *OTIMIZAÇÕES & FLUIDEZ*, troque **TAXA DE VÍDEO (60 Hz NATIVO)** para `NTSC 60 Hz nativo (59,94 Hz, +20%)` (o jogo passa a rodar no relógio de 60 Hz, ~20% mais rápido) e, se quiser tirar totalmente o limite, ligue **FPS sem limite** (o som fica fora de passo). O badge **FPS ALVO** mostra `60 FPS` ou `SEM LIMITE`.
- **"Runner não encontrado" / "Port não compilado — use a engrenagem"** — abra a engrenagem no topo e clique em **Preparar port (compilar da ISO)** (o `ps2run.exe` fica em `backend\build\native-10000bullets\`).
- **Reportar um problema** — pressione **F9** no jogo para gerar o relatório e anexe `saves\logs\ps2run_*.log` e o `saves\logs\launcher-*.log` correspondente.

---

## Autoteste (selftest)

O launcher tem um autoteste sem interface gráfica:

```powershell
.\BulletsRecomp.exe --selftest --report selftest-report.txt
# opcional: --config <caminho do launcher.ini a testar>
```

Ele exercita 23 verificações: normalização de texto e formatação de bytes, aspas de argumentos, serial do BOOT2, leitura/gravação/sanitização do `launcher.ini` (roundtrip incluindo `[mods] ammo50..fixed_aim`/`[launch] hd_remaster`, padrões, arquivo legado 0.1.0, valores inválidos e as chaves novas `video.rate` / `launch.unlock_fps` / `hd_remaster`), preservação do `keys.ini`, resolução de caminhos, plano de execução (argumentos e variáveis de ambiente: carregamento rápido, modo PC, packs de textura (PS2_TEX_PACK), pontos de habilidade, os **8 mods** `PS2_AMMO50`/`PS2_AMMO500`/`PS2_FAST_RELOAD`/`PS2_SLOW_GAGE_DRAIN`/`PS2_FAST_GAGE_FILL`/`PS2_LOW_DAMAGE`/`PS2_FAST_SHOOT`/`PS2_FIXED_AIM` só quando ligados, `--run-ahead`, **`--ntsc`**, **`PS2_NO_LIMIT=1`**, `PS2_HD_REMASTER=1`, `PS2_DISC_PATCH`, `PS2_VOICE_PACK` (vazio sem WAVs em `pack\vozes`; igual a `pack\vozes` com WAVs, junto ou não do TTS) e `PS2_TTS_PACK` (vazio sem WAVs em `pack\tts`; igual a `pack\tts` com WAVs), `--patches` e **sem `--language`**), comando de compilação, timestamp, validação de ISO inválida e da ISO real, detecção de ISO, **mempatch PC** (80 blocos iguais à referência), **packs de textura** (72 PNGs próprios de `pack\ptbr` sempre aplicados, 4 de `pack\xbox` quando o chip está ligado — sobrescrevendo o pt-BR nos 4 nomes de prompt em comum —, sem vazar Xbox com o chip desligado, com re-sincronização de arquivo alterado e remoção de PNG obsoleto), **música VDS** (20 streams, cache e faixa 3 "Junk! Junk! Junk!" decodificada, com checagem de amostras no limite < 0,05%, RMS entre 0,03 e 0,5 e **correlação L/R > 0,7** — que denuncia interleave errado), comparação de versões, consulta ao GitHub, presença dos scripts/backend/runner e o `ProcessRunner`.

Saída: linhas `PASS`/`FAIL` e `RESULT N passed, M failed, S skipped`; código de saída 0 se tudo passou, 1 caso contrário. No projeto completo (com backend e ISO e GitHub respondendo): **23 passed, 0 failed, 0 skipped**; se o GitHub recusar a consulta anônima (HTTP 403, como nesta rodada), `github-update` vira `SKIP` e o resultado é **22 passed, 0 failed, 1 skipped**. Num release recém-extraído, sem backend/ISO, o autoteste passa com `SKIP` nos itens que dependem deles (`projeto` informa que o backend será baixado pelo **Preparar port**; `mempatch-pc`, `musica-vds` e `runner-presente` podem aparecer como `SKIP`) — nenhum `FAIL`. Sem rede, `github-update` vira `SKIP`.

---

## Aviso legal e licenças

- **10.000 Bullets** é marca e obra de seus respectivos detentores (© Taito Corp. 2005). Este repositório **não contém** a ISO, arquivos do jogo, código recompilado do jogo, áudio do jogo nem executáveis derivados do jogo. O `ps2run.exe`, o código em `backend\generated\` e os arquivos em `saves\music\` são gerados localmente a partir da ISO do usuário e não devem ser redistribuídos.
- **Arte do herói**: `launcher\art\hero_source.jpg` é a ilustração promocional de 10.000 Bullets com o selo "PC RECOMPILATION v1.0" fornecida pelo autor do projeto; `hero.png` (768×1016) é apenas uma composição dessa arte para o pôster do launcher (arte inteira no quadro, margens escuras lisas e base em degradê) gerada por `scripts\make-hero.ps1`. Os direitos da ilustração são da Taito Corp. / de seus autores; se for redistribuir o projeto publicamente, substitua `hero_source.jpg`/`hero.png` por arte própria ou remova-as (o launcher funciona sem a arte, só com o fundo escuro).
- **Pack de textura pt-BR**: os 72 PNGs em `pack\ptbr\` são arte própria (banners, HUD, ícones, menus, mapa, avisos, telas de título/opções/controles/save-load/preparo, pausa, resultado e os 4 cards de destino em HD 4×) desenhada por `scripts\make-ptbr-pack.py` e `scripts\art\paint_*.py` (arte dos cards), sem recortes ou cópias das texturas do jogo.
- **Pack de botões Xbox**: os 4 PNGs em `pack\xbox\` são desenhos próprios (barras de prompt e molduras de janela com os botões Xbox) gerados por `scripts\make-xbox-pack.ps1`, sem recortes de assets do jogo.
- **Pack de dublagem TTS (`pack\tts`)**: os WAVs são gerados localmente com as vozes pt-BR instaladas no Windows (TTS do próprio sistema; textos a partir das traduções próprias em `scripts\tts\falas_ptbr.json`); não são distribuídos no repositório nem no zip.
- **Gravações de dubladores (`gravacoes\`, `pack\vozes\`)**: os WAVs são fornecidos/gravados localmente pelo usuário; o repositório não distribui nenhuma gravação (o `.gitignore` exclui as duas pastas e o zip não as inclui). O importador e o estúdio de gravação em `scripts\dub\` (`importar_gravacoes.py`, `estudio.html`, `importar-gravacoes.ps1`) são código original do projeto; a página gerada em `gravacoes\ESTUDIO.html` usa apenas APIs locais do navegador e não envia dados para nenhum servidor.
- **Backend**: [exoteric33/ps2-native-recomp](https://github.com/exoteric33/ps2-native-recomp) — licença **GPL-3.0** (com componentes sob outras licenças indicadas em `LICENSE-MIT.txt` e `NOTICE.txt` do próprio repositório), incluindo o renderer PCSX2 GS derivado do PCSX2 (GPL-3.0). O backend é baixado à parte pelo `scripts\setup-backend.ps1` e não é redistribuído aqui. Os patches em `patches/` são alterações sobre esse backend GPL-3.0.
- **FFmpeg**: o player nativo de filmes usa o build **LGPL shared** do FFmpeg para Windows x64 (4 DLLs em `backend\third_party\ffmpeg\bin`), baixado à parte pelo `scripts\setup-ffmpeg.ps1` a partir de [BtbN/FFmpeg-Builds](https://github.com/BtbN/FFmpeg-Builds); o repositório não redistribui o FFmpeg nem suas DLLs. O texto da licença LGPL acompanha o prefixo baixado (`LICENSE.txt`).
- **Launcher e scripts deste repositório**: código original em C++20/PowerShell. Nenhuma licença própria foi definida pelo autor até o momento.
- Use apenas com uma cópia do disco que você possui legalmente.

---

## Créditos

- **ps2nr / ps2-native-recomp** — exoteric33 e contribuidores (tradução estática EE/VU, runtime, renderer clássico, pipeline `port.sh`, toolchain portátil).
- **PCSX2** — renderer GS alternativo embutido no backend.
- **BulletsRecomp** — launcher Win32, patches, scripts de build, autoteste e documentação.
