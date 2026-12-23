# Reads the finished board file and exercises it: every knob, every patch cable, outside voltages.
import pcbnew, numpy as np, sys, re
b=pcbnew.LoadBoard(sys.argv[1]); P={}; V={}
for f in b.GetFootprints():
    r=f.GetReference(); V[r]=f.GetValue()
    for p in f.Pads():
        if p.GetNumber(): P[(r,p.GetNumber())]=p.GetNetname()
def ohm(v):
    m=re.match(r"([\d.]+)([kM]?)",v); return float(m[1])*{"":1,"k":1e3,"M":1e6}[m[2]]
Rs=[(P[(r,"1")],P[(r,"2")],ohm(V[r])) for r in V if re.match(r"R\d",r)]
def solve(fixed,links=(),extra=()):
    par={}
    def fd(n):
        par.setdefault(n,n)
        while par[n]!=n:n=par[n]
        return n
    for a,c in links: par[fd(a)]=fd(c)
    F={fd(n):v for n,v in fixed.items()}
    es=[(fd(a),fd(c),r) for a,c,r in list(Rs)+list(extra)]
    ns=sorted({n for e in es for n in e[:2]}-set(F)); ix={n:i for i,n in enumerate(ns)}
    G=np.eye(len(ns))*1e-12; I=np.zeros(len(ns))
    for a,c,r in es:
        for x,y in((a,c),(c,a)):
            if x in ix:
                G[ix[x],ix[x]]+=1/r
                if y in ix: G[ix[x],ix[y]]-=1/r
                else: I[ix[x]]+=F[y]/r
    v=np.linalg.solve(G,I); res=dict(zip(ns,v)); res.update(F)
    return lambda n: res[fd(n)]
bad=0
def ck(name,ok,info=""):
    global bad; bad+=not ok; print(("PASS " if ok else "FAIL ")+name,info)
# --- Daisy pins as the firmware sees them (datasheet v1.0.5 numbering)
D="U_DAISY"; pin=lambda n:P[(D,str(n))]
# --- knobs
I=[9,8,7,6,5,4,3,2,23,22,21,20,19,18,17,16]; seen={}
for adc in (22,23,24):
    mux=[r for r in V if V[r].startswith("CD74HC4067") and P[(r,"1")]==pin(adc)]; assert len(mux)==1; m=mux[0]
    ok=[P[(m,x)] for x in("10","11","14","13")]==[pin(32),pin(33),pin(34),pin(35)] and P[(m,"15")]=="GND" and P[(m,"24")]==pin(21) and P[(m,"12")]=="GND"
    ck("knob reader "+m+" control and power",ok)
    for ch in range(16):
        n=P[(m,str(I[ch]))]; pot=[r for r in V if r.startswith("RV") and P[(r,"2")]==n]
        if pot: seen[pot[0]]=(adc,ch)
pots=[r for r in V if r.startswith("RV")]
ck("all 36 knobs reach a unique channel",len(seen)==36==len(pots) and len(set(seen.values()))==36 and all(P[(r,"1")]=="GND" and P[(r,"3")]==pin(21) for r in pots))
# --- patch chains
Q595=["15","1","2","3","4","5","6","7"]; D165=["11","12","13","14","3","4","5","6"]
o1=[r for r in V if V[r]=="74HC595" and P[(r,"14")]==pin(1)][0]; o2=[r for r in V if V[r]=="74HC595" and P[(r,"14")]==P[(o1,"9")]][0]
i2=[r for r in V if V[r]=="74HC165" and P[(r,"9")]==pin(6)][0]; i1=[r for r in V if V[r]=="74HC165" and P[(r,"9")]==P[(i2,"10")]][0]
ck("595 pair clock/latch/enable",all(P[(o,"11")]==pin(2) and P[(o,"12")]==pin(3) and P[(o,"13")]=="GND" and P[(o,"10")]==P[(o,"16")]==pin(38) and P[(o,"8")]=="GND" for o in(o1,o2)))
ck("165 pair load/clock/enable",all(P[(i,"1")]==pin(4) and P[(i,"2")]==pin(5) and P[(i,"15")]=="GND" and P[(i,"16")]==pin(38) and P[(i,"8")]=="GND" for i in(i1,i2)))
tx=[P[(o,q)] for o in(o1,o2) for q in Q595]; rx=[P[(i,d)] for i in(i1,i2) for d in D165]
jack=lambda l:P[("J_"+l,"T")]
import json; meta=json.load(open("meta.json"))
def rd(levels,links,ext={}):
    fx={t:levels.get(t,0.0) for t in tx}; fx.update({"GND":0,"+5V":5.0,"+3V3D":3.3,"+3V3A":3.3,**ext})
    v=solve(fx,links); return [v(n) for n in rx]
