import sys; from paths import ROOT
import drive2
start = int(sys.argv[1]) if len(sys.argv) > 1 else None
gb, res = drive2.play_all()
gb.show()
print(len(res), 'levels solved', flush=True)
