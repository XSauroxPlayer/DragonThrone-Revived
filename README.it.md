# Dragon Throne Revived

*[Read in English](README.md)*

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/xsauroxplayer)

![La prima missione dei Wu](docs/screenshot.png)

**Dragon Throne: Battle of Red Cliffs** (Object Software, pubblicato da Strategy First nel 2002), il seguito
strategico in tempo reale di Fate of the Dragon (*I Tre Regni*), su Windows 10 e 11 in inglese, italiano, francese,
tedesco, spagnolo, polacco, russo o cinese tradizionale. Sul Windows di oggi il gioco si ferma ai controlli di
DirectX e del CD, Windows stesso chiede per lui i diritti di amministratore, le sue schermate DirectDraw a 16 bit da
640x480 a 1024x768 non sono più offerte e i suoi filmati Indeo 5 non hanno più il codec. Questo progetto gli dà un
suo `ddraw.dll`, che risolve tutto senza installare niente.

I file del gioco restano quelli originali. La correzione è una DLL accanto a loro, un piccolo launcher e un file di
impostazioni.

## Giocare

1. Scarica `DragonThrone-Revived.zip` dalla pagina [Releases](../../releases) e scompattalo.
2. Avvia `Dragon Throne\DragonThrone.exe` e scegli la lingua.

Non serve installare niente, montare immagini o avere il CD. Spunta "Don't ask again" per saltare la scelta;
`DragonThrone.exe --ask` la fa tornare.

Il gioco va in una finestra senza bordi a schermo intero. La sua immagine (800x600 nei menu, 1024x768 in battaglia, la
risoluzione più alta del gioco) è ingrandita fino al monitor con le proporzioni 4:3 originali e i pixel netti.
Alt+Invio passa a una finestra e viceversa. Tieni la cartella in un posto dove si può scrivere (non in Programmi):
impostazioni, progressi della campagna (`Default.sty`), salvataggi e quello che il gioco teneva nel registro restano
nella cartella.

## Cosa sistema

- **Lo schermo.** Il nuovo `ddraw.dll` implementa in software il DirectDraw che il gioco usa (IDirectDraw 1, 2 e 4,
  superfici a 16 bit). Disegna l'immagine con Direct3D 11 (GDI come riserva), ingrandita con un filtro bilineare
  netto, e riporta il mouse alle coordinate del gioco.
- **Diritti di amministratore.** Il database di compatibilità di Windows conosce `AdSanguo.exe` e gli applica un
  livello Windows XP che chiede l'elevazione, finge le versioni di Windows e DirectX e virtualizza il registro. L'exe
  è distribuito identico come `DragonThroneGame.exe`, così niente di tutto questo si applica: il gioco parte come un
  programma normale.
- **Controlli di DirectX e del CD.** Il gioco voleva esattamente DirectX 8.0 e cercava il disco in ogni unità.
  Entrambi sono saltati in memoria, solo per la build conosciuta di `AdSanguo.exe`, dopo aver controllato i byte
  originali.
- **Una finestra nera all'avvio.** Il gioco andava avanti solo mentre la sua finestra era quella attiva: avviato
  dietro un'altra finestra, aspettava per sempre. Ora gira sempre, anche quando si passa ad altre finestre.
- **I filmati.** Sono AVI Indeo 5 e Cinepak, che il gioco riproduceva con DirectShow dentro il suo schermo
  DirectDraw, cosa che oggi non funziona più. La DLL li riproduce da sé (Video for Windows con il codec Indeo 5
  `Ir50_32.dll`, registrato solo per il gioco), con l'audio e le loro proporzioni originali, ed Esc li salta come
  prima.
- **Velocità.** Il gioco disegna più veloce che può: i fotogrammi sono limitati a 60 al secondo (`fps` nelle
  impostazioni).
