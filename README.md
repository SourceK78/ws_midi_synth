# WS MIDI SYNTH Ver.1.0

ワンダースワンの内蔵音源を、MIDIキーボードやウィンドシンセサイザーから演奏するWonderWitch用シンセサイザーです。楽器がなくてもPCから付属の5曲を再生できます。

![WS MIDI SYNTHの演奏画面](assets/ws_midi_synth_edit.png)

[詳しい操作ガイド](docs/Guide.md) · [音色と波形編集](docs/Guide.md#wave-bankで試奏する) · [ソース](src/) · [ビルド手順](docs/Guide.md#wonderwitch版のビルド)

## 最初の1曲を鳴らす

ワンダースワン、WonderWitch、ExtFriend、Windows PC、Python 3を用意します。付属FXで演奏するだけならSDKは不要です。

1. ZIPを展開し、最上位の [ws_midi_synth.fx](ws_midi_synth.fx) をWonderWitchに転送します。転送後はCOMポートを使う転送ソフトを閉じます。
2. PCでこのREADMEのあるフォルダをコマンドプロンプトで開き、初回のみ次を実行します。

~~~bat
python -m venv .venv
.venv\Scripts\activate.bat
python -m pip install -r requirements.txt
~~~

3. ExtFriendを接続し、本体で起動します。PARTタブから **X1** でMODEに移動し、**X4 / X2** で **MULTI** を選択します。
4. 同じコマンドプロンプトで `player\play_lantern.cmd` を実行します。ExtFriendのCOMポートの一覧番号を入力し、開始案内でEnterを押します。

PCの **Q** で送信を止め、本体の **START** で設定を保存して終了します。次回からはコマンドプロンプトを開くたびに `.venv\Scripts\activate.bat` を実行します。既存の仮想環境も使えます。

## MIDIコントローラーで演奏する

本体でMODEを選び、PCで下表のコマンドを実行します。MIDI入力とCOMポートの順に一覧番号を選択し、Enterで開始します。MULTI以外の送信チャンネルはCH1です。

| 演奏スタイル | MODE | コマンド |
|---|---|---|
| 運指をつないで吹く | LEGATO | `python player\ws_engine.py` |
| 一音ずつアタックを付ける | MONO | `python player\ws_engine.py` |
| 同じ音色で最大4音の和音を弾く | POLY | `player\play_keyboard.cmd` |
| ずらした音程を重ねて厚みを出す | UNISON | `python player\ws_engine.py` |
| 1音に最大4つの音色を重ねる | LAYER | `player\play_layer.cmd` |
| CH1～4で各PARTを弾き分ける | MULTI | `python player\ws_engine.py` |

## サンプル曲

全曲MULTI、ADSR OFF、GAIN 100%を推奨します。Redline Relayを除く4曲はPART 1～3をSINE、SQUARE、TRIに設定してください。PART 4はY4でSAWとNOISEを切り替えます。

| 曲 | 特徴 | PART 4 | コマンド |
|---|---|---|---|
| Lantern Run | 楽器が順に加わるフィールド曲 | SAW | `player\play_lantern.cmd` |
| Ion Breaker | 高速アルペジオのシューティング曲 | SAW | `player\play_ion.cmd` |
| Ember Duel | ノイズドラムを使った戦闘曲 | NOISE | `player\play_ember.cmd` |
| Stillwater – Afterglow | ビブラートと減衰を生かした6/8拍子 | SAW | `player\play_afterglow.cmd` |
| [Redline Relay](docs/Redline_Relay.md) | 専用波形を使う176 BPMのロック | NOISE | `player\play_redline.cmd` |

**Redline Relay** は、先にWave Editorで [Redline.csv](samples/Redline.csv) を開き、実機に転送します。20枠を一括で置き換えるので、現在の音色を残す場合は元のCSVを保管してください。[パートごとの設定](docs/Redline_Relay.md)を確認してから再生します。標準音色には [user_bank.csv](wave_editor/user_bank.csv) の再送で戻せます。

手持ちのMIDIは次の例のファイル名とチャンネルを変更して再生できます。

~~~bat
python player\ws_play.py "song.mid" --mode multi --channels 1,2,3,4
python player\ws_play.py "song.mid" --mode poly --channels 1
~~~

## 音色を作る

![USERバンクと波形](assets/bank.png)

PARTタブから **X3 → A** で24音色の一覧を開きます。X1 / X3で音色、X4 / X2でバンクを選び、Aで確定、Bでキャンセルします。

画面右下の **English / 日本語** で表示言語を切り替えられます。次回起動時も選択を保持します。

**English UI** — Click **English** in the lower-right corner of Wave Editor. Click **日本語** to switch back.

**00～03は固定、04～23の20枠は編集可能です。** 同梱のFXを一度転送すれば、以後はSDKやFXの再生成なしで音色を変更できます。

1. 演奏をQで停止し、TransMagicを閉じます。実機で **B → A** を押して **WAITING** を確認します。
2. PCで `wave_editor\wave_editor.cmd` を起動し、波形を描くかCSVを開きます。SF2取込や試聴も可能です。
3. **実機へ転送** でExtFriendのCOMを選び、**20音色を転送** で全枠を更新します。
4. 実機に **SAVED** と表示されたらBで戻ります。次の起動時にも自動で復元されます。

元に戻すには [user_bank.csv](wave_editor/user_bank.csv) を再送します。[詳しい転送手順とエラー対応](docs/Guide.md#20音色を実機に転送する)

## 困ったとき

- **音が出ない**　MODE、MIDI入力、COMポート、PARTのミュートを確認します。COMポートを使う別の送信スクリプトも閉じます。
- **音が途切れる**　演奏前後にBでMIDI MONITORを開き、OVERRUNの増加を確認します。演奏中にBを押すと全音停止します。MIDIファイル再生は `--byte-ms 2` も試せます。
- **設定を戻したい**　MIDI MONITORでY1とY4を同時に長押しし、Aで全設定を初期化、Bでキャンセルします。
- **生成したFXが見つからない**　通常は `wave_editor\custom\ws_midi_synth.fx` に出力されます。上書きできない場合は画面に表示された別フォルダを確認してください。

## フォルダ構成

| フォルダ | 内容 |
|---|---|
| [assets](assets/) | READMEと操作ガイドの画面画像 |
| [docs](docs/) | [操作ガイド](docs/Guide.md)と[Redline Relayの設定](docs/Redline_Relay.md) |
| [player](player/) | MIDIコントローラー・ファイル再生用のPythonスクリプトと起動用CMD |
| [samples](samples/) | 5曲のMIDIとRedline Relay用の波形CSV |
| [src](src/) | WonderWitch用FXのソース、ビルド設定、テスト |
| [wave_editor](wave_editor/) | Wave Editor Ver.1.0、標準波形CSV、SF2取込、実機転送、FX生成 |

## リリースとライセンス

[リリース履歴・既知の注意点](CHANGELOG.md) · [MIT License](LICENSE) · [外部コンポーネントと配布条件](THIRD_PARTY_NOTICES.md)

本プロジェクトのソースコードとオリジナル素材はMITライセンスです。**同梱のFXとFXを含むZIPの再配布には、LSI C-86の生成物に関する条件も適用されます。** 詳細は上記の配布条件をご確認ください。

## 謝辞

音源制御はShaw02氏の [WonderSwan Total Sound Driver（WTD）](https://github.com/Shaw02/WTD) を参考にしました。
