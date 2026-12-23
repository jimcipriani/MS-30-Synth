import bpy,sys,math
import os
BLEND=os.path.join(os.path.dirname(os.path.abspath(__file__)),'out','MS-30.blend')
from mathutils import Vector
kind,px,sp,out=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),os.path.abspath(sys.argv[4])
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
with bpy.data.libraries.load(BLEND) as (a,b):
    b.meshes=['b_high_knob','b_out_rings0','b_in_jacks0'];b.materials=['Black anodized aluminum']
M={m.name:m for m in bpy.data.meshes}
def mat(n,c,r,met=0):
    m=bpy.data.materials.new(n);m.use_nodes=True;p=m.node_tree.nodes['Principled BSDF'];p.inputs['Base Color'].default_value=(*c,1);p.inputs['Roughness'].default_value=r;p.inputs['Metallic'].default_value=met;return m
def add(n,d,loc=(0,0,0),sc=1,rz=0):
    o=bpy.data.objects.new(n,d);o.location=loc;o.scale=(sc,)*3;o.rotation_euler.z=math.radians(rz);s.collection.objects.link(o);return o
# units: 1 = tile width. A rounded square with continuous corners, 0.06 thick
n=5;pts=[];N=256
for i in range(N):
    t=i*math.tau/N;c,q=math.cos(t),math.sin(t);pts.append((.5*math.copysign(abs(c)**(2/n),c),.5*math.copysign(abs(q)**(2/n),q)))
def ring(k,z):return[(x*k,y*k,z) for x,y in pts]
R=[(1,-.06)]+[(1-.022*(1-math.cos(a)),-.022+.022*math.sin(a)) for a in [j*math.pi/2/8 for j in range(9)]]
v=[p for k,z in R for p in ring(k,z)];f=[[j*N+i,j*N+(i+1)%N,(j+1)*N+(i+1)%N,(j+1)*N+i] for j in range(len(R)-1) for i in range(N)]+[[(len(R)-1)*N+i for i in range(N)]]
m=bpy.data.meshes.new('tile');m.from_pydata(v,[],f);m.materials.append(mat('Tile',(.026,.027,.031),.42,.35))
for p in m.polygons:p.use_smooth=len(p.vertices)==4
add('Tile',m)
def knob(x,y,r,ang,body,mark):
    d=M['b_high_knob'].copy();d.materials[0]=body;d.materials[1]=mark
    # fill the cut pointer line with its own colour, raised a touch so it reads at small sizes
    add('Knob',d,(x,y,0),r/.0105,ang)
    bpy.ops.mesh.primitive_cube_add(size=1);o=bpy.context.object;w=r*wide;l=r*.80;o.scale=(w,l,.02*r/.2)
    a=math.radians(ang);q=r*.54;z=.00655*r/.0105
    o.location=(x-q*math.sin(a),y+q*math.cos(a),z);o.rotation_euler.z=a;o.data.materials.append(mark)
    b=o.modifiers.new('b','BEVEL');b.width=w*.3;b.segments=4;b.affect='VERTICES'
small=kind=='small';wide=.30 if small else .19
grey=mat('Knob grey',(.30,.315,.33) if small else (.19,.2,.21),.42,.45);dark=mat('Knob dark',(.028,.029,.032),.42);light=mat('Mark',(.86,.86,.84),.45);light.node_tree.nodes['Principled BSDF'].inputs['Emission Color'].default_value=(1,1,.98,1);light.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value=.12
if kind=='knob':
    knob(0,0,.29,-38,grey,light)
    l=mat('Lamp',(1,.2,.06),.4);p=l.node_tree.nodes['Principled BSDF'];p.inputs['Emission Color'].default_value=(1,.22,.07,1);p.inputs['Emission Strength'].default_value=2.2
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.028,location=(.335,.335,0));bpy.context.object.data.materials.append(l);bpy.ops.object.shade_smooth()
else:
    y,r,ex,ey,cr,sag=(.13,.185,.25,-.13,.045,.235) if small else (.135,.150,.235,-.13,.0265,.215);e=.215 if small else .195
    knob(-e,y,r,-38,grey,light);knob(e,y,r,-38,grey,light)
    for x in ([] if small else (-ex,ex)):
        d=M['b_out_rings0'].copy();rr=max(math.hypot(q.co.x,q.co.y) for q in d.vertices)
        add('Collar',d,(x,ey,0),.062/rr)
    cu=bpy.data.curves.new('Cable','CURVE');cu.dimensions='3D';cu.bevel_depth=cr;cu.bevel_resolution=10;cu.resolution_u=48;cu.use_fill_caps=True;cu.materials.append(light)
    sp_=cu.splines.new('BEZIER');sp_.bezier_points.add(1)
    for b,x,h in zip(sp_.bezier_points,(-ex,ex),(1,-1)):
        b.co=(x,ey,.05);d=Vector((.075*h,-sag,.02));b.handle_right=b.co+d*h if h>0 else b.co-Vector((-.075,-sag,.02));b.handle_left=b.co-d if h>0 else b.co+Vector((-.075,-sag,.02))
    add('Cable',cu)
    for x in(-ex,ex):
        bpy.ops.mesh.primitive_uv_sphere_add(radius=cr,location=(x,ey,.05));bpy.context.object.data.materials.append(light);bpy.ops.object.shade_smooth()
def area(loc,size,w):
    l=bpy.data.lights.new('L','AREA');l.size=size;l.energy=w;o=add('L',l,loc);o.rotation_euler=(-Vector(loc)).to_track_quat('-Z','Y').to_euler()
area((-1.1,1.7,2.0),.9,60);area((1.6,.2,2.2),1.6,16);area((0,0,4),3,22)
w=bpy.data.worlds.new('W');s.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.8,.85,.95,1);w.node_tree.nodes['Background'].inputs[1].default_value=.25
c=bpy.data.cameras.new('C');c.type='ORTHO';c.ortho_scale=1024/824;s.camera=add('C',c,(0,0,3))
s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=sp;s.cycles.use_denoising=True;s.render.film_transparent=True
s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
s.render.resolution_x=s.render.resolution_y=px;s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA';s.render.filepath=out
bpy.ops.render.render(write_still=True)
