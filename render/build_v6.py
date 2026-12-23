import bpy,re,math,sys,os
HERE=os.path.dirname(os.path.abspath(__file__));OUT=os.path.join(HERE,'out');os.makedirs(OUT,exist_ok=True)
ASM=os.path.join(HERE,'..','hardware','enclosure','source','main.asm')
from mathutils import Vector,Matrix
M=.001
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.length_unit='MILLIMETERS'
def coll(n,p=None):
    c=bpy.data.collections.new(n);(p or sc.collection).children.link(c);return c
ST=coll('Studio');CM=coll('Cameras')
def lin(h):
    h=h.lstrip('#');f=lambda c:c/12.92 if c<=.04045 else((c+.055)/1.055)**2.4
    return tuple(f(int(h[i:i+2],16)/255)for i in(0,2,4))+(1,)
def mat(n,col,rough=.5,metal=0,bump=None,bevel=.0003,**kw):
    m=bpy.data.materials.new(n);m.use_nodes=True;nt=m.node_tree;b=nt.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=lin(col);b.inputs['Roughness'].default_value=rough;b.inputs['Metallic'].default_value=metal
    for k,v in kw.items():b.inputs[k.replace('_',' ')].default_value=v
    m.diffuse_color=lin(col);last=None
    if False:
        bv=nt.nodes.new('ShaderNodeBevel');bv.samples=4;bv.inputs['Radius'].default_value=bevel;last=bv.outputs[0]
    if bump:
        tc=nt.nodes.new('ShaderNodeTexCoord');no=nt.nodes.new('ShaderNodeTexNoise');no.inputs['Scale'].default_value=bump[0];no.inputs['Detail'].default_value=2;bp=nt.nodes.new('ShaderNodeBump');bp.inputs['Strength'].default_value=bump[1];bp.inputs['Distance'].default_value=.0001
        nt.links.new(tc.outputs['Object'],no.inputs['Vector']);nt.links.new(no.outputs[0],bp.inputs['Height'])
        if last:nt.links.new(last,bp.inputs['Normal'])
        last=bp.outputs[0]
    if last:nt.links.new(last,b.inputs['Normal'])
    return m
ME={}
def mesh(f,mats,floor=None,ang=32,bev=0,P=''):
    "Load a part once. floor=(z0,z1) gives its recessed, upward faces the second material"
    bpy.ops.wm.stl_import(filepath=os.path.join(HERE,'meshes',f+'.stl'),global_scale=M);o=bpy.context.selected_objects[0];me=o.data;bpy.context.view_layer.update();me.transform(o.matrix_world.copy());bpy.data.objects.remove(o)
    import bmesh;bm=bmesh.new();bm.from_mesh(me);bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=2e-6);bmesh.ops.dissolve_limit(bm,angle_limit=.0005,verts=bm.verts,edges=bm.edges);
    if bev:
        bm.normal_update();es=[e for e in bm.edges if len(e.link_faces)==2 and e.calc_face_angle(0)>.6];bmesh.ops.bevel(bm,geom=es,offset=bev*M,offset_type='OFFSET',segments=3,profile=.5,affect='EDGES',clamp_overlap=True)
    bm.to_mesh(me);bm.free()
    for m in mats:me.materials.append(m)
    if floor:
        for p in me.polygons:
            if p.normal.z>.9 and floor[0]*M<p.center.z<floor[1]*M:p.material_index=1
    me.shade_smooth();me.set_sharp_from_angle(angle=math.radians(ang))
    for p in me.polygons:
        if max(abs(c)for c in p.normal)>.9998:p.use_smooth=False
    me.name=P+f;ME[P+f]=me;return me
def put(n,f,c,loc=(0,0,0),rot=0):
    o=bpy.data.objects.new(n,ME[f]);o.location=[v*M for v in loc];o.rotation_euler.z=math.radians(rot);c.objects.link(o);return o
box={}
for l in open(os.path.join(HERE,'bodies_v6.txt')):
    m=re.match(r'"([^"]+)": about x ([-\d.]+)\.\.([-\d.]+), y ([-\d.]+)\.\.([-\d.]+), z ([-\d.]+)\.\.([-\d.]+)',l)
    if m:box[m[1]]=[float(x)for x in m.groups()[1:]]
