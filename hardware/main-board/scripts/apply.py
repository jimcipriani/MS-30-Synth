import pcbnew, json
MM=pcbnew.FromMM
meta=json.load(open("meta.json")); names=json.load(open("names.json")); inv={v:k for k,v in names.items()}
board=pcbnew.LoadBoard("placed.kicad_pcb")
ds=board.GetDesignSettings()
ds.m_MinClearance=MM(0.15); ds.m_TrackMinWidth=MM(0.2); ds.m_ViasMinSize=MM(0.6); ds.m_MinThroughDrill=MM(0.3); ds.m_CopperEdgeClearance=MM(0.4); ds.m_HoleClearance=MM(0.19); ds.m_MinResolvedSpokes=1
nc=ds.m_NetSettings.m_DefaultNetClass
nc.SetClearance(MM(0.15)); nc.SetTrackWidth(MM(0.2)); nc.SetViaDiameter(MM(0.6)); nc.SetViaDrill(MM(0.3))
for line in open("route.out"):
    a=line.split(); n=board.FindNet(inv[int(a[1])])
    if a[0]=="T":
        t=pcbnew.PCB_TRACK(board); t.SetLayer(pcbnew.F_Cu if a[2]=="0" else pcbnew.B_Cu); t.SetWidth(MM(0.2))
        t.SetStart(pcbnew.VECTOR2I(MM(float(a[3])),MM(float(a[4])))); t.SetEnd(pcbnew.VECTOR2I(MM(float(a[5])),MM(float(a[6]))))
    else:
        t=pcbnew.PCB_VIA(board); t.SetPosition(pcbnew.VECTOR2I(MM(float(a[2])),MM(float(a[3])))); t.SetWidth(MM(0.6)); t.SetDrill(MM(0.3))
    t.SetNet(n); board.Add(t)
exec(open('widen.py').read())
x0,y0,x1,y1=meta["edge"]
for layer in (pcbnew.F_Cu,pcbnew.B_Cu):
    z=pcbnew.ZONE(board); z.SetLayer(layer); z.SetNet(board.FindNet("GND"))
    o=z.Outline(); o.NewOutline()
    t0,ty,t1=meta["tab"]
    for x,y in [(x0,y0),(t0,y0),(t0,ty),(t1,ty),(t1,y0),(x1,y0),(x1,y1),(x0,y1)]: o.Append(MM(x),MM(y))
    z.SetMinThickness(MM(0.2)); z.SetLocalClearance(MM(0.2))
    z.SetThermalReliefGap(MM(0.3)); z.SetThermalReliefSpokeWidth(MM(0.4))
    board.Add(z)
def fill():
    pcbnew.ZONE_FILLER(board).Fill(board.Zones()); board.BuildConnectivity()
fill()
def comps():
    nodes=[];zs={z.GetLayer():z for z in board.Zones() if not z.GetIsRuleArea()}
    for l,z in zs.items():
        ps=z.GetFilledPolysList(l)
        for i in range(ps.OutlineCount()): nodes.append((l,ps,i))
    par=list(range(len(nodes)))
    def fd(i):
        while par[i]!=i: i=par[i]
        return i
    links=[t for t in board.GetTracks() if t.GetClass()=="PCB_VIA" and t.GetNetname()=="GND"]+[p for f in board.GetFootprints() for p in f.Pads() if p.GetNetname()=="GND" and p.GetDrillSize().x]
    for v in links:
        sh=v.GetPosition(); r=int((v.GetWidth() if v.GetClass()=="PCB_VIA" else max(v.GetSize().x,v.GetSize().y))/2*1.1)+MM(0.35)
        hit=[k for k,(l,ps,i) in enumerate(nodes) if ps.Outline(i).Collide(sh,0) or ps.Outline(i).Collide(sh,r if v.GetClass()!="PCB_VIA" else MM(0.3))]
        for k in hit[1:]: par[fd(k)]=fd(hit[0])
    g={}
    for k in range(len(nodes)): g.setdefault(fd(k),[]).append(k)
    return nodes,g
for rnd in range(4):
    nodes,g=comps(); area=lambda k: abs(nodes[k][1].Outline(nodes[k][2]).Area())
    main=max(g,key=lambda c:sum(area(k) for k in g[c])); added=0
    def inside(k,x,y,m):
        l,ps,i=nodes[k]
        return all(ps.Contains(pcbnew.VECTOR2I(int(x+m*math.cos(a)),int(y+m*math.sin(a))),i) for a in [j*math.pi/6 for j in range(12)]+[0])
    for c in g:
        if c==main: continue
        done=False
        for k in g[c]:
            b=nodes[k][1].Outline(nodes[k][2]).BBox()
            for m in g[main]:
                if nodes[m][0]==nodes[k][0]: continue
                y=b.GetTop()
                while y<b.GetBottom() and not done:
                    x=b.GetLeft()
                    while x<b.GetRight():
                        if inside(k,x,y,MM(0.32)) and inside(m,x,y,MM(0.32)):
                            t=pcbnew.PCB_VIA(board); t.SetPosition(pcbnew.VECTOR2I(int(x),int(y))); t.SetWidth(MM(0.6)); t.SetDrill(MM(0.3)); t.SetNet(board.FindNet("GND")); board.Add(t); added+=1; done=True; break
                        x+=MM(0.2)
                    y+=MM(0.2)
                if done: break
            if done: break
    print("round",rnd,"patches",len(g),"vias added",added)
    if not added: break
    fill()
print("unconnected",board.GetConnectivity().GetUnconnectedCount(False))
pcbnew.SaveBoard("ms30_main_revC.kicad_pcb",board)
b2=pcbnew.LoadBoard("ms30_main_revC.kicad_pcb")
pcbnew.WriteDRCReport(b2,"drc.txt",pcbnew.EDA_UNITS_MILLIMETRES,True)
