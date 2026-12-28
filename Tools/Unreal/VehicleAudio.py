"""Original placeholder vehicle effects. Run with the Unreal PythonScript commandlet."""
from array import array
from math import sin, tau, exp, tanh
from pathlib import Path
from random import Random
import wave
import unreal as u

folder = "/Game/Vehicles/Audio"
root = Path(__file__).resolve().parents[2] / "SourceAssets/Audio"
root.mkdir(parents=True, exist_ok=True)
rate = 32000
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.EditorAssetLibrary
registry = u.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
for asset in registry.get_assets_by_path("/Game", recursive=True):
    if str(asset.asset_class_path.asset_name) in ("SoundWave", "SoundCue", "MetaSoundSource"):
        u.log("Audio inventory " + str(asset.package_name))


def effect(kind, duration, loop):
    rng = Random(kind)
    samples = array("h")
    phase = low = mid = 0.
    for i in range(round(duration * rate)):
        t = i / rate
        x = t / duration
        noise = rng.uniform(-1, 1)
        low += .042 * (noise-low)
        mid += .32 * (noise-mid)
        fade = min(1., t/.025, (duration-t)/.045)
        if kind.startswith("V8"):
            # Eight unequal exhaust pulses over two revolutions. Integer cycles per loop.
            pull = kind == "V8Pull"
            cycle = (20 if pull else 6.75) * t + .009*sin(tau*2*t)
            phase = cycle * 8
            beat = (1.,.51,.8,.42,.68,1.,.34,.83)[int(phase)%8]
            pulse = beat*exp(-4*(phase%1))
            value = (.41*sin(tau*phase) + .29*sin(tau*phase*.5) +
                     .2*sin(tau*phase*1.5) + .18*sin(tau*phase*2) +
                     (.53 if pull else .32)*(low + mid*.24) +
                     pulse*(.78*sin(tau*phase*3)+.43*mid))*(.93+.07*sin(tau*cycle))
        elif kind == "Tyres":
            value = (mid*.32 + low*.54 + noise*.055) * (1+.09*sin(tau*3*t))
        elif kind == "Starter":
            phase += (360 + 82*sin(tau*6*t) + 60*x)/rate
            value = (.14*sin(tau*phase) + mid*.32 + .3*sin(tau*36*t)) * (.68+.32*sin(tau*6*t))
        else:
            hz = {"Idle": 54, "Pull": 132, "Catch": 54+62*exp(-6*x),
                  "Stop": 55*(1-x)**.6}[kind]
            phase += hz * (1+.015*sin(tau*2*t)) / rate
            load = .65 if kind in ("Pull", "Catch") else .28
            value = (.42*sin(tau*phase) + .21*sin(tau*phase*.5) +
                     .19*sin(tau*2*phase+.3) + .11*sin(tau*3*phase+.6) +
                     load*(low + .22*mid + .14*sin(tau*5*phase)))
            if kind in ("Catch", "Stop"):
                value *= (1-x)**1.3
        samples.append(round(28500*tanh(value)*(fade if not loop else min(1., i/64, (duration*rate-i)/64))))
    path = root / ("SW_"+kind+".wav")
    with wave.open(str(path), "wb") as stream:
        stream.setparams((1, 2, rate, 0, "NONE", ""))
        stream.writeframes(samples.tobytes())
    task = u.AssetImportTask()
    task.filename = str(path)
    task.destination_path = folder
    task.automated = task.replace_existing = True
    tools.import_asset_tasks([task])
    sound = lib.load_asset(folder+"/"+path.stem)
    assert isinstance(sound, u.SoundWave)
    sound.set_editor_property("looping", loop)
    assert lib.save_loaded_asset(sound, False)
    u.log("VehicleAudio saved "+str(sound.get_name()))


if "AshAudio" in u.SystemLibrary.get_command_line():
    effect("V8Idle",4,True)
    effect("V8Pull",4,True)
else:
    for name, seconds in (("Starter",1), ("Catch",.53), ("Idle",4), ("Pull",4), ("Stop",.68), ("Tyres",4)):
        effect(name, seconds, seconds == 4)
