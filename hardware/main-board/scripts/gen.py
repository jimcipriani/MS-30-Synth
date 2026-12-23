import pcbnew, math, json, sys, os
FP=os.path.join(os.environ.get("KICAD_FOOTPRINT_DIR","/usr/share/kicad/footprints"),"")
MM=pcbnew.FromMM
def K(X,Y): return (X+300.0, 150.0-Y)          # panel coords (mm, y up) -> KiCad
board=pcbnew.BOARD()
nets={}
def net(n):
    if n not in nets:
        ni=pcbnew.NETINFO_ITEM(board,n); board.Add(ni); nets[n]=ni
    return nets[n]
boxes=[]   # keepouts for placement, KiCad mm
parts=[]   # BOM
HOLES=[(-218.75,46.875),(-156.25,-15.625),(-187.5,-46.875),(0,46.875),(0,-46.875),(62.5,0),(168.75,46.875),(168.75,-46.875),(237.5,15.625),(237.5,-15.625),(-93.75,15.625),(-93.75,-46.875),(118.75,15.625),(118.75,-46.875)]
EDGE=(-3.35-487.3/2, -3.35+487.3/2, 2.1875-144.875/2, 2.1875+144.875/2)
def bbox(f):
    xs=[];ys=[]
    for p in f.Pads():
        b=p.GetBoundingBox(); xs+=[b.GetLeft()/1e6,b.GetRight()/1e6]; ys+=[b.GetTop()/1e6,b.GetBottom()/1e6]
    for it in f.GraphicalItems():
        if it.GetLayerName()=="F.Courtyard":
            b=it.GetBoundingBox(); xs+=[b.GetLeft()/1e6,b.GetRight()/1e6]; ys+=[b.GetTop()/1e6,b.GetBottom()/1e6]
    return (min(xs),min(ys),max(xs),max(ys))
def free(b,gap=0.4):
    x0,y0,x1,y1=b
    ex0,ey0=K(EDGE[0],EDGE[3]); ex1,ey1=K(EDGE[1],EDGE[2])
    if x0<ex0+0.8 or x1>ex1-0.8 or y0<ey0+0.8 or y1>ey1-0.8: return False
    for a,c,d,e in boxes:
        if x0<d+gap and x1>a-gap and y0<e+gap and y1>c-gap: return False
    for h in HOLES:
        hx,hy=K(*h)
        dx=max(x0-hx,0,hx-x1); dy=max(y0-hy,0,hy-y1)
        if math.hypot(dx,dy)<4.6: return False
    return True
def add(ref,lib,name,value,pos,pads,rot=0,spiral=False,note="",check=True):
    f=pcbnew.FootprintLoad(FP+lib+".pretty",name)
    f.SetReference(ref); f.SetValue(value); f.SetFPID(pcbnew.LIB_ID(lib,name))
    f.Value().SetVisible(False); f.Reference().SetVisible(False)
    f.SetOrientationDegrees(rot); x,y=pos
    f.SetPosition(pcbnew.VECTOR2I(MM(x),MM(y)))
    if spiral:
        found=False
        for r in range(0,240):
            rad=r*0.5
            n=max(1,int(2*math.pi*rad/0.8))
            for i in range(n):
                a=2*math.pi*i/n
                f.SetPosition(pcbnew.VECTOR2I(MM(round((x+rad*math.cos(a))*4)/4),MM(round((y+rad*math.sin(a))*4)/4)))
                if free(bbox(f),0.25 if spiral=="near" else 0.9): found=True;break
            if found:break
        assert found,ref
    b=bbox(f)
    if check and not free(b,0.0): print("PLACEMENT WARNING",ref,value,[round(v,1) for v in b])
    boxes.append(b); board.Add(f)
    for p in f.Pads():
        n=pads.get(p.GetNumber())
        if n: p.SetNet(net(n))
    parts.append((ref,value,name,note))
    p=f.GetPosition(); return (p.x/1e6,p.y/1e6)
