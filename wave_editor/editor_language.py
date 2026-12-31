"""Wave Editor UI strings. Preferences belong to the Windows user."""
import os
from pathlib import Path

PREF = Path(os.environ.get("LOCALAPPDATA") or Path.home()) / "WS MIDI SYNTH" / "language.txt"
try:
    english = PREF.read_bytes().strip() == b"en"
except OSError:
    english = False

MESSAGES = {
  "sf2": [
    "SF2取込",
    "Import SF2"
  ],
  "open": [
    "CSVを開く",
    "Open CSV"
  ],
  "save": [
    "名前を付けて保存",
    "Save CSV As"
  ],
  "build": [
    "FXを生成",
    "Build FX"
  ],
  "send": [
    "実機へ転送",
    "Send to WS"
  ],
  "hint": [
    "左ドラッグで描画    /    Ctrl+Z で元に戻す    /    Space で試聴",
    "Drag to draw    /    Ctrl+Z to undo    /    Space to preview"
  ],
  "undo": [
    "戻す",
    "Undo"
  ],
  "copy": [
    "コピー",
    "Copy"
  ],
  "paste": [
    "貼付",
    "Paste"
  ],
  "stop": [
    "停止",
    "Stop"
  ],
  "fixed": [
    "FIXED  /  読み取り専用",
    "FIXED  /  Read only"
  ],
  "copied": [
    "波形をコピーしました。別のスロットを選択して貼付できます。",
    "Waveform copied. Select another slot and click Paste."
  ],
  "sferr": [
    "SF2読み込みエラー",
    "Cannot open SF2"
  ],
  "none": [
    "該当なし",
    "No matches"
  ],
  "warning": [
    "   周期が不明瞭",
    "   Unclear pitch"
  ],
  "half": [
    "半周期",
    "Half"
  ],
  "auto": [
    "自動",
    "Auto"
  ],
  "double": [
    "2周期",
    "Double"
  ],
  "listen": [
    "▶ 変換後 C4",
    "▶ Preview C4"
  ],
  "import": [
    "波形を取り込む",
    "Import wave"
  ],
  "cancel": [
    "キャンセル",
    "Cancel"
  ],
  "only": [
    "選択中のUSER枠の波形だけを置き換えます",
    "Only the selected USER waveform will change."
  ],
  "audioerr": [
    "試聴エラー",
    "Preview error"
  ],
  "unsaved": [
    "未保存の編集",
    "Unsaved changes"
  ],
  "ask": [
    "変更をCSVに保存しますか？",
    "Save changes to a CSV file?"
  ],
  "readerr": [
    "読み込みエラー",
    "Cannot open file"
  ],
  "standard": [
    "標準バンク",
    "Default bank"
  ],
  "protect": [
    "同梱CSV以外のファイル名を選んでください。",
    "Choose another filename to keep the default bank intact."
  ],
  "saveerr": [
    "保存エラー",
    "Cannot save file"
  ],
  "transfer": [
    "実機転送",
    "Transfer to WonderSwan"
  ],
  "pip": [
    "仮想環境で python -m pip install -r requirements.txt を実行してください。",
    "Run python -m pip install -r requirements.txt in your virtual environment."
  ],
  "ports": [
    "COMポートがありません。ExtFriendを接続して再度お試しください。",
    "No COM ports found. Connect ExtFriend and try again."
  ],
  "overwrite": [
    "USER 04–23   /   20音色を上書き保存",
    "USER 04–23   /   Replace all 20 waveforms"
  ],
  "steps": [
    "演奏と転送ソフトを終了し、本体で B → A を押します。\nWAITING を確認して ExtFriend のポートを選んでください。",
    "Stop playback and close other transfer apps.\nPress B → A on the WonderSwan. When WAITING appears,\nselect the ExtFriend port below."
  ],
  "unchanged": [
    "PCのCSVは変更されません",
    "Your CSV file will stay unchanged."
  ],
  "txerr": [
    "転送エラー",
    "Transfer error"
  ],
  "done": [
    "転送完了・保存確認済み。本体のBで演奏に戻れます。",
    "Saved and verified. Press B on the WonderSwan to play."
  ],
  "savedws": [
    "実機に20音色を保存しました。",
    "Saved 20 waveforms to the WonderSwan."
  ],
  "choose": [
    "COMポートを選択してください。",
    "Select a COM port."
  ],
  "sending": [
    "応答待ち・転送中… 接続を維持してください。",
    "Transferring… Keep the device connected."
  ],
  "send20": [
    "20音色を転送",
    "Send 20 waves"
  ],
  "close": [
    "閉じる",
    "Close"
  ],
  "fx": [
    "FX生成",
    "Build FX"
  ],
  "busy": [
    "ビルド中…",
    "Building…"
  ],
  "failed": [
    "FX生成に失敗しました",
    "FX build failed."
  ],
  "fxerr": [
    "FX生成エラー",
    "FX build error"
  ],
  "newdir": [
    "別フォルダに生成しました",
    "Saved in another folder"
  ],
  "period": [
    "{} Hz    /    {:.1f} 点 → 32 点   {}",
    "{0} Hz    /    {1:.1f} → 32 samples   {2}"
  ],
  "search": [
    "サンプル名で検索    {} / {}",
    "Search samples    {0} / {1}"
  ],
  "imported": [
    "{} の波形を取り込みました。音色名は変更していません。",
    "Imported {0}. The slot name is unchanged."
  ],
  "preview": [
    "C{}    /    PC試聴    /    波形のみ（実機のADSR・GAINは含みません）",
    "C{0}    /    PC preview    /    Waveform only (no ADSR or gain)"
  ],
  "saved": [
    "保存しました    /    {}",
    "Saved    /    {0}"
  ],
  "replace": [
    "{} を上書きしますか？",
    "Overwrite {0}?"
  ],
  "built": [
    "生成しました    /    {}",
    "Built    /    {0}"
  ],
  "alternate": [
    "既存のFXを上書きできなかったため、こちらを転送してください。\n\n{}",
    "Could not overwrite the existing FX. Transfer this file instead.\n\n{0}"
  ],
  "point": [
    "位置 {:02d}   値 {:02d}",
    "Point {0:02d}   Level {1:02d}"
  ],
  "shape": [
    "波形",
    "SHAPE"
  ],
  "audition": [
    "試聴",
    "PREVIEW"
  ],
  "size": [
    "32 SAMPLES / 4 BIT",
    "32 SAMPLES / 4 BIT"
  ],
  "preferr": [
    "言語設定を保存できませんでした。",
    "Could not save the language preference."
  ]
}

