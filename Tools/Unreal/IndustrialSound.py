"""Original mono mechanical beds, seamless periodic partials and filtered air."""
from GornSurfaces import root, wave, array, random, math

for kind, hz, seconds in [('Plant', 48, 23), ('Vent', 83, 17), ('Grid', 100, 13)]:
    rng = random.Random(hz)
    buf = array('h')
    air = 0.
    for i in range(24000*seconds):
        t = math.tau*i/24000
        air += (.085 if kind=='Vent' else .018)*(rng.uniform(-1,1)-air)
        phase = hz*t+.21*math.sin(5*t/seconds)
        motor = math.sin(phase)+.42*math.sin(2*phase)+.19*math.sin(3*phase)
        flutter = .79+.14*math.sin(t*3/seconds)+.07*math.sin(t*7/seconds)
        edge = min(1,i/1200,(seconds*24000-1-i)/1200)
        buf.append(int(flutter*(motor*1250+edge*air*(11200 if kind=='Vent' else 4100))))
    with wave.open(str(root/('SW_'+kind+'.wav')), 'wb') as out:
        out.setparams((1,2,24000,0,'NONE',''))
        out.writeframes(buf.tobytes())
