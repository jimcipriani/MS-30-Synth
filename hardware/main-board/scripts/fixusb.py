import pcbnew
b=pcbnew.LoadBoard("ms30_main_revC.kicad_pcb"); n=0
for t in b.GetTracks():
    if t.GetClass()=="PCB_TRACK" and t.GetNetname() in ("USB_DM","USB_DP"):
        for p in (t.GetStart(),t.GetEnd()):
            if 298<p.x/1e6<302 and 79<p.y/1e6<82: t.SetWidth(pcbnew.FromMM(0.15)); n+=1; break
pcbnew.ZONE_FILLER(b).Fill(b.Zones()); b.BuildConnectivity()
print("narrowed",n,"unconnected",b.GetConnectivity().GetUnconnectedCount(False))
pcbnew.SaveBoard("ms30_main_revC.kicad_pcb",b)
pcbnew.WriteDRCReport(pcbnew.LoadBoard("ms30_main_revC.kicad_pcb"),"drc.txt",pcbnew.EDA_UNITS_MILLIMETRES,True)
b=pcbnew.LoadBoard("ms30_main_revC.kicad_pcb"); b.GetDesignSettings().m_TrackMinWidth=pcbnew.FromMM(0.15)
pcbnew.SaveBoard("ms30_main_revC.kicad_pcb",b)
pcbnew.WriteDRCReport(pcbnew.LoadBoard("ms30_main_revC.kicad_pcb"),"drc.txt",pcbnew.EDA_UNITS_MILLIMETRES,True)
