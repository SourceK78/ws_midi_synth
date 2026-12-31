# Redline Relay

176 BPM・ホ短調・約67秒。 [MIDI](../samples/Redline_Relay_MULTI.mid) と [波形CSV](../samples/Redline.csv) を使用します。

1. [転送手順](Guide.md#20音色を実機に転送する)に沿ってWave EditorでRedline.csvを開き、20音色を転送します。元のCSVは手元に残してください。標準音色は [user_bank.csv](../wave_editor/user_bank.csv) で復元できます。
2. MULTIで各PARTのミュートを解除し、ADSR OFF、GAIN 100%に設定します。
3. PARTごとにタブからX3 → A → Y3でUSERバンクを開き、X1 / X3で選んでAで確定します。

| PART | 波形 | 役割 | 推奨PAN |
|---|---|---|---|
| 1 | 16 BLAZE | リードギター | L20 |
| 2 | 17 TWIN5 | 第2・第3倍音で完全5度を重ねたリズムギター | R30 |
| 3 | 18 GRIT | ベース | C |
| 4 | NOISE | ドラム。PART 4を選びY4を1～2回押す | C |

4. 最上位のREADMEがあるフォルダで仮想環境を有効にし、次を実行します。COMポートを選んでEnterで開始、Qで停止します。

~~~bat
player\play_redline.cmd
~~~

約33秒でブレイク、約38秒からギターソロ、約49秒で最後のサビに入ります。

## 演奏表現と通信

PART 1の長音36か所でCC1によるビブラートとCC11による減衰を重ねます。起動用CMDは --vibrato と --live-expression を有効にし、--byte-ms 2 で送信バイトに間隔を設けます。実機のADSRはOFFにしてください。

音が途切れた場合は演奏前後のMIDI MONITORでOVERRUNの増加数を比較してください。演奏中にBを押すと全音停止します。
