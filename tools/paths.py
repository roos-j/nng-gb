"""Where things are. Nothing in this project has an absolute path."""
import os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NNG4 = os.environ.get('NNG4', ROOT + '/ext/nng4')               # a checkout of leanprover-community/NNG4 with our levels written into it (levels/mk.py); only generate/extract2.py and the texts need it
BINJGB = os.environ.get('BINJGB', ROOT + '/ext/binjgb')         # a checkout of binji/binjgb, for the web page