mid=lambda b:((b[0]+b[1])/2,(b[2]+b[3])/2)
ang={}
for m in re.finditer(r'joint \w+ = revolute\([^,]*, ([a-z_]+(?:\[\d+\])?)\.seat, limit: [^,]*, at: ([-\d.]+)',open(ASM).read()):ang[m[1]]=float(m[2])
name={m[2]:m[1] for m in re.finditer(r'joint (\w+) = revolute\([^,]*, ([a-z_]+(?:\[\d+\])?)\.seat',open(ASM).read())}

WK=mat('White key','#efeee9',.22,bevel=.0005,Coat_Weight=.3)
BL=mat('Black key','#161719',.34,bevel=.0006)
JC=mat('Socket metal','#8e9094',.25,1);RB=mat('Rubber','#101011',.8)
LT=mat('Light grey marking','#d6d8da',.5);BK=mat('Black marking','#151617',.5);INK=mat('Dark print on silver','#0c0c0d',.6)
GLS=mat('Screen glass','#020203',.3,IOR=1.2)
def glow(n,col,s):
    m=bpy.data.materials.new(n);m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=col;b.inputs['Emission Color'].default_value=col;b.inputs['Emission Strength'].default_value=s;return m
WAVE=glow('Screen trace',(.85,.9,.92,1),3.5)
FIN={
 'Black':dict(P='b_',case=mat('Black anodized aluminum','#3f4043',.44,1,bump=(2600,.22)),groove=mat('Groove, black','#202123',.6,.6),
  ink=LT,knob=mat('Knob, dark','#26272a',.42),pk=LT,big=mat('Knob, mid grey metal','#56585c',.5,1,bump=(2600,.15)),pb=BK,
  ri=mat('Input collar, black','#232427',.45),ro=mat('Output collar, light','#c4c6c9',.35,.6),base=mat('Base, black','#38393c',.5,1),
  ts=mat('Touch strip, black','#1c1d1f',.52),tn=LT),
 'Silver':dict(P='s_',case=mat('Natural aluminum, bead blasted','#a7abb0',.46,1,bump=(2600,.2)),groove=mat('Groove, silver','#8f9296',.5,1),
  ink=INK,knob=mat('Knob, charcoal plastic','#2f3032',.42),pk=LT,big=mat('Knob, charcoal metal','#343538',.4,1,bump=(2600,.12)),pb=LT,
  ri=mat('Input collar, silver unit','#232426',.45),ro=mat('Output collar, silver unit','#808286',.35,.6),base=mat('Base, silver','#b9bcc0',.45,1),
  ts=mat('Touch strip, silver unit','#232426',.52),tn=LT)}
