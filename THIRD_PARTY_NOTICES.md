# ライセンスの適用範囲と外部コンポーネント

## プロジェクトの制作物

[MIT License](LICENSE) は本プロジェクトのオリジナルのソースコード、ドキュメント、画面画像、サンプルMIDI、同梱の波形データに適用します。これらを複製または再配布するときは著作権表示と許諾文を保持してください。

## 実行ファイルの配布条件

同梱の ws_midi_synth.fx は WonderWitch SDK と LSI C-86 for WonderWitch を使用して作成しています。FXの再配布にはツール側の条件も適用されます。

- 本プロジェクトはFXを無償で配布します。LSI C-86 for WonderWitch の「ソフトウェア使用許諾条件」第6項では、生成したプログラムの配布時に手数料と認められる額を超える金銭の授受を禁止しています。また、エル・エス・アイ ジャパン株式会社の承認や保証を受けていると示すことはできません。
- 本プロジェクトは同社の承認・保証を受けたものではありません。FXを含むZIPを再配布する場合も上記の条件を守ってください。
- ビルド時は使用するSDKとコンパイラの許諾条件を確認してください。参照箇所は WonderWitch SDK の doc/license.html と LSI C-86 の lsic86ww/LICENSE.TXT です。開発ツール本体は同梱していません。

## 外部ソフトウェアと参考資料

- Pythonの依存パッケージは [requirements.txt](requirements.txt) から別途インストールします。[Mido](https://pypi.org/project/mido/)、[python-rtmidi](https://pypi.org/project/python-rtmidi/)、[pySerial](https://pypi.org/project/pyserial/) にはそれぞれのライセンスが適用されます。
- 音源制御の設計は Shaw02 氏の [WonderSwan Total Sound Driver](https://github.com/Shaw02/WTD) を参考にしています。WTD本体は同梱していません。
- SoundFontは同梱していません。外部音源から取り込んだ波形をCSVやFXで配布する場合は、各音源の利用条件を確認してください。
