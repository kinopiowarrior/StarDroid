"""Check Dark Swarm centers and Plague overlays, alongside all tracked units."""
from web import Web,pc,f
import sys
class Area(Web):
    area=True
if __name__=='__main__':
    for row in sys.stdin:
        if row.startswith('! '):pc.play(row,sys.stdin,f['m']['opening'],Area(pc))