def unit(title,F,ox,cables):
    P=F['P'];SY=coll('MS-30 '+title);KN=coll('Knobs '+title,SY);JK=coll('Patch points '+title,SY);KY=coll('Keys '+title,SY);CB=coll('Patch cables '+title,SY)
    root=bpy.data.objects.new(title+' MS-30',None);root.location.x=ox*M;SY.objects.link(root);root.empty_display_size=.05
    def p(n,f,c,loc=(0,0,0),rot=0):
        o=put(n+' '+title,P+f,c,loc,rot);o.parent=root;return o
    def L(f,mats,floor=None,ang=32,bev=0):return mesh(f,mats,floor,ang,bev,P)
    def aligned(f,n,mats,floor=None,at=None):
        b=box[at or f];me=L(f,mats,floor);v=[q.co for q in me.vertices];lo=[min(q[k]for q in v)/M for k in range(3)];p(n,f,SY,(b[0]-lo[0],b[2]-lo[1],b[4]-lo[2]))
    L('synth_shell',[F['case'],F['groove']],(17.0,17.9));p('Case','synth_shell',SY)
    L('synth_base',[F['base']]);p('Base plate','synth_base',SY)
    L('synth_print',[F['ink']]);p('Lettering','synth_print',SY);L('synth_name',[F['ink']]);p('MS-30 name','synth_name',SY,(0,0,.08))
    aligned('key_print','Touch label',[F['ink']]);aligned('strip','Touch strip',[F['ts'],F['tn']],(16.3,17.15))
    aligned('screen','OLED screen',[GLS,WAVE],(17.6,17.75))
    aligned('synth_board','Main board rev C',[PCB]);aligned('tray','Board tray',[TR])
    L('knobs0',[F['knob'],F['pk']],(4.9,5.9));L('light_knobs0',[F['big'],F['pb']],(4.9,5.9));L('high_knob',[F['big'],F['pb']],(5.9,6.3));L('low_knob',[F['big'],F['pb']],(5.9,6.3))
    for k,b in box.items():
        r=k.split('[')[0]
        if r in('knobs','light_knobs','high_knob','low_knob'):x,y=mid(b);p('Knob '+name[k].replace('_',' '),r+'0'if r.endswith('s')else r,KN,(x,y,b[4]),ang[k])
    L('in_rings0',[F['ri']]);L('out_rings0',[F['ro']]);L('in_jacks0',[JC]);L('lights0',[L0])
    J={}
    for k,b in box.items():
        r=k.split('[')[0]
        if r in('in_rings','out_rings'):x,y=mid(b);J[(round(x),round(y))]=(x,y);p(('Input'if r[0]=='i'else'Output')+' collar',r+'0',JK,(x,y,b[4]))
        if r in('in_jacks','out_jacks'):x,y=mid(b);p('Socket',"in_jacks0",JK,(x,y,18))
        if r=='lights':
            x,y=mid(b);o=p('Light','lights0',JK,(x,y,18))
            if k in('lights[0]','lights[3]'):o.data=o.data.copy();o.data.materials[0]=L1
        if r=='synth_feet':
            if P+'synth_feet0'not in ME:L('synth_feet0',[RB])
            x,y=mid(b);p('Foot','synth_feet0',SY,(x,y,-2))
    for t in'cdefgab':L(f'key_{t}0',[WK],bev=.5)
    L('key_top',[WK],bev=.5);L('black_keys0',[BL],bev=.7)
    for k,b in box.items():
        r=k.split('[')[0]
        if r.startswith('key_')and r not in('key_board','key_print'):p('White '+k[4:],r+'0'if r!='key_top'else r,KY,(mid(b)[0],b[2]+68.12,0))
        if r=='black_keys':p('Black key','black_keys0',KY,(mid(b)[0],b[2]+27.5,0))
    def cable(n,a,b,col,h=62,side=0,free=None):
        m=mat('Cable '+n+' '+title,col,.48);pa=J[a];ends=[pa]+([J[b]]if b else[])
        for q in ends:
            for f in('plug','neck','tip'):o=put('Plug '+title,f,CB,(q[0],q[1],18));o.parent=root
        cu=bpy.data.curves.new('Cable '+n,'CURVE');cu.dimensions='3D';cu.bevel_depth=1.45*M;cu.bevel_resolution=6;cu.resolution_u=40;cu.materials.append(m);sp=cu.splines.new('BEZIER')
        if b:
            q=J[b];pts=[((pa[0],pa[1],39),(0,0,h*.75)),((q[0],q[1],39),(0,0,-h*.75))]
        else:pts=free
        sp.bezier_points.add(len(pts)-1)
        for bp,(pt,d) in zip(sp.bezier_points,pts):
            bp.co=[v*M for v in pt];bp.handle_right=[(v+w)*M for v,w in zip(pt,d)];bp.handle_left=[(v-w)*M for v,w in zip(pt,d)]
        if b and side:
            bp=sp.bezier_points;bp[0].handle_right.x+=side*M;bp[1].handle_left.x+=side*M
        o=bpy.data.objects.new('Cable '+n+' '+title,cu);CB.objects.link(o);o.parent=root
    g=lambda c,r:min(J,key=lambda k:abs(k[0]-(81.25+25*c))+abs(k[1]-(62.5-31.25*r)))
    for c in cables:
        n,a,b,col,h,side=c;cable(n,g(*a),g(*b),col,h,side)
PCB=mat('Circuit board and parts','#121314',.45,.3);TR=mat('Tray plastic','#1d1e20',.55)
def cyl(n,r,z0,z1,m,seg=40):
    bpy.ops.mesh.primitive_cylinder_add(vertices=seg,radius=r*M,depth=(z1-z0)*M,location=(0,0,(z0+z1)/2*M));o=bpy.context.object;me=o.data;me.transform(o.matrix_basis);bpy.data.objects.remove(o);me.materials.append(m);me.shade_smooth();me.set_sharp_from_angle(angle=.6);ME[n]=me
