# clean overview picture: parts and traces, labelled
import pcbnew, json, cairosvg
b=pcbnew.LoadBoard("ms30_main_revC.kicad_pcb"); meta=json.load(open("meta.json"))
x0,y0,x1,y1=meta["edge"]; S=8; M=8
W=(x1-x0+2*M)*S; H=(y1-y0+2*M+10)*S
X=lambda v:(v/1e6-x0+M)*S; Y=lambda v:(v/1e6-y0+M)*S
o=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}"><rect width="100%" height="100%" fill="#141415"/>']
def mm(x,y): return ((x-x0+M)*S,(y-y0+M)*S)
a=mm(x0,y0); o.append(f'<rect x="{a[0]}" y="{a[1]}" width="{(x1-x0)*S}" height="{(y1-y0)*S}" rx="{2.5*S}" fill="#26292b" stroke="#8a8d91" stroke-width="2"/>')
t=meta['tab']; c=mm(t[0],t[1]); o.append(f'<rect x="{c[0]}" y="{c[1]}" width="{(t[2]-t[0])*S}" height="{(y0-t[1])*S+3}" fill="#26292b" stroke="#8a8d91" stroke-width="0"/>')
for h in meta["holes"]:
    c=mm(*h); o.append(f'<circle cx="{c[0]}" cy="{c[1]}" r="{3.8*S}" fill="#141415"/>')
for layer,col in [(pcbnew.B_Cu,"#55606a"),(pcbnew.F_Cu,"#8d969e")]:
    for t in b.GetTracks():
        if t.GetClass()=="PCB_TRACK" and t.GetLayer()==layer:
            s,e=t.GetStart(),t.GetEnd()
            o.append(f'<line x1="{X(s.x)}" y1="{Y(s.y)}" x2="{X(e.x)}" y2="{Y(e.y)}" stroke="{col}" stroke-width="{0.3*S}" stroke-linecap="round"/>')
for f in b.GetFootprints():
    for p in f.Pads():
        r=p.GetBoundingBox()
        o.append(f'<rect x="{X(r.GetLeft())}" y="{Y(r.GetTop())}" width="{r.GetWidth()/1e6*S}" height="{r.GetHeight()/1e6*S}" rx="{0.3*S}" fill="#e3e4e6"/>')
def text(x,y,t,sz=2.2,col="#ffffff",anchor="middle"):
    c=mm(x,y); o.append(f'<text x="{c[0]}" y="{c[1]}" font-family="DejaVu Sans" font-size="{sz*S}" fill="{col}" text-anchor="{anchor}">{t}</text>')
for f in b.GetFootprints():
    ref=f.GetReference(); r=None
    for it in f.GraphicalItems():
        if it.GetLayerName()=="F.Courtyard":
            bb=it.GetBoundingBox()
            if r is None: r=bb
            else: r.Merge(bb)
    if r is None: continue
    if ref.startswith(("RV","J_","U_","SW")):
        o.append(f'<rect x="{X(r.GetLeft())}" y="{Y(r.GetTop())}" width="{r.GetWidth()/1e6*S}" height="{r.GetHeight()/1e6*S}" fill="none" stroke="#c9cbce" stroke-width="1.5" rx="4"/>')
    cx=(r.GetLeft()+r.GetRight())/2e6; cy=(r.GetTop()+r.GetBottom())/2e6
    if ref.startswith("RV"): text(cx,cy+1,"knob "+ref[2:],2.4)
    elif ref in("J_USB",): text(cx,cy+8,"USB-C",2.6)
    elif ref.startswith("J_MIDI"): text(cx,cy+2,f.GetValue(),1.7)
    elif ref=="J_KEYS": text(cx,cy+9,"to key board",2.4)
    elif ref.startswith("J_"): text(cx,cy+2,ref[2:].replace("_"," "),2.1)
    elif ref.startswith("U_MUX"): text(cx,cy+12,"knob reader "+ref[-1],2.2)
    elif ref.startswith("U_OUT") or ref.startswith("U_IN"): text(cx,cy+8,"patch scan",1.9)
    elif ref=="U_CVIN": text(cx,cy+6,"pitch in",1.9)
    elif ref=="U_ADC": text(cx,cy+9,"patch inputs",1.9)
    elif ref=="U_HP": text(cx,cy+6,"phones amp",1.9)
    elif ref=="SW_PWR": text(cx,cy+6,"power",2.2)
text(64,0,"",1)
text((meta["edge"][0]+300-236)+0,0,"",1)
c=(364,150-34); text(c[0],c[1],"Daisy Seed",3.2)
text((x0+x1)/2,y1+7,"MS-30 main board, rev C draft, top view. 487 x 145 mm. Light grey traces are on top, darker ones underneath. Ground fill not drawn.",4.2,"#c9cbce")
o.append("</svg>")
s="".join(o)
cairosvg.svg2png(bytestring=s.encode(),write_to="MS-30_main_board_revC.png")