- **Menu muti.** La libreria audio del gioco regola il volume del CD audio con il vecchio mixer di Windows, fino a
  zero nel menu principale e all'inizio di una missione. Su Windows 10/11 quello è il volume dell'intero gioco nel
  mixer del volume. Ora quelle chiamate sono ignorate.
- **Registro.** Il gioco leggeva percorso d'installazione e lingua da `HKLM`. La DLL risponde da sé a quelle letture, e
  quello che il gioco scrive va in `[registry]` di `DragonThrone.ini`. Nel registro di Windows non viene scritto
  niente.
- **Lingue.** Il disco ha i testi in inglese e in cinese tradizionale (voci e filmati sono gli stessi). I testi in
  italiano, francese, tedesco, spagnolo, polacco e russo, con i font che servono a polacco e russo, vengono
  dall'edizione digitale di oggi del gioco, che usa gli stessi file. Sono tutti nella cartella e il launcher ne
  sceglie uno. La DLL dà al gioco l'edizione Strategy First, come fa l'edizione digitale: senza, il menu principale
  di ogni lingua tranne inglese e cinese mostrava il titolo cinese sopra il nastro "Battle of Red Cliffs". Come
  nell'edizione digitale, i testi spagnoli mostrano ń al posto di ñ (le lettere sono passate per la code page
  polacca, e il gioco disegna solo i caratteri elencati nelle sue tabelle dei testi).

## Impostazioni

`DragonThrone.ini`, accanto al gioco:

| Sezione | Chiave | Valori (predefinito per primo) | Effetto |
| --- | --- | --- | --- |
| `[game]` | `language` | `en`, `it`, `fr`, `de`, `es`, `pl`, `ru`, `zh` | la lingua (la scrive il launcher) |
| `[launcher]` | `ask` | `1`, `0` | il launcher chiede la lingua a ogni avvio |
| `[display]` | `mode` | `fullscreen`, `window` | fullscreen è una finestra senza bordi grande quanto il monitor |
| `[display]` | `filter` | `sharp`, `smooth`, `nearest` | ingrandimento: pixel netti e uniformi, bilineare, o semplice ripetizione dei pixel |
| `[display]` | `integer_scale` | `0`, `1` | ingrandisce solo per numeri interi (bordi neri) |
| `[display]` | `renderer` | `gpu`, `gdi` | Direct3D 11, o GDI se la scheda video dà problemi |
| `[display]` | `fps` | `60`, un numero, `0` | fotogrammi al secondo al massimo (0: nessun limite) |
| `[mouse]` | `capture` | `1`, `0` | a schermo intero, tiene il cursore dentro l'immagine mentre il gioco è in primo piano |
| `[debug]` | `log` | `1`, `0`, `2`, `3` | `ddraw_log.txt`: 0 niente, 1 avvio e problemi, 2 tutto, 3 anche i file aperti |

## Compilare

Servono Python 3, 7-Zip e Visual Studio 2022 con C++. Il gioco non è in questo
repository:

- `Dragon Throne PC.iso`: il disco americano (2002). `tools\build.py` lo scompatta con 7-Zip e i suoi cabinet
  InstallShield 6 con `tools\is6cab.py`. Vedi `NOTES.md` per cosa viene da dove.
- `deps\Ir50_32.dll`: il codec video Indeo 5.04, che molti giochi dell'epoca avevano sui loro dischi. Lo zip della
  release lo contiene, così il gioco funziona senza installare altro; la build si ferma se manca.
