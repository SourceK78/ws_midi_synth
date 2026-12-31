"""Extract one periodic waveform from an uncompressed SF2 sample."""
import math
import struct
from pathlib import Path
from typing import NamedTuple


class Sample(NamedTuple):
    name: str
    start: int
    end: int
    first: int
    last: int
    rate: int
    key: int
    cents: int
    kind: int


def chunks(f, start, end):
    while start+8 <= end:
        f.seek(start)
        tag, size = struct.unpack("<4sI", f.read(8))
        start += 8
        if start+size > end:
            raise ValueError("Invalid RIFF chunk size")
        yield tag, start, size
        start += size + size%2


class Font:
    def __init__(self, filename):
        self.path = Path(filename)
        self.samples = []
        with self.path.open("rb") as f:
            tag, n, form = struct.unpack("<4sI4s", f.read(12))
            if tag != b"RIFF" or form != b"sfbk" or n+8 > self.path.stat().st_size:
                raise ValueError("SF2形式ではありません")
            tables = {}
            for tag, pos, size in chunks(f, 12, n+8):
                if tag == b"LIST" and size >= 4:
                    f.seek(pos)
                    group = f.read(4)
                    for sub, off, length in chunks(f, pos+4, pos+size):
                        tables[group,sub] = off,length
            if (b"sdta",b"smpl") not in tables or (b"pdta",b"shdr") not in tables:
                raise ValueError("サンプル情報がありません")
            self.offset, length = tables[b"sdta",b"smpl"]
            pos, size = tables[b"pdta",b"shdr"]
            if size%46 or size > 65536*46:
                raise ValueError("Invalid shdr")
            f.seek(pos)
            for i in range(size//46-1):
                name,a,b,c,d,r,k,t,link,kind = struct.unpack("<20s5IBbHH", f.read(46))
                if kind in (1,2,4,8) and 0 <= a < b <= length//2 and r:
                    self.samples.append(Sample(name.split(b"\0")[0].decode("latin1").strip(),
                                               a,b,c,d,r,k,t,kind))
        if not self.samples:
            raise ValueError("対応する16bit PCMサンプルがありません")

    def extract(self, s, factor=1):
        loop = s.start <= s.first < s.last <= s.end and s.last-s.first >= 16
        a,b = (s.first,s.last) if loop else (s.start,s.end)
        count = min(16384,b-a)
        if count < 16:
            raise ValueError("サンプルが短すぎます")
        with self.path.open("rb") as f:
            f.seek(self.offset + 2*(a+(b-a-count)//2))
            pcm = struct.unpack(f"<{count}h",f.read(count*2))
        center = sum(pcm)/count
        data = [v-center for v in pcm]
        if max(data)-min(data) < 2:
            raise ValueError("無音区間です")
        # Compare the signal with shifted copies around the middle of the loop.
        low = max(4,s.rate//4000)
        high = min(count//2,2048,s.rate//28)
        width = min(count-high,2048)
        def error(lag, stride):
            start = (count-width-lag)//2
            total = diff = 0.
            for i in range(start,start+width,stride):
                x,y = data[i],data[i+lag]
                diff += (x-y)*(x-y)
                total += x*x+y*y
            return diff/total if total else 2.
        step = max(1,s.rate//16000)
        candidates = [(p,error(p, max(1,width//192))) for p in range(low,high+1,step)]
        minima = [(p,v) for j,(p,v) in enumerate(candidates) if j and
                  v < candidates[j-1][1] and (j+1==len(candidates) or v<=candidates[j+1][1])]
        period = count
        score = 1.
        if minima:
            limit = min(v for _,v in minima)+.055
            p = next(p for p,v in minima if v<=limit)
            score,p = min((error(k,1),k) for k in range(max(low,p-step),min(high,p+step)+1))
            if score < .4 or count > high*2+8:
                period = p
        if loop and count==b-a and count/period < 12:
            cycles = round(count/period)
            if abs(count/period-cycles)<.08:
                period = count/cycles
                if cycles==1:
                    score = abs(data[0]-data[-1])/(max(data)-min(data))
        period = min(count,max(4,period*factor))
        # Periodic Fourier resampling removes partials above the 32-point limit.
        n = min(2048,round(period))
        start = (count-period)/2
        values = []
        for i in range(n):
            pos = start+i*period/n
            j = int(pos)
            values.append(data[j]+(pos-j)*(data[(j+1)%count]-data[j]))
        out = [0.]*32
        for h in range(1,min(16,(n+1)//2)):
            w = math.tau*h/n
            re = sum(x*math.cos(w*i) for i,x in enumerate(values))
            im = sum(x*math.sin(w*i) for i,x in enumerate(values))
            for i in range(32):
                angle = math.tau*h*i/32
                out[i] += re*math.cos(angle)+im*math.sin(angle)
        peak = max(map(abs,out))
        if peak < 1e-6:
            raise ValueError("周期波形を抽出できません")
        # Begin near an upward zero crossing.
        crossing = min((i for i in range(32) if out[i-1]<=0<out[i]),key=lambda i:abs(out[i]))
        out = out[crossing:]+out[:crossing]
        return [round(7.5+7.5*x/peak) for x in out],period,score