cnt={}
def nr(p):
    cnt[p]=cnt.get(p,0)+1; return "%s%d"%(p,cnt[p])
def R(v,a,b,near): return add(nr("R"),"Resistor_SMD","R_0805_2012Metric",v,near,{"1":a,"2":b},spiral=True)
def Cn(v,a,b,near):
    return add(nr("C"),"Capacitor_SMD","C_0805_2012Metric",v,near,{"1":a,"2":b},spiral="near")
def C(v,a,b,near): return add(nr("C"),"Capacitor_SMD","C_0805_2012Metric",v,near,{"1":a,"2":b},spiral=True)

# ---------- jacks ----------
XS=[81.25+25*i for i in range(7)]; YS=[62.5,31.25,0,-31.25,-62.5]
LAB=[["MOD","FM","HIPASS","LOPASS","GAIN","EXT","OUT"],["CV12","CV2","TRIG","TRIG1","NOTE","GATE","PHONES"],
     ["TRI","SQUARE","ENV1","INV1","INV2","PINK","WHITE"],["SH_IN","CLOCK","SH_OUT","VCA_IN","VCA_CV","VCA_OUT","TOUCH"],
     ["TAP","EXT_IN","AMP","BAND","PITCH","FOLLOW","PULSE"]]
INS={"MOD","FM","HIPASS","LOPASS","GAIN","EXT","CV12","CV2","TRIG","TRIG1","SH_IN","CLOCK","VCA_IN","VCA_CV","EXT_IN"}
ANALOG_OUT={"OUT","NOTE","GATE","PHONES"}
jacks={}; jpos={}
for r,row in enumerate(LAB):
    for c,l in enumerate(row):
        kx,ky=K(XS[c],YS[r]); jn="J_"+l
        add(jn,"Connector_Audio","Jack_3.5mm_QingPu_WQP-PJ398SM_Vertical_CircularHoles",("PJ366ST stereo (PHONES)" if l=="PHONES" else l),(kx,ky-6.48),{"S":"GND","T":jn,"TN":"J_PHONES_R" if l=="PHONES" else ("GND" if l in INS else None)})
        jacks[l]=jn; jpos[l]=(kx,ky)
inputs=[l for row in LAB for l in row if l in INS]
outputs=[l for row in LAB for l in row if l not in INS and l not in ANALOG_OUT]
assert len(inputs)==15 and len(outputs)==16