PL=mat('Plug body','#1a1b1c',.38)
cyl('plug',4.2,1.6,17,PL);cyl('neck',2.4,17,23,PL);cyl('tip',1.72,-3,1.7,JC)
def led(n,s):
    m=bpy.data.materials.new(n);m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(1,.25,.08,1);b.inputs['Emission Color'].default_value=(1,.13,.025,1);b.inputs['Emission Strength'].default_value=s;b.inputs['Roughness'].default_value=.3;return m
L1=led('Light, on',14);L0=led('Light, off',.05)
unit('Black',FIN['Black'],-280,[('white',(2,3),(1,0),'#e9e7e1',58,-6),('grey',(1,2),(2,1),'#85878b',44,10),('black',(6,2),(0,3),'#1d1e20',66,0),('orange',(5,3),(3,0),'#e2572b',62,8)])
unit('Silver',FIN['Silver'],280,[('orange',(0,2),(2,0),'#e2572b',54,6),('black',(1,3),(4,1),'#1d1e20',62,-8),('white',(3,2),(6,1),'#e9e7e1',50,0)])
# studio: a seamless sweep
fl=-2*M-1e-5
W=mat('Backdrop, dark satin','#1b1c1f',.2,bevel=0,IOR=2.0)
prof=[(-4,0)]+[(1.0+.9*math.sin(a),.9-.9*math.cos(a))for a in[i*math.pi/2/24 for i in range(25)]]+[(1.9,3.2)]
vs=[(x,y,z+fl)for y,z in prof for x in(-16,16)];fs=[(2*i,2*i+1,2*i+3,2*i+2)for i in range(len(prof)-1)]
me=bpy.data.meshes.new('Backdrop');me.from_pydata(vs,[],fs);me.materials.append(W);me.shade_smooth();ST.objects.link(bpy.data.objects.new('Backdrop',me))
def area(n,loc,at,size,power,col=(1,1,1)):
    l=bpy.data.lights.new(n,'AREA');l.shape='RECTANGLE';l.size,l.size_y=size;l.energy=power;l.color=col;o=bpy.data.objects.new(n,l);o.location=loc;o.rotation_euler=(Vector(at)-Vector(loc)).to_track_quat('-Z','Y').to_euler();ST.objects.link(o);return o
area('Key softbox',(-1.2,.45,1.3),(0,-.05,0),(1.3,.8),24,(1,.965,.92))
area('Back strip',(.25,1.05,.85),(0,0,0),(2.4,.25),26,(.93,.965,1))
area('Front fill',(1.1,-1.5,1.0),(0,-.05,0),(1.1,1.1),10)
area('Backdrop glow',(0,.7,1.8),(0,1.7,.6),(3.6,.5),24,(.95,.97,1))
# the floor gets its own dimmer copies of the lights, so reflections can be tuned without touching the synth
bd=bpy.data.objects['Backdrop']
syn=bpy.data.collections.new('Lights synth only');syn.objects.link(bd);syn.collection_objects[0].light_linking.link_state='EXCLUDE'
flo=bpy.data.collections.new('Lights floor only');flo.objects.link(bd)
for n,k in(('Key softbox',.16),('Back strip',.2)):
    o=bpy.data.objects[n];q=o.copy();q.data=o.data.copy();q.name=q.data.name=n+' (floor reflection)';q.data.energy*=k;ST.objects.link(q)
    o.light_linking.receiver_collection=syn;q.light_linking.receiver_collection=flo
q=area('Overhead (floor reflection)',(0,.1,3.0),(0,.1,0),(2.6,1.2),9,(.95,.97,1));q.light_linking.receiver_collection=flo
w=bpy.data.worlds.new('Studio');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.8,.85,.9,1);w.node_tree.nodes['Background'].inputs[1].default_value=.18
def cam(n,loc,at,lens,f,focus,res=(2400,1500)):
    c=bpy.data.cameras.new(n);c.lens=lens;c.clip_start=.005;c.dof.use_dof=True;c.dof.aperture_fstop=f;o=bpy.data.objects.new(n,c);o.location=loc;o.rotation_euler=(Vector(at)-Vector(loc)).to_track_quat('-Z','Y').to_euler();CM.objects.link(o)
    e=bpy.data.objects.new(n+' focus',None);e.empty_display_size=.01;e.location=focus;CM.objects.link(e);c.dof.focus_object=e;return o

