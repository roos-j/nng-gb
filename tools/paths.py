"""Where things are. Nothing in this project has an absolute path."""
import os, subprocess
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NNG4 = os.environ.get('NNG4', ROOT + '/ext/nng4')               # a checkout of leanprover-community/NNG4 with our levels written into it (levels/mk.py); only generate/extract2.py and the texts need it
BINJGB = os.environ.get('BINJGB', ROOT + '/ext/binjgb')         # a checkout of binji/binjgb, for the web page
def tex_font(name):
    """a Type 1 font of the AMS fonts, Computer Modern and the like, from the TeX on this computer"""
    return subprocess.run(['kpsewhich', name + '.pfb'], capture_output=True, text=True, check=True).stdout.strip()