- `deps\epic\`: da una copia digitale installata del gioco (Epic Games Store). `text\`: i file `.tib`, `.txd` e
  `.txs` di italiano, francese, tedesco, spagnolo, polacco e russo dalla sua cartella `DATA`, con il nome in
  maiuscolo (`ITALIAN.TIB`...); `fonts-base\` e `fonts-russian\`: i tre file `.fnt` dentro i suoi
  `base.zoomplatform` e `russian.zoomplatform` (archivi zip). La build si ferma se ne manca uno.

```
powershell -ExecutionPolicy Bypass -File tools/make_dist.ps1
```

Esegue `build.bat` (la DLL e il launcher), poi `tools\build.py` (la cartella del gioco, come la lascia
l'installazione "Maximum"), e scrive `dist\Dragon Throne\` e `dist\DragonThrone-Revived.zip`. `python tools/build.py`
da solo prepara la cartella di prova `game\`. Impostazioni, progressi e log già presenti vengono conservati.

| Percorso | Contenuto |
| --- | --- |
| `wrapper\src\` | i sorgenti di `ddraw.dll` (C): `ddraw.c` DirectDraw; `surface.c` superfici e ritmo dei fotogrammi; `present.c` la finestra, la presentazione Direct3D 11 / GDI, il mouse; `game.c` patch, registro, lingue, Indeo 5; `video.c` il lettore dei filmati |
| `launcher\` | `DragonThrone.exe`, la scelta della lingua |
| `wrapper\DragonThrone.ini` | le impostazioni predefinite |
| `tools\` | `build.py`, `is6cab.py` (cabinet InstallShield 6), `make_dist.ps1`, `run_test.ps1` (prove automatiche), `stacks.py` (dove si trova un gioco in esecuzione), `sdb.py` (il database di compatibilità di Windows), `audio_meter.ps1` (quanto forte suona il gioco), `fn.py`, `flow.py`, `calls.py`, `disasm.py`, `xref.py` (lettura del codice decompilato), `ghidra\` script di esportazione |
| `NOTES.md` | come funzionano il gioco e il port, e le scoperte dietro ogni correzione (in inglese) |

## Prove

`tools\run_test.ps1` avvia il gioco in una finestra, preme tasti e clicca ai secondi indicati (clic nelle coordinate
del gioco; `-Mode` dà la dimensione del suo schermo), salva screenshot, lo chiude, controlla che niente sia stato
scritto nel registro o fuori dalla cartella e stampa il log:

```
pwsh -File tools/run_test.ps1 -Seconds 45 -Shots 3 -Language en -Events "4:Escape;6:Escape;8:Escape;13:click 400,358"
```

Non parte se `DragonThroneGame.exe` è già in esecuzione. I clic inviati muovono il cursore e i pulsanti del gioco
(`DT_TEST_INPUT=1`), così mouse e tastiera veri non vengono mai toccati, e la finestra di prova non prende mai il
fuoco. Variabili d'ambiente lette da `ddraw.dll`:

| Variabile | Effetto |
| --- | --- |
| `DT_LANGUAGE=en\|it\|fr\|de\|es\|pl\|ru\|zh` | lingua, sostituisce `[game] language` |
| `DT_FONTS=disc\|BASE\|RUSSIAN` | set di font (`DATA\`, `DATA\BASE\`, `DATA\RUSSIAN\`) al posto di quello della lingua |
| `DT_MODE=window\|fullscreen` | sostituisce `[display] mode` |
| `DT_CAPTURE=0\|1` | sostituisce `[mouse] capture` |
| `DT_LOG_LEVEL=n` | livello del log, sostituisce `[debug] log`; 2 aggiunge statistiche dello schermo ogni 2 s |
| `DT_LOG=percorso` | file di log al posto di `ddraw_log.txt` |
| `DT_SHOTS=n` | salva l'immagine mostrata ogni n secondi in `shots\` (BMP a 32 bit) |
| `DT_TEST_INPUT=1` | il mouse del gioco segue solo i messaggi inviati, e la sua finestra non viene mai attivata (prove) |

## Licenza

Il codice di questo repository è sotto [licenza MIT](LICENSE). Dragon Throne e i suoi dati appartengono ai rispettivi
titolari dei diritti.

## Supporto

Questo progetto è gratuito. Se ti è utile, puoi [offrirmi un caffè su Ko-fi](https://ko-fi.com/xsauroxplayer).
