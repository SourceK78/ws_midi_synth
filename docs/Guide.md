# WS MIDI SYNTH Ver.1.0 操作ガイド

[READMEに戻る](../README.md)

コマンドはすべて配布フォルダの最上位で実行します。

## プロジェクト概要

WS MIDI SYNTHは、ワンダースワンの内蔵音源をMIDIコントローラーで演奏するためのWonderWitch用シンセサイザーです。  
PCで受け取ったMIDI信号をExtFriend経由で本体に送り、最大4つの音源で演奏します。ウィンドシンセサイザーの息の強さ（CC2）による音量調整や、MIDIファイルの再生にも対応しています。

![PART 3のサステインを編集中の操作画面](../assets/ws_midi_synth_edit.png)

## コントローラーの種類と演奏モード

| 入力 | 演奏例 | 本体のMODE | PC側の起動コマンド |
|---|---|---|---|
| MIDIコントローラー | 単音でメロディーを演奏する | LEGATO / MONO / UNISON | `python player\ws_engine.py` |
| ウィンドシンセサイザー | 息の強さに合わせて4音色を重ねる | LAYER（初期値） | [player\play_layer.cmd](../player/play_layer.cmd) |
| MIDIキーボード（MPK mini 3など） | 同じ音色で最大4音の和音を弾く | POLY | [player\play_keyboard.cmd](../player/play_keyboard.cmd) |
| MIDIファイル | 付属曲 [Lantern Run](../samples/Lantern_Run_MULTI.mid) を4パートで再生する | MULTI | [player\play_lantern.cmd](../player/play_lantern.cmd) |

## 必要な機材と接続

- ワンダースワン本体、WonderWitch、ExtFriend
- Windows PC、Python 3（venv、pipを含む）
- リアルタイム演奏用のMIDIコントローラー（付属曲の再生時は不要）

~~~text
ウィンドシンセサイザー / MIDIキーボード → PC → ExtFriend → ワンダースワン
MIDIファイル             ↗      9600bps     (ws_midi_synth.fx)
~~~

WonderWitchに転送するファイルは [ws_midi_synth.fx](../ws_midi_synth.fx) だけです。展開後のフォルダ構成を維持してください。

## PC環境の準備

### 初回セットアップ

Windowsのコマンドプロンプトで、最上位のREADMEがあるフォルダを開きます。以下を順番に実行すると、フォルダ内に仮想環境を作成し、[必要なライブラリ](../requirements.txt)をインストールできます。

~~~bat
python -m venv .venv
.venv\Scripts\activate.bat
python -m pip install -r requirements.txt
~~~

既存の仮想環境を使う場合は、その環境を有効化して最後の行だけ実行します。

### 2回目以降

新しいコマンドプロンプトを開いたら、同じフォルダで仮想環境を有効化します。

~~~bat
.venv\Scripts\activate.bat
~~~

各cmdは現在の環境の python を使います。エクスプローラーからダブルクリックすると、コマンドプロンプトで有効にした仮想環境は引き継がれません。

## 演奏方法

