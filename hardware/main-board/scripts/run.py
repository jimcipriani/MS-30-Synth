import pcbnew, json
MM=pcbnew.FromMM
meta=json.load(open("meta.json"))
board=pcbnew.LoadBoard("placed.kicad_pcb")
pads=[];names={};netpads=[]
for f in board.GetFootprints():
    for p in f.Pads():
        b=p.GetBoundingBox(); n=p.GetNetname()
        idx=0
        if n:
            if n not in names: names[n]=len(names)+1; netpads.append([])
            idx=names[n]
        th=p.GetAttribute() in (pcbnew.PAD_ATTRIB_PTH,pcbnew.PAD_ATTRIB_NPTH)
        layers=3 if th else 1
        if idx: netpads[idx-1].append(len(pads))
        pads.append((b.GetLeft()/1e6,b.GetTop()/1e6,b.GetRight()/1e6,b.GetBottom()/1e6,idx,layers))
for f in board.GetFootprints():
    for z in f.Zones():
        if z.GetIsRuleArea() and (z.GetDoNotAllowTracks() or z.GetDoNotAllowVias()):
            b=z.GetBoundingBox(); ls=(1 if z.IsOnLayer(pcbnew.F_Cu) else 0)|(2 if z.IsOnLayer(pcbnew.B_Cu) else 0)
            if ls: pads.append((b.GetLeft()/1e6,b.GetTop()/1e6,b.GetRight()/1e6,b.GetBottom()/1e6,0,ls))
with open("route.in","w") as o:
    print(*meta["edge"],*meta["tab"],file=o); print(len(meta["holes"]),file=o)
    for h in meta["holes"]: print(*h,file=o)
    print(len(pads),file=o)
    for p in pads: print(*p,file=o)
    print(len(names),file=o)
    for n,i in names.items(): print(1 if n=="GND" else 0,len(netpads[i-1]),*netpads[i-1],file=o)
json.dump(names,open("names.json","w"))
