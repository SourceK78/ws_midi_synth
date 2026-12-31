"""WS MIDI SYNTH • USER wave editor (Windows, Python 3)."""
import csv
import struct
from sf2_wave import Font
import math
import tempfile
import tkinter as tk
from tkinter import filedialog, messagebox
import wave
import winsound
from array import array
from pathlib import Path
import editor_language as lang
from editor_language import tr, error_text
from build_bank import ROOT, compile_bank, compile_rows, build as build_fx

BG, PANEL, GRID = "#111619", "#1c2429", "#344148"
TEXT, DIM, MINT, GOLD = "#edf3f3", "#a8bac2", "#60e4bf", "#ffc473"
DEFAULT = ROOT / "user_bank.csv"
FX = ROOT / "custom" / "ws_midi_synth.fx"
# Hardware presets from src/ws_engine_data.h (low nibble first).
FIXED = (
    ('SINE', 8, 10, 11, 12, 13, 14, 15, 15, 15, 15, 14, 13, 12, 11, 10, 8, 7, 5, 4, 3, 2, 1, 0, 0, 0, 0, 1, 2, 3, 4, 5, 7),
    ('SQUARE', 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
    ('TRI', 8, 9, 10, 11, 12, 13, 14, 15, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 0, 1, 2, 3, 4, 5, 6, 7),
    ('SAW', 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7),
)
SHAPES = {
    "SINE": [round(7.5 + 7.5 * math.sin(i * math.pi / 16)) for i in range(32)],
    "TRI": list(range(16)) + list(reversed(range(16))),
    "SAW": [i // 2 for i in range(32)],
    "SQUARE": [15]*16 + [0]*16,
    "PULSE": [15]*8 + [0]*24,
}


def read_bank(path):
    compile_bank(path)
    with path.open(encoding="utf-8-sig", newline="") as f:
        return [[r[0].strip().upper(), *map(int, r[1:])] for r in list(csv.reader(f))[1:]]


def write_bank(path, rows):
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as tmp:
        stage = Path(tmp.name)
    try:
        with stage.open("w", newline="", encoding="utf-8") as f:
            csv.writer(f).writerows([["name", *range(32)], *rows])
        compile_bank(stage)
        stage.replace(path)
    finally:
        if stage.exists():
            stage.unlink()


def preview(path, values, octave):
    rate = 48000
    hz = 261.625565 * 2**(octave-4)
    mean = sum(values)/32
    samples = array("h")
    for i in range(rate):
        v = values[int(i*32*hz/rate) % 32] - mean
        samples.append(round(v * 900 * min(1, i/240, (rate-1-i)/2400)))
    with wave.open(str(path), "wb") as f:
        f.setparams((1, 2, rate, 0, "NONE", ""))
        f.writeframes(samples.tobytes())


class Editor:
    def __init__(self, root):
        self.root = root
        self.localized = []
        self.tmp = tempfile.TemporaryDirectory()
        self.history = []
        self.last = None
        self.clip = None
        self.path = DEFAULT
        self.rows = read_bank(DEFAULT)
        self.saved = self.snapshot()
        self.index = 4
        root.configure(bg=BG)
        root.geometry("1080x670")
        root.minsize(1000, 600)
        root.protocol("WM_DELETE_WINDOW", self.close)
        root.option_add("*Font", ("Yu Gothic UI", 10, "bold"))

        def strip(parent, side="top", fill="x", expand=False):
            f = tk.Frame(parent, bg=BG)
            f.pack(side=side, fill=fill, expand=expand)
            return f

        def label(parent, text, color=DIM, size=10):
            w = tk.Label(parent, text=text, fg=color, bg=BG, font=("Consolas", size, "bold"))
            w.pack(side="left", padx=6)
            if text: self.localized.append((w, lang.key(text)))
            return w

        def button(parent, text, command, color=PANEL):
            b = tk.Button(parent, text=text, command=command, relief="flat", bd=0,
                          bg=color, fg=TEXT if color == PANEL else BG, cursor="hand2",
                          activebackground=MINT, activeforeground=BG, padx=11, pady=5)
            b.pack(side="left", padx=3, pady=4)
            self.localized.append((b, lang.key(text)))
            return b

        page = tk.Frame(root, bg=BG)
        page.pack(fill="both", expand=True, padx=18, pady=14)
        top = strip(page)
        label(top, "WS MIDI SYNTH", TEXT, 17)
        label(top, "/  WAVE EDITOR", MINT, 12)
        actions = strip(top, "right", "none")
        self.edit_buttons = [button(actions, tr("sf2"), self.import_sf2, MINT)]
        button(actions, tr("open"), self.open)
        button(actions, tr("save"), self.save)
        button(actions, tr("build"), self.build)
        button(actions, tr("send"), self.transmit, GOLD)
        footer = strip(page,"bottom")
        self.toggle = tk.Button(footer, text=lang.target(), command=self.switch_language,
                                bg=PANEL, fg=MINT, relief="flat", cursor="hand2", padx=14)
        self.toggle.pack(side="right", padx=(6,0), pady=(10,0))
        self.note = tk.Label(footer, text=tr("hint"),
                             bg=PANEL, fg=DIM, anchor="w", padx=10, pady=6)
        self.note.pack(side="left", fill="x", expand=True, pady=(10,0))
        body = strip(page, fill="both", expand=True)
        left = strip(body, "left", "y")
        self.page = 0
        pages = strip(left)
        self.pages = [button(pages, label, lambda n=n:self.select(n))
                      for n,label in [(0,"00-07"),(8,"08-15"),(16,"16-23")]]
        self.slots = []
        for i in range(8):
            c = tk.Canvas(left, width=192, height=34, bg=PANEL, highlightthickness=0, cursor="hand2")
            c.pack(fill="both", expand=True, pady=3)
            c.bind("<Button-1>", lambda e, n=i: self.select(self.page+n))
            c.bind("<Configure>", self.draw)
            self.slots.append(c)
        right = tk.Frame(body, bg=BG)
        right.pack(side="left", fill="both", expand=True, padx=(16,0))
        bar = strip(right)
        self.number = label(bar, "", MINT, 14)
        self.name = tk.StringVar()
        self.entry = tk.Entry(bar, textvariable=self.name, width=10, font=("Consolas", 14, "bold"),
                              bg=PANEL, fg=TEXT, insertbackground=MINT, relief="flat")
        self.entry.pack(side="left", ipady=4, padx=6)
        self.name.trace_add("write", self.rename)
        self.position = label(bar, tr("size"))
        tools = strip(bar, "right", "none")
        button(tools, tr("undo"), self.undo)
        button(tools, tr("copy"), self.copy)
        self.edit_buttons.append(button(tools, tr("paste"), self.paste))
        self.canvas = tk.Canvas(right, bg=PANEL, highlightthickness=0, cursor="crosshair", height=240)
        self.canvas.pack(fill="both", expand=True, pady=8)
        self.canvas.bind("<Configure>", self.draw)
        self.canvas.bind("<Button-1>", self.stroke)
        self.canvas.bind("<B1-Motion>", self.stroke)
        self.canvas.bind("<ButtonRelease-1>", self.end)
        shapes = strip(right)
        label(shapes, tr("shape"))
        for name, values in SHAPES.items():
            self.edit_buttons.append(button(shapes, name, lambda v=values: self.replace(v)))
        bar = strip(right)
        label(bar, tr("audition"))
        for octave in range(2,7):
            button(bar, "▶ C"+str(octave), lambda n=octave: self.play(n), MINT if octave==4 else PANEL)
        button(bar, tr("stop"), self.stop)
        root.bind("<Control-z>", self.undo)
        root.bind("<space>", lambda e: self.play(4) if e.widget != self.entry else None)
        self.select(4)

    def switch_language(self):
        saved = lang.toggle()
        for w, key in self.localized:
            if key is not None:
                w.config(text=tr(key))
        self.toggle.config(text=lang.target())
        self.position.config(text=tr("fixed" if self.index < 4 else "size"))
        self.note.config(text=tr("hint" if saved else "preferr"))
        self.root.focus_set()

    def snapshot(self):
        return tuple(map(tuple, self.rows))

    def remember(self):
        self.history.append((self.index, self.snapshot()))
        self.history = self.history[-100:]

    def undo(self, event=None):
        if self.history:
            i, rows = self.history.pop()
            self.rows = list(map(list, rows))
            self.select(i)
        return "break"

    def slot(self, i):
        return FIXED[i] if i < 4 else self.rows[i-4]

    def select(self, i):
        self.last = None
        self.index = i
        self.page = i // 8 * 8
        for b,n in zip(self.pages,(0,8,16)):
            b.configure(bg=MINT if n==self.page else PANEL,fg=BG if n==self.page else TEXT)
        fixed = i < 4
        self.entry.configure(state="readonly" if fixed else "normal", readonlybackground=PANEL)
        self.canvas.configure(cursor="arrow" if fixed else "crosshair")
        for button in self.edit_buttons:
            button.configure(state="disabled" if fixed else "normal")
        self.position.config(text=tr("fixed") if fixed else tr("size"))
        self.name.set(self.slot(i)[0])
        self.number.config(text=f"{i:02d}")
        self.draw()

    def rename(self, *_):
        if self.index < 4:
            return
        row = self.slot(self.index)
        if self.name.get() != row[0]:
            self.remember()
            row[0] = self.name.get()
            self.draw()

    def copy(self):
        self.clip = list(self.slot(self.index)[1:])
        self.note.config(text=tr("copied"))

    def paste(self):
        if self.clip:
            self.replace(self.clip)

    def replace(self, values):
        if self.index < 4:
            return
        self.remember()
        self.slot(self.index)[1:] = values
        self.draw()

    def scale(self):
        return max(1,(self.canvas.winfo_width()-50)/32), max(1,(self.canvas.winfo_height()-44)/16)

    def stroke(self, e):
        if self.index < 4:
            return
        dx, dy = self.scale()
        x = max(0,min(31,int((e.x-36)//dx)))
        y = max(0,min(15,15-int((e.y-12)//dy)))
        if self.last is None:
            self.remember()
        a,b = self.last or (x,y)
        for i in range(min(x,a),max(x,a)+1):
            self.slot(self.index)[i+1] = round(b+(y-b)*(i-a)/(x-a)) if x!=a else y
        self.last = x,y
        self.position.config(text=tr("point", x, y))
        self.draw()

    def end(self, e):
        if self.index < 4:
            return
        self.last = None
        self.position.config(text=tr("size"))

    def draw(self, event=None):
        dirty = "*" if self.snapshot()!=self.saved else ""
        self.root.title(f"{dirty}{self.path.name}  |  WS MIDI SYNTH Wave Editor Ver.1.0")
        for i,c in enumerate(self.slots):
            c.delete("all")
            i+=self.page
            y = c.winfo_height()/2
            active = i==self.index
            c.configure(bg=(GOLD if i<4 else MINT) if active else PANEL)
            if i < 4:
                c.create_text(107,y,text="FIX",font=("Consolas",8,"bold"),fill=BG if active else GOLD)
            c.create_text(10,y,text=f"{i:02d}  {self.slot(i)[0][:8].upper()}", anchor="w",
                          fill=BG if active else TEXT,font=("Consolas",10,"bold"))
            c.create_line([(124+j*1.9,y+10-v*1.33) for j,v in enumerate(self.slot(i)[1:])],
                          fill=BG if active else GOLD if i<4 else MINT,width=2)
        c = self.canvas
        c.delete("all")
        dx,dy = self.scale()
        for i in range(33):
            x=36+i*dx
            c.create_line(x,12,x,12+16*dy,fill=DIM if i%8==0 else GRID)
            if i%4==0 and i<32 or i==31:
                c.create_text(x+dx/2,28+16*dy,text=str(i),fill=DIM)
        for j in range(17):
            y=12+j*dy
            c.create_line(36,y,36+32*dx,y,fill=GOLD if j==8 else GRID)
            if j<16:
                c.create_text(17,y+dy/2,text=str(15-j),fill=DIM,font=("Consolas",9))
        prev=None
        for i,v in enumerate(self.slot(self.index)[1:]):
            x,y=36+i*dx,12+(15-v)*dy
            if prev is not None:
                c.create_line(x,prev,x,y+dy/2,fill=MINT,width=2)
            c.create_rectangle(x+1,y+1,x+dx-1,y+dy-1,fill=MINT,outline="")
            prev=y+dy/2

    def stop(self):
        winsound.PlaySound(None, 0)

    def import_sf2(self):
        if self.index < 4:
            return
        filename = filedialog.askopenfilename(title=tr("sf2"), filetypes=[("SoundFont","*.sf2")])
        if not filename:
            return
        try:
            font = Font(filename)
        except (OSError, ValueError, struct.error) as exc:
            messagebox.showerror(tr("sferr"),error_text(exc))
            return
        win = tk.Toplevel(self.root, bg=BG)
        win.title(f"SF2   /   {font.path.name}   →   USER {self.index}  {self.name.get()}")
        win.transient(self.root)
        win.grab_set()
        left = tk.Frame(win,bg=BG)
        left.pack(side="left",padx=14,pady=14,fill="y")
        query = tk.StringVar()
        count = tk.Label(left,bg=BG,fg=MINT,anchor="w")
        count.pack(fill="x")
        entry = tk.Entry(left,textvariable=query,bg=PANEL,fg=TEXT,insertbackground=MINT)
        entry.pack(fill="x",pady=6)
        scroll = tk.Scrollbar(left)
        scroll.pack(side="right",fill="y")
        items = tk.Listbox(left,width=34,height=16,bg=PANEL,fg=TEXT,selectbackground=MINT,
                           selectforeground=BG,exportselection=False,yscrollcommand=scroll.set)
        items.pack(fill="both",expand=True)
        scroll.config(command=items.yview)
        right = tk.Frame(win,bg=BG)
        right.pack(side="right",padx=14,pady=14)
        title = tk.Label(right,bg=BG,fg=TEXT,font=("Consolas",14,"bold"))
        title.pack()
        graph = tk.Canvas(right,width=416,height=176,bg=PANEL,highlightthickness=0)
        graph.pack(pady=8)
        status = tk.Label(right,bg=BG,fg=GOLD,wraplength=410)
        status.pack()
        factor = tk.DoubleVar(value=1)
        periods = tk.Frame(right,bg=BG)
        periods.pack(pady=6)
        visible = []
        result = []

        def update(event=None):
            result.clear()
            graph.delete("all")
            apply.config(state="disabled")
            listen.config(state="disabled")
            if not items.curselection():
                title.config(text=tr("none"))
                status.config(text="")
                return
            s = visible[items.curselection()[0]]
            title.config(text=s.name)
            try:
                values,period,score = font.extract(s,factor.get())
            except (ValueError,OSError,struct.error) as exc:
                status.config(text=error_text(exc))
                return
            result.extend(values)
            for i,v in enumerate(values):
                x,y = 13*i,11*(15-v)
                graph.create_rectangle(x+1,y+1,x+12,y+10,fill=MINT,outline="")
                if i:
                    graph.create_line(x,11*(15-values[i-1])+5,x,y+5,fill=MINT)
            warning = tr("warning") if score>.25 else ""
            status.config(text=tr("period", s.rate, period, warning))
            apply.config(state="normal")
            listen.config(state="normal")

        def search(*_):
            visible[:] = [s for s in font.samples if query.get().casefold() in s.name.casefold()]
            items.delete(0,"end")
            items.insert("end",*[s.name for s in visible])
            count.config(text=tr("search", len(visible), len(font.samples)))
            items.selection_set(0)
            update()

        def close():
            self.stop()
            win.destroy()

        def accept():
            if result:
                self.replace(result)
                self.note.config(text=tr("imported", title.cget('text')))
                close()

        for value,text in [(.5,tr("half")),(1,tr("auto")),(2,tr("double"))]:
            tk.Radiobutton(periods,text=text,variable=factor,value=value,command=update,
                           bg=BG,fg=TEXT,selectcolor=PANEL,activebackground=BG,
                           activeforeground=MINT).pack(side="left",padx=6)
        row = tk.Frame(right,bg=BG)
        row.pack(pady=6)
        listen = tk.Button(row,text=tr("listen"),command=lambda:self.play(4,result),bg=PANEL,fg=TEXT)
        listen.pack(side="left",padx=5)
        apply = tk.Button(row,text=tr("import"),command=accept,bg=MINT,fg=BG)
        apply.pack(side="left",padx=5)
        tk.Button(row,text=tr("cancel"),command=close,bg=PANEL,fg=TEXT).pack(side="left",padx=5)
        tk.Label(right,text=tr("only"),bg=BG,fg=DIM).pack()
        win.protocol("WM_DELETE_WINDOW",close)
        win.bind("<Escape>",lambda e:close())
        items.bind("<<ListboxSelect>>",update)
        query.trace_add("write",search)
        search()
        entry.focus_set()

    def play(self, octave, values=None):
        try:
            self.stop()
            path = Path(self.tmp.name)/"preview.wav"
            preview(path, self.slot(self.index)[1:] if values is None else values, octave)
            winsound.PlaySound(str(path), winsound.SND_FILENAME | winsound.SND_ASYNC | winsound.SND_NODEFAULT)
            self.note.config(text=tr("preview", octave))
        except (OSError, RuntimeError) as exc:
            messagebox.showerror(tr("audioerr"), error_text(exc))

    def confirm(self):
        if self.snapshot()==self.saved:
            return True
        result = messagebox.askyesnocancel(tr("unsaved"), tr("ask"))
        return result is False or (result and self.save())

    def open(self):
        if not self.confirm():
            return
        path = filedialog.askopenfilename(title=tr("open"), initialdir=self.path.parent, filetypes=[("CSV","*.csv")])
        if not path:
            return
        try:
            self.rows = read_bank(Path(path))
        except (OSError, ValueError, csv.Error) as exc:
            messagebox.showerror(tr("readerr"), error_text(exc))
            return
        self.path = Path(path)
        self.saved = self.snapshot()
        self.history.clear()
        self.select(4)
        self.note.config(text=path)

    def save(self):
        name = filedialog.asksaveasfilename(title=tr("save"), initialdir=self.path.parent, defaultextension=".csv",
            initialfile="my_bank.csv" if self.path==DEFAULT else self.path.name, filetypes=[("CSV","*.csv")])
        if not name:
            return False
        path = Path(name)
        if path.resolve()==DEFAULT.resolve():
            messagebox.showwarning(tr("standard"), tr("protect"))
            return False
        try:
            write_bank(path, self.rows)
        except (ValueError, OSError, csv.Error) as exc:
            messagebox.showerror(tr("saveerr"), error_text(exc))
            return False
        self.path = path
        self.saved = self.snapshot()
        self.draw()
        self.note.config(text=tr("saved", path))
        return True

    def transmit(self):
        try:
            from serial.tools import list_ports
            from wave_link import frame, transfer
            packet = frame(self.rows)
            ports = sorted(list_ports.comports())
        except ImportError:
            messagebox.showerror(tr("transfer"), tr("pip"))
            return
        except (ValueError,OSError) as exc:
            messagebox.showerror(tr("transfer"),error_text(exc))
            return
        if not ports:
            messagebox.showwarning(tr("transfer"),tr("ports"))
            return
        from tkinter import ttk
        from threading import Thread
        from queue import Queue, Empty
        win = tk.Toplevel(self.root,bg=BG)
        win.title("WS MIDI SYNTH  /  "+tr("transfer"))
        win.transient(self.root)
        win.grab_set()
        win.resizable(False,False)
        tk.Label(win,text=tr("overwrite"),fg=GOLD,bg=BG).pack(pady=12)
        tk.Label(win,text=tr("steps"),
                 justify="left",fg=TEXT,bg=BG).pack(padx=20)
        combo = ttk.Combobox(win,state="readonly",width=52,values=[str(p) for p in ports])
        combo.pack(padx=20,pady=12)
        bar = ttk.Progressbar(win,maximum=100)
        bar.pack(fill="x",padx=20)
        msg = tk.Label(win,text=tr("unchanged"),bg=BG,fg=DIM,wraplength=440)
        msg.pack(pady=8)
        queue = Queue()

        def worker(device):
            try:
                transfer(device,packet,queue.put)
            except Exception as exc:
                queue.put(error_text(exc) or tr("txerr"))
            else:
                queue.put(None)

        def poll():
            try:
                while True:
                    value = queue.get_nowait()
                    if isinstance(value,int):
                        bar["value"] = value
                        continue
                    win.protocol("WM_DELETE_WINDOW",win.destroy)
                    cancel.config(state="normal")
                    if value is None:
                        msg.config(text=tr("done"),fg=MINT)
                        self.note.config(text=tr("savedws"))
                    else:
                        msg.config(text=value,fg=GOLD)
                        start.config(state="normal")
                        combo.config(state="readonly")
                    return
            except Empty:
                win.after(60,poll)

        def begin():
            i = combo.current()
            if i<0:
                msg.config(text=tr("choose"))
                return
            start.config(state="disabled")
            cancel.config(state="disabled")
            combo.config(state="disabled")
            win.protocol("WM_DELETE_WINDOW",lambda:None)
            msg.config(text=tr("sending"),fg=TEXT)
            bar["value"]=0
            Thread(target=worker,args=(ports[i].device,),daemon=True).start()
            poll()

        start=tk.Button(win,text=tr("send20"),command=begin,bg=MINT,fg=BG)
        start.pack(side="left",padx=20,pady=12)
        cancel=tk.Button(win,text=tr("close"),command=win.destroy,bg=PANEL,fg=TEXT)
        cancel.pack(side="right",padx=20,pady=12)

    def build(self):
        if self.snapshot()!=self.saved and not self.save():
            return
        if FX.exists() and not messagebox.askyesno(tr("fx"), tr("replace", FX)):
            return
        try:
            self.note.config(text=tr("busy"))
            self.root.update_idletasks()
            output = build_fx(compile_rows(self.rows))
        except (OSError, RuntimeError, ValueError) as exc:
            self.note.config(text=tr("failed"))
            messagebox.showerror(tr("fxerr"), error_text(exc))
            return
        self.note.config(text=tr("built", output))
        if output != FX:
            messagebox.showinfo(tr("newdir"),
                tr("alternate", output))

    def close(self):
        if self.confirm():
            self.stop()
            self.tmp.cleanup()
            self.root.destroy()


if __name__ == "__main__":
    window = tk.Tk()
    Editor(window)
    window.mainloop()