# ---------- pots ----------
KN=[(-234.375,62.5),(-203.125,62.5),(-171.875,62.5),(-234.375,31.25),(-203.125,31.25),(-171.875,31.25),(-234.375,0),(-203.125,0),(-171.875,0),(-234.375,-31.25),(-203.125,-31.25),(-171.875,-31.25),(-140.625,0),(-140.625,-31.25),(-109.375,0),(-109.375,-31.25),(-15.625,62.5),(15.625,62.5),(-15.625,31.25),(15.625,31.25),(46.875,31.25),(-15.625,0),(15.625,0),(46.875,0),(-15.625,-31.25),(15.625,-31.25),(-140.625,-62.5),(-109.375,-62.5),(-78.125,-62.5),(-46.875,-62.5),(-15.625,-62.5)]
KN+=[(-140.625,31.25),(-109.375,31.25),(46.875,-62.5),(-140.625,58.5),(-109.375,58.5)]
assert len(KN)==36
order=sorted(range(36),key=lambda i:(KN[i][0],-KN[i][1]))
muxch={}
for k,i in enumerate(order): muxch[i]=(k//12, k%12)
for i,(X,Y) in enumerate(KN):
    kx,ky=K(X,Y); m,ch=muxch[i]
    add("RV%d"%(i+1),"Potentiometer_THT","Potentiometer_Alps_RK09K_Single_Vertical","RK09K1130A6S 10k",(kx-7.5,ky-2.5),
        {"1":"GND","2":"POT%d"%(i+1),"3":"+3V3A","MP":"GND"})

# ---------- back edge ----------
TAB=75.7; TABX=(-32.0,9.0)
kx,ky=K(0,TAB+1.1-3.675)
add("J_USB","Connector_USB","USB_C_Receptacle_GCT_USB4105-xx-A_16P_TopMnt_Horizontal","USB-C",(kx,ky),
    {"A1":"GND","A12":"GND","B1":"GND","B12":"GND","S1":"GND","A4":"VBUS","A9":"VBUS","B4":"VBUS","B9":"VBUS",
     "A5":"CC1","B5":"CC2","A6":"USB_DP","B6":"USB_DP","A7":"USB_DM","B7":"USB_DM"},rot=180,check=False)
for ref,X,label,pads in [("J_MIDI_OUT",27.0,"MIDI OUT",{"T":"MIDI_OUT_T","R":"MIDI_OUT_R","S":"GND"}),
                         ("J_MIDI_IN",40.5,"MIDI IN",{"T":"MIDI_IN_T","R":"MIDI_IN_R"})]:
    kx,ky=K(X-0.9,72.8)
    add(ref,"Connector_Audio","Jack_3.5mm_CUI_SJ1-3533NG_Horizontal",label,(kx,ky),pads,check=False)
kx,ky=K(-22.5,71.3)
add("SW_PWR","Button_Switch_THT","SW_CK_JS202011AQN_DPDT_Angled","JS202011AQN",(kx,ky),{"2":"VBUS_F","5":"VBUS_F","1":"+5V","6":"+5V"},rot=180,check=False)
add("F_USB","Fuse","Fuse_1206_3216Metric","500mA PTC",K(-8,66),{"1":"VBUS","2":"VBUS_F"},spiral=True)
add("U_ESD","Package_TO_SOT_SMD","SOT-23-6","USBLC6-2SC6",K(0,66),{"1":"USB_DP","6":"USB_DP","3":"USB_DM","4":"USB_DM","2":"GND","5":"VBUS"},spiral=True)

# ---------- Daisy Seed ----------
A=["D0_SER","D1_SRCLK","D2_RCLK","D3_PL","D4_CP","D5_QJ","D6_QK","ADC_CS","ADC_SCK","ADC_SDO","ADC_SDI","OLED_SCL","OLED_SDA","MIDI_TX","MIDI_RX","AIN_ESP","AIN_EXT","AOUT_L","AOUT_R","GND"]
B={21:"+3V3A",22:"MUX1",23:"MUX2",24:"MUX3",25:"CV_ADC",26:"TOUCH_STRIP",29:"GATE_IO",30:"NOTE_DAC",31:"CV2_ADC",32:"S0",33:"S1",34:"S2",35:"S3",36:"USB_DM",37:"USB_DP",38:"+3V3D",39:"+5V",40:"GND"}
kx,ky=K(64-7.62,58.0)
dp={str(i+1):n for i,n in enumerate(A)}; dp.update({str(k):v for k,v in B.items()})
add("U_DAISY","Module","Electrosmith_Daisy_Seed","Daisy Seed",(kx,ky),dp,note="module soldered on 2 x 20 pin headers")
x0,y0=K(55,59.6); x1,y1=K(73,8.4); boxes.append((x0,y0,x1,y1))

# ---------- front-panel lights ----------
for i,(X,Y) in enumerate([(46.875,62.5),(46.875,-31.25),(5.625,-57.5),(5.625,-66.25)]):
    kx,ky=K(X,Y)
    add("D_LED%d"%(i+1),"LED_SMD","LED_0805_2012Metric","white LED",(kx,ky),{"1":"GND","2":"LEDA%d"%(i+1)})
    R("330","LEDQ%d"%(i+1),"LEDA%d"%(i+1),(kx+4,ky))

# ---------- muxes ----------
MUXPIN=[9,8,7,6,5,4,3,2,23,22,21,20,19,18,17,16]
for m,(X,Y) in enumerate([(-187.5,15.6),(-125,15.6),(-62,8)]):
    pads={"1":"MUX%d"%(m+1),"10":"S0","11":"S1","14":"S2","13":"S3","12":"GND","15":"GND","24":"+3V3A"}
    for i,(mm,ch) in muxch.items():
        if mm==m: pads[str(MUXPIN[ch])]="POT%d"%(i+1)
    for ch in range(12,16): pads[str(MUXPIN[ch])]="GND"
    p=add("U_MUX%d"%(m+1),"Package_SO","SOIC-24W_7.5x15.4mm_P1.27mm","CD74HC4067M96",K(X,Y),pads,spiral=True)
    C("100n","+3V3A","GND",(p[0],p[1]-10))
    C("1n","MUX%d"%(m+1),"GND",(p[0]-7,p[1]-8))

# ---------- jack-detect shift registers ----------
Q=["15","1","2","3","4","5","6","7"]
for u in range(2):
    pads={"8":"GND","13":"GND","10":"+3V3D","16":"+3V3D","11":"D1_SRCLK","12":"D2_RCLK",
          "14":"D0_SER" if u==0 else "SR_CHAIN"}
    pads["9"]="SR_CHAIN" if u==0 else "SR_CHAIN2"
    for k in range(8): pads[Q[k]]="TX_"+outputs[u*8+k]
    p=add("U_OUT%d"%(u+1),"Package_SO","SOIC-16_3.9x9.9mm_P1.27mm","74HC595",K(118.75 if u==0 else 193.75,-15.6),pads,spiral=True)
    C("100n","+3V3D","GND",(p[0],p[1]-7))
pads={"8":"GND","13":"GND","10":"+3V3D","16":"+3V3D","11":"D1_SRCLK","12":"D2_RCLK","14":"SR_CHAIN2",
      "15":"LEDQ1","1":"LEDQ2","2":"LEDQ3","3":"LEDQ4"}
p=add("U_OUT3","Package_SO","SOIC-16_3.9x9.9mm_P1.27mm","74HC595",K(62,30),pads,spiral=True)
C("100n","+3V3D","GND",(p[0],p[1]-7))
DPIN=["11","12","13","14","3","4","5","6"]
for u in range(2):
    pads={"8":"GND","15":"GND","16":"+3V3D","1":"D3_PL","2":"D4_CP",
          "10":"GND" if u==0 else "PL_CHAIN","9":"PL_CHAIN" if u==0 else "D5_QJ"}
    for k in range(8):
        i=u*8+k
        pads[DPIN[k]]="RX_"+inputs[i] if i<15 else "GND"
    p=add("U_IN%d"%(u+1),"Package_SO","SOIC-16_3.9x9.9mm_P1.27mm","74HC165",K(93.75,46.9) if u==0 else K(143.75,15.6),pads,spiral=True)
    C("100n","+3V3D","GND",(p[0],p[1]-7))
for l in outputs:
    kx,ky=jpos[l]; R("2.2k","TX_"+l,jacks[l],(kx+8,ky))
for l in inputs:
    kx,ky=jpos[l]; R("100k",jacks[l],"RX_"+l,(kx+8,ky-3)); R("1M","RX_"+l,"GND",(kx+8,ky+3))

# ---------- outside-world analog ----------
def opamp_near(l): kx,ky=jpos[l]; return (kx,ky)
# note (pitch) out and gate out: gain 1.5 from 3.3 V to about 4.95 V
p=add("U_CVOUT","Package_SO","SOIC-8_3.9x4.9mm_P1.27mm","MCP6002",K(193.75,47),{"1":"NOTE_BUF","2":"NOTE_FB","3":"NOTE_DAC","4":"GND","5":"GATE_IO","6":"GATE_FB","7":"GATE_BUF","8":"+5V"},spiral=True)
C("100n","+5V","GND",(p[0],p[1]-6))
R("10k 0.1%",jacks["NOTE"],"NOTE_FB",(p[0]+6,p[1])); R("20k 0.1%","NOTE_FB","GND",(p[0]+6,p[1]+3)); R("1k","NOTE_BUF",jacks["NOTE"],(p[0]+6,p[1]-3))
C("1n","NOTE_BUF","NOTE_FB",(p[0]-6,p[1]))
R("10k","GATE_BUF","GATE_FB",(p[0]+9,p[1])); R("20k","GATE_FB","GND",(p[0]+9,p[1]+3)); R("1k","GATE_BUF",jacks["GATE"],jpos["GATE"])
# pitch CV in: 0..8 V -> 0..3.2 V
kx,ky=jpos["CV12"]
R("100k 0.1%",jacks["CV12"],"CV_DIV",(kx+8,ky+8)); R("68k 0.1%","CV_DIV","GND",(kx+8,ky+11)); C("10n","CV_DIV","GND",(kx+8,ky+14))
p=add("U_CVIN","Package_SO","SOIC-8_3.9x4.9mm_P1.27mm","MCP6002",(kx+8,ky+16),{"1":"CV_BUF","2":"CV_BUF","3":"CV_DIV","4":"GND","5":"CV2_DIV","6":"CV2_BUF","7":"CV2_BUF","8":"+3V3A"},spiral=True)
R("1k","CV_BUF","CV_ADC",(p[0]-6,p[1])); C("10n","CV_ADC","GND",(p[0]-6,p[1]+3)); C("100n","+3V3A","GND",(p[0],p[1]-6))
kx,ky=jpos["CV2"]
R("100k 0.1%",jacks["CV2"],"CV2_DIV",(kx-8,ky)); R("68k 0.1%","CV2_DIV","GND",(kx-8,ky+3)); C("10n","CV2_DIV","GND",(kx-8,ky+6))
R("1k","CV2_BUF","CV2_ADC",(p[0]-6,p[1]-3)); C("10n","CV2_ADC","GND",(p[0]-6,p[1]-6))
# 8-channel +/-10 V converter for the other patch inputs
ADCIN=["MOD","FM","HIPASS","LOPASS","GAIN","SH_IN","VCA_IN","VCA_CV"]
AINP=["16","18","21","23","25","27","12","14"]; AING=["17","19","20","22","24","26","13","15"]
pads={"1":"ADC_SDI","2":"+3V3D","3":"GND","4":"GND","5":"REFIO","6":"GND","7":"REFCAP","8":"GND","9":"+5VA","10":"GND","11":"GND",
      "28":"GND","29":"GND","30":"+5VA","31":"GND","32":"GND","33":"GND","34":"+3V3D","36":"ADC_SDO","37":"ADC_SCK","38":"ADC_CS"}
for l,a,g in zip(ADCIN,AINP,AING): pads[a]="AD_"+l; pads[g]="GND"
p=add("U_ADC","Package_SO","TSSOP-38_4.4x9.7mm_P0.5mm","ADS8688IDBT",K(143.75,-46.875),pads,spiral=True)
for net_,v,dx,dy in [("REFCAP","1u",-5.2,-1.4),("REFIO","10u",-5.2,-3.6),("+5VA","1u",-5.2,0.8),("+5VA","1u",5.2,-0.6),("+3V3D","10u",5.2,-3.2),("REFCAP","10u",-7.8,-1.4),("+5VA","10u",-7.8,0.8),("+5VA","10u",7.8,-0.6)]:
    Cn(v,net_,"GND",(p[0]+dx,p[1]+dy))
R("10","+5V","+5VA",(p[0]-8,p[1]+6))
for l in ADCIN:
    kx,ky=jpos[l]; a=R("1k",jacks[l],"AD_"+l,(kx-8,ky)); C("1n","AD_"+l,"GND",(a[0],a[1]+3))
# pull-ups and socket for the 1.3 inch I2C screen
kx,ky=K(-181-3.81,-53.0)
add("J_OLED","Connector_PinSocket_2.54mm","PinSocket_1x04_P2.54mm_Vertical","OLED 1.3in I2C: GND VCC SCL SDA",(kx,ky),
    {"1":"GND","2":"+3V3D","3":"OLED_SCL","4":"OLED_SDA"},rot=90)
R("4.7k","+3V3D","OLED_SCL",K(-170,-55)); R("4.7k","+3V3D","OLED_SDA",K(-170,-60))
# audio in
for l,n in [("EXT_IN","AIN_ESP"),("EXT","AIN_EXT")]:
    kx,ky=jpos[l]
    R("68k",jacks[l],n,(kx-8,ky)); R("18k",n,"GND",(kx-8,ky+3))
# audio out
R("1k","AOUT_L",jacks["OUT"],jpos["OUT"])
# headphones (one channel of a TDA1308, inverting, unity gain)
kx,ky=jpos["PHONES"]
p=add("U_HP","Package_SO","SOIC-8_3.9x4.9mm_P1.27mm","TDA1308",K(212,47),{"1":"HP_OUTA","2":"HP_INVA","3":"HP_MID","4":"GND","5":"HP_MID","6":"HP_INVB","7":"HP_OUTB","8":"+5V"},spiral=True)
C("100n","+5V","GND",(p[0],p[1]-6))
C("1u","AOUT_R","HP_AC",(p[0]-7,p[1]))
R("10k","+5V","HP_MID",(p[0]+7,p[1])); R("10k","HP_MID","GND",(p[0]+7,p[1]+3))
add("C_MID","Capacitor_SMD","CP_Elec_6.3x5.4","47u",(p[0]+10,p[1]+10),{"1":"HP_MID","2":"GND"},spiral=True)
for k,ch in enumerate("AB"):
    R("20k","HP_AC","HP_INV"+ch,(p[0]-7,p[1]+3+3*k)); R("20k","HP_INV"+ch,"HP_OUT"+ch,(p[0]-7,p[1]-3-3*k))
    add("C_HP"+ch,"Capacitor_SMD","CP_Elec_6.3x5.4","220u",(p[0]-10+20*k,p[1]+12),{"1":"HP_OUT"+ch,"2":"HP_C"+ch},spiral=True)
    R("33 0.25W","HP_C"+ch,jacks["PHONES"] if ch=="A" else "J_PHONES_R",(p[0]+8,p[1]+12+3*k)); R("10k","HP_C"+ch,"GND",(p[0]+8,p[1]+18+3*k))
# power
add("C_5V","Capacitor_SMD","CP_Elec_6.3x5.4","47u",K(-28,60),{"1":"+5V","2":"GND"},spiral=True)
C("10u","+3V3A","GND",K(52,8)); C("10u","+3V3D","GND",K(77,10))
R("5.1k","CC1","GND",K(-8,62)); R("5.1k","CC2","GND",K(8,62))
# MIDI out (TRS type A, 3.3 V)
R("33","+3V3D","MIDI_OUT_R",K(22,54)); R("10","MIDI_TX","MIDI_OUT_T",K(28,54))
# MIDI in
p=add("U_OPTO","Package_DIP","SMDIP-6_W7.62mm","H11L1",K(34,48),{"1":"OPTO_A","2":"MIDI_IN_T","4":"MIDI_RX","5":"GND","6":"+3V3D"},spiral=True)
R("220","MIDI_IN_R","OPTO_A",(p[0]+2,p[1]-7))
add("D_MIDI","Diode_SMD","D_SOD-123","1N4148W",(p[0]-7,p[1]),{"1":"OPTO_A","2":"MIDI_IN_T"},spiral=True)
R("1k","+3V3D","MIDI_RX",(p[0]+7,p[1])); C("100n","+3V3D","GND",(p[0],p[1]+7))
# cable to the key board
kx,ky=K(-62.5,-47)
add("J_KEYS","Connector_FFC-FPC","TE_1-84952-0_1x10-1MP_P1.0mm_Horizontal","to key board",(kx,ky),
    {"1":"+3V3D","2":"GND","3":"D3_PL","4":"D4_CP","5":"D6_QK","6":"+3V3A","7":"GND","8":"TOUCH_STRIP","9":"GND"},rot=0,check=False)

# ---------- outline and holes ----------
def seg(a,b):
    s=pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(MM(0.1))
    s.SetStart(pcbnew.VECTOR2I(MM(a[0]),MM(a[1]))); s.SetEnd(pcbnew.VECTOR2I(MM(b[0]),MM(b[1]))); board.Add(s)
def arc(c,start,ang):
    s=pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_ARC); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(MM(0.1))
    s.SetCenter(pcbnew.VECTOR2I(MM(c[0]),MM(c[1]))); s.SetStart(pcbnew.VECTOR2I(MM(start[0]),MM(start[1])))
    s.SetArcAngleAndEnd(pcbnew.EDA_ANGLE(ang,pcbnew.DEGREES_T)); board.Add(s)