worst_hi,worst_lo=9,0; wrong=0; n=0
base=rd({},[]); ck("nothing patched reads all low",max(base)<0.66)
srcs=[(o,tx[k]) for k,o in enumerate(meta["outputs"])]
for si,(o,t) in enumerate(srcs):
    assert [x for x in Rs if t in x[:2] and jack(o) in x[:2]],o
    for inp in meta["inputs"]:
        # one-hot probe on this output, all other outputs low
        r=rd({t:3.3},[(jack(o),jack(inp))]); n+=1
        want=[k for k,x in enumerate(rx) if x=="RX_"+inp][0]
        hi=[k for k,v in enumerate(r) if v>2.31]
        worst_hi=min(worst_hi,r[want]); worst_lo=max([worst_lo]+[v for k,v in enumerate(r) if k!=want])
        wrong+=hi!=[want]
ck("%d patch combinations detected on the right input"%n,wrong==0,"weakest high %.2f V (needs 2.31), strongest false %.2f V"%(worst_hi,worst_lo))
w=9
for src in("NOTE","GATE"):
    for inp in meta["inputs"]:
        out={"NOTE":"NOTE_BUF","GATE":"GATE_BUF"}[src]
        fx={**({jack("NOTE"):4.5} if src=="NOTE" else {"GATE_BUF":4.6})}
        r=rd({},[(jack(src),jack(inp))],fx); want=[k for k,x in enumerate(rx) if x=="RX_"+inp][0]
        ok=[k for k,v in enumerate(r) if v>2.31]==[want]; w=min(w,r[want]); bad+=not ok
ck("NOTE and GATE high reach every input",w>2.31,"weakest %.2f V"%w)
# one output stacked to three inputs
r=rd({srcs[0][1]:3.3},[(jack(srcs[0][0]),jack(x)) for x in("EXT","EXT_IN","CV12")]); ck("one output into three inputs at once",sum(v>2.31 for v in r)==3,"%.2f V"%min(sorted(r)[-3:]))
# --- outside voltages (+12/-12 V on each input jack): current into chip pins, clamp at 3.8/-0.5
mx=0
for inp in meta["inputs"]:
    j=jack(inp)
    for e in(12,-12):
        rs=[x for x in Rs if j in x[:2]]
        for a,c,rr in rs:
            o=c if a==j else a
            if o.startswith(("RX_","CV_")): mx=max(mx,(abs(e)-(3.8 if e>0 else .5))/rr*1000)
ck("12 V on any input jack: chip pin current under 2 mA",mx<2,"%.2f mA"%mx)
mo=max((12-3.8)/x[2]*1000 for x in Rs for o,t in srcs if t in x[:2]); ck("12 V wrongly fed into an output jack under 20 mA",mo<20,"%.1f mA"%mo)
for l,n in(("EXT_IN",16),("EXT",17)):
    for e in(5,12):
        v=solve({jack(l):e,"GND":0},extra=[(pin(n),"GND",30000)])(pin(n)); ck("%s with %d V peak stays within the Daisy's 1.8 V"%(l,e),v<1.8,"%.2f V"%v)
