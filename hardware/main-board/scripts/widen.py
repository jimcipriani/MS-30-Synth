
import math
PW={"+5VA","VBUS","VBUS_F","+5V","+3V3A","+3V3D","HP_OUTA","HP_OUTB","HP_CA","HP_CB"}
from collections import defaultdict
items=[t for t in board.GetTracks()]; allp=[p for f in board.GetFootprints() for p in f.Pads()]
edges=[d for d in board.GetDrawings() if d.GetLayer()==pcbnew.Edge_Cuts]
tot=wide=0
for t in items:
    if t.GetClass()!="PCB_TRACK" or t.GetNetname() not in PW: continue
    L=t.GetLength(); tot+=L
    for w in (0.8,0.6,0.5,0.4,0.3):
        t.SetWidth(MM(w)); sh=t.GetEffectiveShape(); ok=True; bb=t.GetBoundingBox(); bb.Inflate(MM(1.0))
        for o in items:
            if o.GetNetCode()==t.GetNetCode() or not bb.Intersects(o.GetBoundingBox()): continue
            if o.GetClass()!="PCB_VIA" and o.GetLayer()!=t.GetLayer(): continue
            if sh.Collide(o.GetEffectiveShape(),MM(0.18)): ok=False;break
        if ok:
            for o in allp:
                if o.GetNetCode()==t.GetNetCode() and o.GetNetCode()!=0: continue
                if not bb.Intersects(o.GetBoundingBox()): continue
                if not o.IsOnLayer(t.GetLayer()) and o.GetDrillSize().x==0: continue
                if sh.Collide(o.GetEffectiveShape(t.GetLayer()),MM(0.18 if o.GetDrillSize().x==0 else 0.28)): ok=False;break
        if ok:
            for o in edges:
                if sh.Collide(o.GetEffectiveShape(),MM(0.45)): ok=False;break
        if ok:
            if w>=0.5: wide+=L
            break
    else: t.SetWidth(MM(0.2))
print("power trace %.0f mm, %.0f%% at 0.5 mm or wider"%(tot/1e6,100*wide/tot))