[モードの違い](#演奏モードの選び方) · [音色選択](#内蔵音色の選び方) · [設定の初期化](#設定の初期化) · [ビルド](#wonderwitch版のビルド)

### MIDIコントローラーで単音を演奏する（LEGATO / MONO）

**LEGATOとMONOは同じコマンドで演奏できます。** 音のつなぎ方はワンダースワン本体のMODEで切り替えます。

1. ExtFriendを接続し、本体で `ws_midi_synth.fx` を起動します。PARTタブからX1でMODEへ移動し、X2またはX4で **LEGATO**（音をつなぐ）か **MONO**（毎回アタックを付ける）を選びます。
2. EWI SoloやMIDIキーボードの送信チャンネルをCH1に設定します。
3. 最上位のREADMEがあるフォルダで仮想環境を有効にし、コマンドプロンプトで次のコマンドを実行します。

~~~bat
python player\ws_engine.py
~~~

4. `MIDI input` の一覧で使用する機器の左にある番号を入力し、Enterを押します。入力が1つでも選択が必要です。
5. `ExtFriend COM` の一覧でも同様に番号を選び、開始案内でEnterを押します。`Ready.` が表示されたら演奏できます。

同じ入力機器でLEGATOとMONOを聴き比べるときは、PC側を起動したまま本体のMODEを変更できます。切り替え時には発音中の音が止まります。

### 和音を弾く・音に厚みを付ける・パートを弾き分ける（POLY / UNISON / MULTI）

次の3通りも、上の手順と同じく `python player\ws_engine.py` で演奏できます。付属の起動ファイルを使う場合は次のコマンドを実行します。

~~~bat
player\play_keyboard.cmd
~~~

| 演奏したい内容 | 本体のMODE | 楽器の送信チャンネル |
|---|---|---|
| 同じ音色で最大4音の和音を弾く | POLY | CH1 |
| 音程を少しずらした2音を重ねる | UNISON | CH1 |
| 1つのMIDI入力から4パートを弾き分ける | MULTI | CH1～4がそれぞれPART 1～4に対応 |

### ウィンドシンセサイザーで音色を重ねる（LAYER）

本体を **LAYER**、楽器をCH1に設定します。息の強さ（CC2）を送りながら発音を優先する送信設定です。起動後は通常演奏と同じ手順でMIDI入力とCOMポートを選びます。

~~~bat
python player\ws_engine.py --layer
~~~

`player\play_layer.cmd` でも同じ設定で起動できます。`--layer` はPC側の送信処理を切り替えるオプションです。本体のMODEは手動で選びます。

LAYERで音が途切れる場合は、本体を再起動し、PCで player\play_layer.cmd を起動してください。PCに LAYER byte_ms=2 と表示されることを確認します。通常送信の LIVE から切り替える場合は、一度Qで送信を止めます。通常送信でもEWIを含む名前の入力は標準で2ms間隔を使います。

Bで表示するOVERRUNは起動からの全モード累計です。演奏前後の差で確認してください。増加が続くときは、送信を停止して player\play_layer.cmd --byte-ms 3 で再試行できます。

### 付属曲を再生する（MULTI）

本体を **MULTI** にして、仮想環境を有効にしたコマンドプロンプトで聴きたい曲のコマンドを実行します。ExtFriendのCOMポートを選び、開始案内でEnterを押します。楽器の接続は不要です。

| 曲名 | 曲調 | 長さ | コマンド |
|---|---|---|---|
| [Lantern Run](../samples/Lantern_Run_MULTI.mid) | 1パートずつ加わるフィールド曲 | 43秒 | `player\play_lantern.cmd` |
| [Ion Breaker](../samples/Ion_Breaker_MULTI.mid) | 高速の分散和音とベースで進むシューティング曲 | 60秒 | `player\play_ion.cmd` |
| [Ember Duel](../samples/Ember_Duel_MULTI.mid) | PART 4のノイズでドラムを鳴らすRPG戦闘曲（168 BPM） | 63秒 | `player\play_ember.cmd` |
| [Stillwater – Afterglow](../samples/Stillwater_Afterglow_MULTI.mid) | ビブラートと減衰を生かした6/8拍子 | 77秒 | `player\play_afterglow.cmd` |

**Stillwater – Afterglow** は [ws_play.py](../player/ws_play.py) でピッチベンドと音量の変化を再現します。起動用CMDが各音の発音前と演奏中にCC2を送り、送信間隔を7.5ms以上に調整します。

[Redline Relay](Redline_Relay.md)（176 BPM）は [Redline.csv](../samples/Redline.csv) の転送後、`player\play_redline.cmd` で再生します。専用のパート設定は曲別ガイドを参照してください。

上表の4曲はCH1～4を使用します。PART 1～3はSINE、SQUARE、TRIです。**Ember DuelではPART 4を選び、Y4でNOISEに切り替えてください。** ADSR OFF、GAIN 100%を推奨します。約30秒でノイズだけのドラムソロが入ります。他の曲を演奏するときはPART 4をY4でSAWに戻してください。音が欠ける場合は4パートのミュート状態も確認してください。

### 手持ちのMIDIファイルを再生する（POLY / MULTI）

`song.mid` は実際のファイル名に、`--channels` は曲で使用するMIDIチャンネル番号に置き換えます。本体のMODEと `--mode` を合わせてください。

**POLY** でCH1の和音を同じ音色で再生する場合

~~~bat
python player\ws_play.py "song.mid" --mode poly --channels 1
~~~

**MULTI** でCH1～4を別々のパートで再生する場合

~~~bat
python player\ws_play.py "song.mid" --mode multi --channels 1,2,3,4
~~~

#### ファイル再生の追加オプション

| オプション | 用途 |
|---|---|
| `--dry-run` | COMポートを開かず、ノート数・音域外・推定待ち時間を確認 |
| `--byte-ms 2` | 送信バイトの間隔を約2msに調整。OVERRUNが出る場合の比較用 |
| `--speed 0.9` | 再生速度を90%に変更 |
| `--pitch-bend` | MULTIでピッチベンドを各PARTに送信 |
| `--direct-expression` | MULTIの各CHが単音の曲向け。発音前とCC7・CC11の変化時にCC2を送信。ペダルは無視し、--live-expressionとは併用不可 |
| `--gap-ms 7.5` | MIDIメッセージ間に最低7.5msの間隔を設定 |
| `--vibrato` | MULTIでCC1を実機のビブラートに反映 |
| `--live-expression` | MULTIで発音中のCC11をCC2に変換。音の終了時に解除 |

### 演奏を終了する

PCのQで送信を停止します。別のコマンドに切り替えるときも、先に送信を停止してください。本体のSTARTで設定を保存して終了します。

### PC側のプログラム

| ファイル | 役割 |
|---|---|
| [ws_engine.py](../player/ws_engine.py) | 楽器のノート、息の強さ、ピッチベンドなどを受け取り、ExtFriendへ送信します。MIDIファイル再生でも使う通信処理を含みます。 |
| [ws_play.py](../player/ws_play.py) | MIDIファイルを読み込み、各音を本体の音源に割り当て、ws_engine.py の通信処理で送信します。 |

付属曲だけを再生する場合も両方のファイルが必要です。演奏後に作成される .log は診断用です。

## 設定の保存と復元

本体のSTARTで終了すると、WonderWitchの `/ram0/wsmidi` に現在の設定を1セット保存します。次回の起動時に自動で読み込みます。保存が終わりメニューに戻るまで電源を切らないでください。PC側のQだけでは本体の設定は保存されません。

- 保存対象はMODE、選択中のPART、波形、ミュート、ADSRの値とON/OFF、LAYERのMix、GUARD、PAN、WIDTH、GAINです。別のモードで編集した設定も保持します。
- 初回や保存データが不正な場合は初期設定（LAYER）で起動します。音が出ない場合は、復元されたMODEとミュートを確認してください。
- SAVE FAILEDが表示された場合はAで終了し、ram0の空き容量を確認してください。

## 内蔵音色の選び方

PARTタブから **X3を1回** 押してWAVEを選び、**X4で前、X2で次** の音色に切り替えます。長押しで連続して移動できます。MULTIとLAYERでは先にPARTを選びます。MODEから直接移動する場合は、MULTIとLAYERではX3を2回、それ以外では1回押します。

![LAYERでREEDを選択した画面](../assets/reed.png)

| 番号 | 音色 | 番号 | 音色 |
|---|---|---|---|
| 00 | SINE | 08 | BRASS |
| 01 | SQUARE | 09 | STRING |
| 02 | TRI | 10 | BELL |
| 03 | SAW | 11 | BASS |
| 04 | PULSE | 12 | GLASS |
| 05 | ORGAN | 13 | CHOIR |
| 06 | FLUTE | 14 | METAL |
| 07 | REED | 15 | CHIP |

番号は選択順です。Y1～Y4で00～03に直接戻れます。PART 4のNOISEはY4で切り替え、WAVEで前後に移動すると解除されます。

音色ごとの立ち上がりや余韻を聴き比べるには、MONOでADSRをONにして同じ音を吹いてみてください。LAYERでは波形を変えても各PARTのADSRを維持します。

## WAVE BANKで試奏する

WAVEを選択して **A** を押すと、24音色を8音色ずつ表示します。MIDI入力は続くので、同じフレーズを吹きながら聴き比べられます。自動で試聴音は鳴りません。

![USERバンク](../assets/bank.png)

| 操作 | 動作 |
|---|---|
| X1 / X3 | 前 / 次の音色 |
| X4 / X2 | 前 / 次のバンク |
| Y1 / Y2 / Y3 | 00～07 / 08～15 / 16～23に直接移動 |
| A | 選択を確定して演奏画面に戻る |
| B | 開く前の音色に戻す。PART 4のNOISEも復元 |

NOISEから開いた場合は一時的にSAWに切り替わります。保存終了するには、先にAかBで一覧を閉じてからSTARTを押してください。

### PCで波形を描く（Wave Editor）

画面右下の **English / 日本語** で表示言語を切り替えられます。次回起動時も選択を保持します。

**English UI** — Click **English** in the lower-right corner of Wave Editor. Click **日本語** to switch back.

Windowsで [wave_editor.cmd](../wave_editor/wave_editor.cmd) を起動します。コマンドからは最上位のREADMEがあるフォルダで次を実行します。

~~~powershell
python wave_editor\wave_editor.py
~~~

編集と試聴にはTkinterを含むWindows版Python 3を使います。追加のpipパッケージや実機接続は不要です。FX生成には下記のSDKとLSI C-86が必要です。

左のタブは実機と同じ **00-07 / 08-15 / 16-23** です。00～03のFIX表示は読み取り専用です。試聴とコピーができ、04～23へ貼り付けて編集できます。CSVと実機転送の対象は04～23の20枠です。

1. 04～23から編集先を選び、上部の音色名を半角英数字1～8文字で入力します。重複とSINE、SQUARE、TRI、SAW、NOISEは使えません。
2. グリッド上で左ドラッグして1周期を描きます。横は32点、縦は0～15です。SHAPEは現在の波形を基本波形で置き換えます。コピーと貼付は波形だけが対象です。Ctrl+Zで操作を戻せます。
3. PCの音量を下げてからC2～C6で約1秒間の音を確認します。SpaceでもC4を試聴できます（音色名の入力中を除く）。ADSR、GAIN、実機の出力特性は含まない参考音です。
4. **名前を付けて保存** で20枠まとめて別のCSVへ保存します。同梱の user_bank.csv は保護されます。次回は **CSVを開く** で作業を再開します。
5. 下記の手順で **実機へ転送** します。別のFXとして持ち運びたい場合は **FXを生成** も使えます。

### 20音色を実機に転送する

![WAVE TRANSFER](../assets/waiting.png)

**初回だけ** 同梱の [ws_midi_synth.fx](../ws_midi_synth.fx) をWonderWitchへ転送します。次回からはExtFriendとWave Editorだけで音色を更新できます。PC側には requirements.txt のpyserialが必要です。

1. PCの演奏をQで止め、TransMagicなどCOMを使用するソフトを閉じます。
2. 実機の演奏画面で **B → A** と押し、WAVE TRANSFERの **WAITING** を確認します。
3. Wave EditorでCSVを開くか波形を編集し、**実機へ転送** からExtFriendのCOMを選びます。**20音色を転送** を押すと、画面上の04～23の名前と波形をすべて置き換えます。未保存の編集も含みます。
4. 実機の **SAVED** を確認してBで演奏画面へ戻ります。PARTタブからX3 → Aで波形を選びます。MIDI送信はPCの転送完了後に再開してください。

| 実機表示 | 対応 |
|---|---|
| WAITING | 接続要求を待っています。PCでCOMと転送先を確認します。 |
| RECEIVING | 受信中です。ケーブルと電源はそのままにします。 |
| DATA ERROR | データ破損や通信中断です。Aで待機に戻して再送します。 |
| SAVE ERROR | ram0の空き容量を確認します。Aで再試行できます。 |
| SAVED | 書き込みと読み戻しが完了しました。PCの応答待ちが切れた場合も実機表示を優先します。 |

転送は一方向です。実機からPCへの読み出し機能はありません。保存したい編集はCSVにも残してください。00～03は固定で、PART 4のNOISE、各スロットのADSR、PANは転送で変わりません。

保存はSTARTを待たずに行います。FXに組み込んだ20音色の内容から識別番号を作り、ram0の wbXXXXa / wbXXXXb に交互に保存します（各4ブロック、最大2ファイル）。起動時に有効な新しい方を読みます。通常の設定初期化では転送音色を保持します。標準に戻すには [user_bank.csv](../wave_editor/user_bank.csv) を開いて再転送します。CSVを変えてFXを生成した場合、組み込み音色が異なるため別の保存先になります。

### SDKでFXに組み込む場合

既存のFXを上書きできないときは、wave_editor\custom 内の bank_ で始まる新しいフォルダに保存します。画面またはコマンドの出力に表示されたパスのFXを転送してください。通常、管理者権限は不要です。転送ソフトで前のFXを開いている場合は、閉じてから再生成すると通常の保存先に戻せます。

### SoundFont 2から波形を取り込む

1. Wave Editorで変更するUSER枠を選び、**SF2取込** から非圧縮の .sf2 ファイルを開きます。
2. 収録サンプル名で検索します。GeneralUser.sf2 では Alto Sax-G4 などを試せます。表示されるのはプリセットを構成する個々のサンプルです。
3. 変換後 C4 で試聴します。通常は自動で、音が細い、あるいは濁るときは半周期・2周期も比較してください。
4. **波形を取り込む** で32点の波形だけを置き換えます。音色名は手動で編集してください。Ctrl+Zで戻せます。CSV保存とFX生成は通常の編集と共通です。

ループ区間（利用できない場合はサンプル中央）から周期を推定し、倍音を制限して4bitに変換します。元の音の立ち上がり、時間変化、音域ごとの切替、フィルターやADSRは含みません。打楽器やノイズなど周期が不明瞭な素材には不向きです。無音は取り込めません。SF3は対象外です。

### USERの波形を差し替える

同梱FXには16 MIST、17 HOLLOW、18 SPARK、19 PLUCK、20 VELVET、21 BUZZ、22 CHIME、23 AURORAが入っています。まずはそのまま使えます。

1. [user_bank.csv](../wave_editor/user_bank.csv) をコピーし、例えば my_bank.csv として編集します。先頭行と20行の順番を維持してください。
2. 各行は重複しない英数字1～8文字の音色名（SINE、SQUARE、TRI、SAW、NOISEは予約名）と、1周期32点の波形です。各点は0～15の整数で、全点同じ値は使えません。中心は7～8付近です。
3. PythonとWonderWitch SDK、LSI C-86を用意して、最上位のREADMEのフォルダから次を実行します。SDKは C:\WWitch またはPATHから探します。

~~~powershell
python wave_editor\build_bank.py wave_editor\my_bank.csv
~~~

4. 正常終了したら wave_editor\custom\ws_midi_synth.fx を転送します。引数を省くと同梱CSVを使用します。トップフォルダのFXとsrcの標準波形は変更しません。

この方法では波形をFXに組み込みます。保存した音色番号とADSRはスロットに紐づくため、同じ番号の波形を差し替えると、既存の設定で新しい音色が鳴ります。同じ組み込み波形のFXで転送済みデータがある場合はそちらを優先します。

## PART 4のノイズ音源

MULTIとLAYERでは、本体の第4音源をノイズに切り替えられます。PART 4を選び、右上の波形表示が **NOISE** になるまでY4を押します。SAWからは1回、ほかの通常波形からは2回です。もう一度Y4を押すとSAWに戻ります。Y1～Y3でほかの波形にも直接戻せます。

![MULTIでPART 4にNOISEを設定](../assets/noise.png)

- MULTIではMIDI CH4の短いノートで打楽器を鳴らせます。低いノートでは粗く、高いノートでは細かく明るいノイズになります。ノート番号はノイズの更新速度を決めます。ドラムキットの楽器番号には対応しません。
- LAYERではほかのパートと一緒にCH1で鳴ります。息の音を足すには、PART 4のMixを低くして試してください。
- PAN、GAIN、GUARD、ミュートは通常どおり有効です。MULTIでADSRを使う場合、NOISEとSAWは同じADSR設定を使います。LAYERではPART 4のADSRを使います。
- 初期状態ではSAWです。STARTで終了するとMULTIとLAYERの選択を別々に保存します。ほかの曲でPART 4を旋律に戻すときは波形を確認してください。

## PANとモード別の初期値

PARTタブから **X1を3回** 押すとPAN（UNISONではWIDTH）を選べます。X4で左、X2で右に10ずつ動かします。中央のCを含めてL100～R100の21段階です。MULTIとLAYERは先にタブでPARTを選んでください。

![LAYERのPART 2を左に配置](../assets/pan.png)

| MODE | 初期値 | 設定範囲 |
|---|---|---|
| LEGATO | C | このモードの単音 |
| MONO | C | このモードの単音 |
| POLY | C | 和音全体 |
| MULTI | C / C / L40 / R40 | PART 1～4。主旋律とベースを中央に、伴奏を左右に配置 |
| UNISON | WIDTH 50% | 2音を左右対称に配置。0%で中央、100%で左右に分離 |
| LAYER | C / L70 / R70 / C | PART 1～4。サイン波を中央に、矩形波と三角波を左右に配置 |

中央では音量を31段階で調整できます。左右に振ると反対側の音量を下げるため、モノラルの本体スピーカーでは小さく聞こえることがあります。定位はExtFriendのステレオ録音で確認できます。

## 設定の初期化

1. BでMIDI MONITORを開きます。
2. Y1とY4を同時に約2秒間押し続けます。途中で片方を離すと長押しをやり直せます。
3. 確認画面で **A** を押すと、全モード・全パートの設定が初期値に戻り、LAYERのPART 1が開きます。**B** で変更せずにMIDI MONITORに戻ります。
4. 初期化後も通常どおり、STARTで終了すると保存されます。

![全設定の初期化確認画面](../assets/reset.png)

## 音量の調整

本体スピーカーの出力は全モードで **SPK 1固定** です。本体のSOUNDボタンでも音量を調整できます。

タブから **X1を2回** 押すと右側のノブがGAINに切り替わります。X2で上げ、X4で下げます。全モード共通で、STARTで終了すると保存されます。

GAINは本体とExtFriendの両方に効きます。初期値は150%で、50～200%の範囲を10ポイントずつ調整できます。強く吹いたときに強弱がつきにくい場合はGAINを下げてください。

## エンベロープの調整幅

A・D・Rは約13.3msを1カウントとし、短い時間は細かく、長い時間は大きな刻みで調整できる20段階です。画面にはミリ秒に換算して表示します。

| 段階 | 表示値（ms） |
|---|---|
| 1～10 | 0、13、27、40、53、80、107、133、160、200 |
| 11～20 | 253、307、400、507、600、747、1000、1253、1507、2000 |

Sは持続中の音量を0～100%の範囲で5ポイントずつ調整します。GUARDは発音・消音時のクリック音を抑える共通設定で、0、3、6、12msから選べます。

## パネルの読み方

- 最上段は「WS MIDI SYNTH」と全パート共通のMODEです。タブからX1でMODEを選び、X4 / X2で変更できます。モード変更時は全音停止します。
- 2段目の白いタブが選択中のパート。四角が有効、×がミュートです。
- 起動時の選択位置はタブです。X2で次のパート、X4で前のパート。LAYERとMULTIではAでそのパートをミュートします。WAVEではAで音色一覧を開き、それ以外ではAでADSRのON/OFFを切り替えます。
- X3でタブからWAVE、A、D、S、R、Guard、Mix（LAYERのみ）、PAN（UNISONではWIDTH）、GAIN、モードの順に移動し、X1で逆に移動します。
- X2で値を増やし、X4で減らします。長押しで連続変更できます。
- タブ以外でAを押すとADSRを切り替えます。グラフはOFFでも編集値を表示します。
- 折れ線はADSRの設定図です。息の実測値ではありません。横軸は各設定の段階に応じた表示で、0msは垂直です。
- Y1 サイン波、Y2 矩形波、Y3 三角波、Y4 ノコギリ波（MULTI・LAYERのPART 4では再度Y4でNOISE）。右側で波形を確認できます。
- MixはLAYERのパートごとの音量です。Guardはすべてのパートに共通するクリック抑制時間です。
- 演奏画面ではBで全音停止し、累計受信統計のスナップショットを表示します。再度Bで戻ります。エラー件数はOVERRUNです。
- フッターは現在選択している項目とボタンの役割を表示します。

## 演奏モードの選び方

**EWIでメロディーを吹くならLEGATO、音色を重ねるならLAYER、鍵盤で和音を弾くならPOLY** が出発点です。タブからX1でMODEに移動し、X4 / X2で切り替えます。変更時には全音が止まります。

| MODE | MIDI入力 | 同時に鳴らす音 | 演奏例 |
|---|---|---|---|
| LEGATO | CH1 | 1音 | 息を続けながら運指で音をつなぐ |
| MONO | CH1 | 1音 | 音が変わるたびに立ち上がりを聞かせるベース |
| POLY | CH1 | 同じ音色で最大4音 | 鍵盤でド・ミ・ソを同時に弾く |
| MULTI | CH1～4 | 各CHに1音ずつ | メロディー、ベース、伴奏2声を別々に鳴らす |
| UNISON | CH1 | 1音を2つの音源で重ねる | 同じ音色の音程を少しずらし、うねりを加える |
| LAYER | CH1 | 1音に最大4パートを重ねる | EWIで吹いた音に、短い立ち上がりと長く伸びる音を重ねる |

### LEGATOとMONOを吹き比べる

どちらも最後に押した音を優先します。違いは、**音をつないだときにADSRのアタックをやり直すか**です。

同じ波形でADSRをONにし、Attackを約100msに設定します。ドが十分に鳴ってから、息を切らずにレへ移ってみてください。鍵盤ならドを押したままレを押します。

- **LEGATO** は、発音中に別の音へ移ると、エンベロープの続きを使ってレを鳴らします。息の値（CC2）が正なら、ドのNote Offが先に届いても約8msだけ次の音を待ちます。同じ音の打ち直しでは再アタックします。
- **MONO** は、レのNote Onでアタックをやり直します。ドを押したままレを離してドに戻るときも、立ち上がりをもう一度聞けます。

ADSRがOFF、またはAttackが短いと差が分かりにくくなります。LEGATOに音程を滑らかに変化させるポルタメント機能はありません。

### POLYで編集できるのがPART 1だけなのはなぜ？

**PARTは音色を設定する単位で、同時に鳴らせる音の数とは別です。** POLYではPART 1で作った音色を、空いている音源に自動で割り当てます。ド・ミ・ソを順番に押さえたままにすると、3音は同じADSR設定を使い、それぞれ押した時点からアタックが始まります。残りの1音源でもう1音を足せます。

同じ音を打ち直すとその音源を再利用します。別の音には空き、リリース中の音源の順で割り当て、4音すべてを押さえた状態で5音目を弾くと、最も古い音を置き換えます。単音を送るEWIでドを吹くだけでは、自動で和音は付きません。

### MULTIとLAYERでのパートの使い分け

- **MULTI** はCH1→PART 1、CH2→PART 2、CH3→PART 3、CH4→PART 4の固定割り当てです。CH1だけに和音を送ると最後の1音だけが残ります。MIDIファイルで各声部を弾き分けるには、別々のCHに分けて送ります。
- **LAYER** はCH1のドを全パートがドで演奏します。音のつなぎ方はLEGATOと同じです。波形、ADSRの値とON/OFF、Mix、ミュートをパートごとに設定できます。同じ波形でも別々のADSRを使えます。
- **UNISON** は同じ波形とADSRの2音をわずかに違う音程で鳴らします。音程差による厚みがほしいときに使います。

**LAYERの音作り例**　PART 3と4をミュートし、PART 1と2のADSRをONにします。PART 1をサイン波、Sustain 100%にして音の芯を作ります。PART 2は三角波、短いAttackとDecay、Sustain 0%、Mix 20%にします。吹き始めだけ三角波が混ざり、伸ばすとサイン波が残ります。PART 2のタブでAを押して聴き比べてください。

### 設定が反映される範囲

| 設定 | LEGATO / MONO / POLY / UNISON | MULTI | LAYER |
|---|---|---|---|
| 編集できるタブ | PART 1 | PART 1～4 | PART 1～4 |
| ADSRの値 | 波形ごと | 波形ごと | パートごと |
| ADSRのON/OFF | 全体 | 全体 | パートごと |
| Mix | 100%固定 | 100%固定 | パートごと |
| PAN | モード別（UNISONはWIDTH） | パートごと | パートごと |
| パートのミュート | なし | パートごと | パートごと |

LAYER以外の5モードは波形別のADSR設定を共有します。たとえばMULTIのPART 1と2がどちらもサイン波なら、片方でAttackを変えると両方に反映されます。Guardは全モード共通です。

## WonderWitch版のビルド

演奏のみの場合は同梱の [ws_midi_synth.fx](../ws_midi_synth.fx) を転送してください。設定の保存先は `/ram0/wsmidi` です。

[ソース一式](../src/) には本体プログラム、音源エンジン、画面描画、設定保存、ビルド設定、PC用テストが含まれます。WonderWitch SDKとLSI C-86を C:\WWitch に導入した場合は、最上位のREADMEのあるフォルダからPowerShellで次のようにビルドできます。

~~~powershell
$env:Path = "C:\WWitch\bin;C:\WWitch\lsic86ww\bin;" + $env:Path
cd src
lcc86 -k-M -o ws_midi_synth.bin ws_midi_synth.c
mkfent ws_midi_synth.cf
~~~

生成先は `src\ws_midi_synth.fx` です。PCで画面と設定保存のテストを行う場合は、同じsrcフォルダでGCCを使います。

~~~powershell
gcc -std=c89 -O2 ws_midi_synth_test.c -o test.exe
.\test.exe
~~~

## 謝辞

音源制御の実装にあたり、Shaw02氏の [WonderSwan Total Sound Driver（WTD）](https://github.com/Shaw02/WTD) を参考にしました。
