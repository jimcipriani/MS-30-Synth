import pcbnew, csv, json, subprocess, shutil, os, collections
N="ms30_main_revC"; b=pcbnew.LoadBoard(N+".kicad_pcb"); meta=json.load(open("meta.json"))
shutil.rmtree("fab",ignore_errors=True); os.mkdir("fab")
run=lambda *a: subprocess.run(a,check=True,capture_output=True)
run("kicad-cli","pcb","export","gerbers","-l","F.Cu,B.Cu,F.Paste,F.Mask,B.Mask,F.Silkscreen,B.Silkscreen,Edge.Cuts","-o","fab/",N+".kicad_pcb")
run("kicad-cli","pcb","export","drill","-o","fab/",N+".kicad_pcb")
run("kicad-cli","pcb","export","pos","--units","mm","--format","csv","-o","fab/positions.csv",N+".kicad_pcb")
g=collections.defaultdict(list)
for f in b.GetFootprints(): g[(f.GetValue(),str(f.GetFPID().GetLibItemName()))].append(f.GetReference())
with open("parts_list.csv","w") as o:
    w=csv.writer(o); w.writerow(["qty","part","footprint","refs"])
    for (v,fp),r in sorted(g.items(),key=lambda x:-len(x[1])): w.writerow([len(r),v,fp," ".join(sorted(r))])
n=collections.defaultdict(list)
for f in b.GetFootprints():
    for p in f.Pads():
        if p.GetNetname(): n[p.GetNetname()].append(f.GetReference()+"."+p.GetNumber())
with open("connections.csv","w") as o:
    w=csv.writer(o); w.writerow(["net","pins"])
    for k in sorted(n): w.writerow([k," ".join(sorted(set(n[k])))])
with open("knob_map.csv","w") as o:
    w=csv.writer(o); w.writerow(["knob","reader","channel"])
    for k,(m,c) in meta["pots"].items(): w.writerow([k,m+1,c])