hero=cam('1 Pair',(-.55,-1.72,1.12),(0,-.075,0),66,11,(-.05,-.04,.02))
cam('2 Pair from above',(0,-.069,3.4),(0,-.0689,0),100,16,(0,0,.018))
cam('3 Silver',(-.22,-.86,.55),(.275,-.055,0),62,8,(.23,-.05,.02))
cam('4 Black screen and filters',(-.66,-.46,.31),(-.385,-.015,.012),72,6.3,(-.42,-.04,.02))
cam('5 Low along both',(-1.25,-.62,.24),(-.02,-.02,.01),56,7.1,(-.42,-.08,.02))
cam('6 Silver patch bay',(.80,-.36,.27),(.44,.0,.025),80,5.6,(.43,-.01,.03))
sc.camera=hero;sc.render.engine='CYCLES';cy=sc.cycles;cy.samples=4096;cy.adaptive_min_samples=128;cy.device='GPU';cy.use_adaptive_sampling=True;cy.adaptive_threshold=.005;cy.use_denoising=True;cy.denoiser='OPENIMAGEDENOISE';cy.denoising_input_passes='RGB_ALBEDO_NORMAL';cy.denoising_prefilter='ACCURATE';cy.max_bounces=12;cy.glossy_bounces=8;cy.sample_clamp_indirect=10
sc.render.resolution_x,sc.render.resolution_y=3840,2160;sc.render.filepath='//MS-30 render.png';sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB';sc.render.image_settings.color_depth='16'
try:sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast'
except Exception as e:print(e)
names=['1 Pair','2 Pair from above','3 Silver','4 Black screen and filters','5 Low along both','6 Silver patch bay']
for i,n in enumerate(names):
    k=sc.timeline_markers.new(n[2:],frame=i+1);k.camera=bpy.data.objects[n]
sc.frame_start,sc.frame_end=1,len(names)
t=bpy.data.texts.new('Use my GPU.py');t.write('''# Press the Run button once. Turns on every graphics chip Cycles can use on this computer.
import bpy
p=bpy.context.preferences.addons["cycles"].preferences
for kind in ("METAL","OPTIX","CUDA","HIP","ONEAPI"):
    try:p.compute_device_type=kind
    except TypeError:continue
    p.get_devices()
    found=[d for d in p.devices if d.type==kind]
    if found:
        for d in p.devices:d.use=d.type==kind
        bpy.context.scene.cycles.device="GPU"
        bpy.ops.wm.save_userpref()
        print("Rendering on",[d.name for d in found]);break
else:print("No graphics chip found, rendering on the processor")
''')
t=bpy.data.texts.new('Render all views.py');t.write('''# Press the Run button. Renders every camera with Cycles on the graphics chip, into a folder on the Desktop.
# Blender does not respond while it works. Lower SAMPLES to 512 for a quicker set.
SAMPLES=1024
import bpy,os
s=bpy.context.scene;s.render.engine="CYCLES";s.cycles.samples=SAMPLES
p=bpy.context.preferences.addons["cycles"].preferences
s.cycles.device="CPU"
for kind in ("METAL","OPTIX","CUDA","HIP","ONEAPI"):
    try:p.compute_device_type=kind
    except TypeError:continue
    p.get_devices()
    if any(d.type==kind for d in p.devices):
        for d in p.devices:d.use=d.type==kind
        s.cycles.device="GPU";break
out=os.path.join(os.path.expanduser("~"),"Desktop","MS-30 renders");os.makedirs(out,exist_ok=True)
for m in sorted(s.timeline_markers,key=lambda m:m.frame):
    s.frame_set(m.frame);s.camera=m.camera
    s.render.filepath=os.path.join(out,m.camera.name+".png")
    bpy.ops.render.render(write_still=True)
print("Saved to",out)
''')
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT,'MS-30.blend'),compress=True)