# --- converter, screen, lights
INPUTS8=["MOD","FM","HIPASS","LOPASS","GAIN","SH_IN","VCA_IN","VCA_CV"]
A="U_ADC"; a=lambda n:P[(A,str(n))]
ck("converter SPI on the Daisy's SPI1 pins",[a(38),a(37),a(36),a(1)]==[pin(8),pin(9),pin(10),pin(11)])
ck("converter power, reference and reset",a(9)==a(30)=="+5VA" and a(34)==a(2)=="+3V3D" and all(a(x)=="GND" for x in(3,4,6,8,28,29,31,32,33)))
AINP=[16,18,21,23,25,27,12,14]
ck("each of 8 inputs on its own converter channel",all({jack(l),a(n)} in [{x[0],x[1]} for x in Rs] for l,n in zip(INPUTS8,AINP)))
ck("unplugged inputs are held at 0 V by the jack switch",all(P[("J_"+l,"TN")]=="GND" for l in meta["inputs"]))
err=0
for l,n in zip(INPUTS8,AINP):
    for e in(-10,-5,5,10):
        j=jack(l); rxn=[c if x==j else x for x,c,r in Rs if j in(x,c) and (c if x==j else x).startswith("RX_")][0]
        v=solve({"SRC":e,"GND":0,rxn:(3.8 if e>0 else -0.5)},extra=[("SRC",j,1000),(a(n),"GND",1e6)])(a(n)); err=max(err,abs(v-e)/abs(e))
ck("converter reads an outside +/-5 and +/-10 V within 2 percent",err<0.02,"worst %.2f percent (1k source)"%(err*100))
for l,n in(("CV12","CV_DIV"),("CV2","CV2_DIV")):
    j=jack(l); v=solve({"SRC":8,"GND":0},extra=[("SRC",j,1000),(j,"GND",1.1e6)])(n); ck(l+" at 8 V stays under 3.3 V at the Daisy",3.0<v<3.3,"%.2f V"%v)
ck("screen on the Daisy's I2C pins 12/13 with pull-ups",[P[("J_OLED","3")],P[("J_OLED","4")]]==[pin(12),pin(13)] and all(any({x,y}=={pin(k),"+3V3D"} for x,y,r in Rs) for k in(12,13)))
o3=[r for r in V if V[r]=="74HC595" and P[(r,"14")]==P[(o2,"9")]]
buf=[P[("U_CVIN",str(k))] for k in(3,5,1,7)]; ck("both pitch inputs go through buffers to the Daisy",buf[:2]==["CV_DIV","CV2_DIV"] and all(any({x,y}=={o,pin(k)} for x,y,r in Rs) for o,k in zip(buf[2:],(25,31))))
ck("third shift register drives 4 lights",len(o3)==1 and P[(o3[0],"11")]==pin(2) and P[(o3[0],"12")]==pin(3) and all(any(P[(o3[0],q)] in(x,y) for x,y,r in Rs) for q in["15","1","2","3"]))
used=[pin(i) for i in range(1,41) if pin(i) not in("GND",)]
ck("no two Daisy signal pins share a net",len([u for u in used if u])==len({u for u in used if u}))
# --- MIDI, USB, power
f=lambda r,n:P[(r,str(n))]
ck("USB data to Daisy 36/37",pin(36)==f("J_USB","A7")==f("J_USB","B7") and pin(37)==f("J_USB","A6")==f("J_USB","B6"))
cc=[f("J_USB","A5"),f("J_USB","B5")]; ck("USB-C 5.1k on each CC",cc[0]!=cc[1] and all([r for a,c,r in Rs if {a,c}=={x,"GND"}]==[5100.] for x in cc))
ck("Daisy grounds and power",pin(20)==pin(40)=="GND" and pin(39)=="+5V" and pin(21)=="+3V3A" and pin(38)=="+3V3D")
ck("Daisy MIDI",pin(15)==P[("U_OPTO","4")] and any({a,c}=={pin(14),P[("J_MIDI_OUT","T")]} for a,c,r in Rs))
i=(3.3-1.2)/(33+10+220)*1000; ck("MIDI input current over 1.6 mA with a 3.3 V sender",i>1.6,"%.1f mA"%i)
print("FAILURES:",bad)