ERRORS = {
    "SF2形式ではありません": "Not a SoundFont 2 file.",
    "サンプル情報がありません": "No sample data found.",
    "対応する16bit PCMサンプルがありません": "No supported 16-bit PCM samples found.",
    "サンプルが短すぎます": "Sample is too short.",
    "無音区間です": "This section is silent.",
    "周期波形を抽出できません": "Could not extract a periodic waveform.",
    "出力フォルダの作成": "Creating the output folder",
    "一時フォルダの作成": "Creating the temporary folder",
    "ソースのコピー": "Copying source files",
    "波形データの書き込み": "Writing waveform data",
    ".exe が見つかりません。SDKとPATHを確認してください。": ".exe was not found. Check the SDK and PATH.",
    " の起動": " launch",
    "FXの保存": "Saving the FX file",
    "シリアル送信が中断されました。実機の表示を確認してください。": "Serial transfer interrupted. Check the WonderSwan display.",
    "応答がありません。COMと対応FXを確認し、本体で B → A を押して WAITING にしてください。": "No response. Check the COM port and FX version. Press B → A on the WonderSwan to enter WAITING.",
    "保存できません。ram0 の空き容量を確認してください。": "Save failed. Check free space on ram0.",
    "受信データにエラーがあります。本体でAを押して再送してください。": "Data error. Press A on the WonderSwan and retry.",
    "保存応答を確認できません。実機で SAVED と表示されたか確認してください。": "No confirmation received. Check for SAVED on the WonderSwan.",
    "先頭行はname,0,...,31、データは20行必要です。": "Expected name,0,...,31 and 20 rows",
    "20音色が必要です。": "Expected 20 slots",
    "半角英数字1～8文字で、予約名や重複を避けてください。": "unique 1-8 letter/digit name required",
    "0～15の値を32点入力してください。全点を同じ値にはできません。": "expected 32 varying samples in 0..15",
    "RIFFのサイズが不正です。": "Invalid RIFF chunk size",
    "サンプルヘッダーが不正です。": "Invalid shdr"
}


def key(text):
    return next((k for k, pair in MESSAGES.items() if pair[english] == text), None)


def tr(name, *args):
    return MESSAGES[name][english].format(*args)


def target():
    return "日本語" if english else "English"


def toggle():
    global english
    english = not english
    try:
        PREF.parent.mkdir(parents=True, exist_ok=True)
        PREF.write_bytes(b"en" if english else b"ja")
    except OSError:
        return False
    return True


def error_text(exc):
    text = str(exc)
    for ja, en in ERRORS.items():
        text = text.replace(ja, en) if english else text.replace(en, ja)
    return text
