"""Original short non-musical mechanical UI clicks. Standard library only."""
import math, random, wave, struct
from pathlib import Path
out = Path(__file__).resolve().parents[2]/"SourceAssets/UI/Audio"
out.mkdir(parents=True,exist_ok=True)
for i,name in enumerate(("Hover","Select","Open","Back","Confirm")):
    rng=random.Random(i)
    length=(.036,.068,.14,.08,.115)[i]
    low=0.
    with wave.open(str(out/("UI_"+name+".wav")),"wb") as w:
        w.setparams((1,2,24000,0,"NONE",""))
        data=bytearray()
        for j in range(int(24000*length)):
            t=j/24000
            low+=.35*(rng.uniform(-1,1)-low)
            env=math.exp(-7*t/length)
            if i>=2 and t>.027:
                env+=.42*math.exp(-10*(t-.027)/length)
            value=.66*low+.16*math.sin(math.tau*(890-i*139)*t)
            data+=struct.pack("<h",int((3700 if i==0 else 6800)*env*value))
        w.writeframes(data)
