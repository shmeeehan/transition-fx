"""Sound checks for the Transition FX engine. Needs numpy, scipy and g++."""
import os, subprocess, sys, tempfile
import numpy as np
from scipy.signal import welch
here = os.path.dirname(os.path.abspath(__file__)); tmp = tempfile.mkdtemp(); exe = tmp + "/render"
subprocess.check_call(["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", here + "/render.cpp", "-o", exe])
load = 0
def run(x, k, keep=1, sr=44100, block=256):
    global load
    np.asarray(x, "<f4").tofile(tmp + "/i"); np.asarray(k, "<f4").tofile(tmp + "/k")
    load = float(subprocess.check_output([exe, tmp+"/i", tmp+"/o", tmp+"/k", str(keep), str(sr), str(block)]))
    return np.fromfile(tmp + "/o", "<f4").reshape(-1, 2)
db = lambda v: 20*np.log10(max(v, 1e-12)); rms = lambda v: np.sqrt(np.mean(np.square(v, dtype=float)))
fails = 0
def check(name, ok, info=""):
    global fails; fails += not ok; print(("PASS " if ok else "FAIL ") + name, info)
rng = np.random.default_rng(1); S = 44100
noise = rng.normal(0, .1, (S*6, 2)).astype("f4")
def sine(f, secs=4, sr=S): t = np.arange(int(sr*secs))/sr; return np.repeat((.4*np.sin(2*np.pi*f*t))[:, None], 2, 1)
if __name__ == "__main__":
    check("exact passthrough at 0", np.array_equal(run(noise, np.zeros(len(noise))), noise))
    for f in (40, 50, 60, 80):
        x = sine(f); d = [db(rms(run(x, np.full(len(x), a))[S*2:]) / rms(x[S*2:])) for a in np.linspace(0, 1, 21)]
        check(f"Keep Sub holds {f} Hz at every knob position", min(d) > -1 and max(d) < 1, f"{min(d):+.1f}..{max(d):+.1f} dB")
    x = sine(50); g = db(rms(run(x, np.ones(len(x)), 0)[S*2:]) / rms(x)); check("Keep Sub off removes 50 Hz at 100", g < -12, f"{g:.1f} dB")
    for keep in (0, 1):
        # A click is energy far above a low sine during a hard knob jump.
        x = sine(100, 4); k = np.zeros(len(x)); k[S*2:S*3] = 1
        y = run(x, k, keep)[:, 0]; hp = np.diff(y, 3); base = np.abs(hp[S:S*2-500]).max(); hit = np.abs(hp[S*2-100:]).max()
        check(f"no click on 0-100-0 jump, keep={keep}", db(hit/0.4) < -45, f"peak {db(hit/.4):.0f} dB (steady {db(base/.4):.0f})")
    x = noise.copy(); x[S:] = 0; x = np.vstack([x, np.zeros((S*4, 2))]); y = run(x, np.ones(len(x)))
    a, b = db(rms(y[S*2:S*3])), db(rms(y[S*5:S*6])); t60 = 180/(a-b); check("tail length sensible", 3 < t60 < 8, f"{t60:.1f} s"); 
    check("tail keeps falling", db(rms(y[-S:])) < b-5)
    k = np.zeros(len(x)); k[:S*3] = 1; y = run(x, k); check("tail gone 0.3 s after knob to 0", db(np.abs(y[int(S*3.3):]).max()) < -100)
    for sr in (44100, 48000, 96000, 192000):
        z = rng.normal(0, .3, (sr*3, 2)); k = np.clip(np.sin(np.arange(len(z))/sr*9)*.7+.5, 0, 1)
        y = run(z, k, 1, sr, 64); check(f"stable at {sr}", np.isfinite(y).all() and np.abs(y).max() < 4, f"peak {np.abs(y).max():.2f}, {100*load:.1f}% of one core")
    k = np.full(len(noise), .6); check("same result at any buffer size", np.allclose(run(noise, k, 1, S, 1), run(noise, k, 1, S, 2048), atol=1e-6))
    print("\nknob  level dB on pink-ish noise (keep / no keep)")
    from scipy.signal import lfilter
    p = lfilter([.049922, -.095993, .050613, -.004409], [1, -2.494956, 2.017266, -.522189], noise, axis=0)
    for a in np.linspace(0, 1, 11): print(f"{a*100:3.0f}  " + " / ".join(f"{db(rms(run(p, np.full(len(p), a), q)[S*3:])/rms(p[S*3:])):+.1f}" for q in (1, 0)))
    sys.exit(bool(fails))