ex0,ey0=K(EDGE[0],EDGE[3]); ex1,ey1=K(EDGE[1],EDGE[2]); r=2.5
tx0,ty=K(TABX[0],TAB); tx1,_=K(TABX[1],TAB)
seg((ex0+r,ey0),(tx0,ey0)); seg((tx0,ey0),(tx0,ty)); seg((tx0,ty),(tx1,ty)); seg((tx1,ty),(tx1,ey0)); seg((tx1,ey0),(ex1-r,ey0)); seg((ex1-r,ey1),(ex0+r,ey1)); seg((ex0,ey1-r),(ex0,ey0+r))
NOTCH=sorted([K(*h) for h in HOLES if h[0]+3.8>EDGE[1]],key=lambda p:p[1]); y=ey0+r
for hx,hy in NOTCH:
    d=math.sqrt(3.8**2-(ex1-hx)**2); seg((ex1,y),(ex1,hy-d))
    s=pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_ARC); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(MM(0.1))
    V=lambda a,b:pcbnew.VECTOR2I(MM(a),MM(b)); s.SetArcGeometry(V(ex1,hy-d),V(hx-3.8,hy),V(ex1,hy+d)); board.Add(s); y=hy+d
seg((ex1,y),(ex1,ey1-r))
arc((ex0+r,ey0+r),(ex0,ey0+r),90); arc((ex1-r,ey0+r),(ex1-r,ey0),90); arc((ex1-r,ey1-r),(ex1,ey1-r),90); arc((ex0+r,ey1-r),(ex0+r,ey1),90)
for h in HOLES:
    if h[0]+3.8>EDGE[1]: continue
    hx,hy=K(*h)
    s=pcbnew.PCB_SHAPE(board); s.SetShape(pcbnew.SHAPE_T_CIRCLE); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(MM(0.1))
    s.SetCenter(pcbnew.VECTOR2I(MM(hx),MM(hy))); s.SetEnd(pcbnew.VECTOR2I(MM(hx+3.8),MM(hy))); board.Add(s)
pcbnew.SaveBoard("placed.kicad_pcb",board)
json.dump(dict(tab=[tx0,ty,tx1],parts=parts,edge=[ex0,ey0,ex1,ey1],holes=[K(*h) for h in HOLES],inputs=inputs,outputs=outputs,
               pots={i+1:list(muxch[i]) for i in range(36)}),open("meta.json","w"))
print("parts",len(parts),"nets",len(nets))
