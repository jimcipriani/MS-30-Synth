# The plugin's face: the same scene and camera, cropped to the instrument, with everything that moves left out
import bpy,sys,math
import os
BLEND=os.path.join(os.path.dirname(os.path.abspath(__file__)),'out','MS-30.blend')
bpy.ops.wm.open_mainfile(filepath=BLEND)
W,sp,out=int(sys.argv[1]),int(sys.argv[2]),os.path.abspath(sys.argv[3])
s=bpy.context.scene
for c in bpy.data.collections:
    if 'Silver' in c.name or c.name=='Patch cables Black': c.hide_render=True
for o in bpy.data.objects:
    if 'Silver' in o.name and o.type!='CAMERA': o.hide_render=True
seen=set()
for o in list(bpy.data.objects):
    if o.type!='MESH' or 'Black' not in o.name or not o.name.startswith(('Knob','OLED','Light','Touch strip')) : continue
    me=o.data
    if me.name in seen: continue
    seen.add(me.name)
    b=[me.vertices[i].co for i in range(len(me.vertices))]
    print(o.name,me.name,[m.name for m in me.materials],'r',round(max(v.x for v in b)*1000,2),'z',round(min(v.z for v in b)*1000,2),round(max(v.z for v in b)*1000,2))
    if len(me.materials)>1:
        vs=[me.vertices[i].co for p in me.polygons if p.material_index==1 for i in p.vertices]
        print('   mark x',round(min(v.x for v in vs)*1000,2),round(max(v.x for v in vs)*1000,2),'y',round(min(v.y for v in vs)*1000,2),round(max(v.y for v in vs)*1000,2))
# caps over the pointer grooves, so the pointers can turn
for o in list(bpy.data.objects):
    if o.type=='MESH' and o.name.startswith('Knob ') and 'Black' in o.name:
        me=o.data;top=max(v.co.z for v in me.vertices);R=max(math.hypot(v.co.x,v.co.y) for v in me.vertices)
        key='cap_'+me.name
        if key not in bpy.data.meshes:
            flat=[math.hypot(me.vertices[i].co.x,me.vertices[i].co.y) for p in me.polygons for i in p.vertices if p.normal.z>.99 and abs(p.center.z-top)<2e-5]
            r=max(flat);print(key,'R',round(R*1000,2),'flat top',round(r*1000,2))
            zr=max(v.co.z for v in me.vertices if math.hypot(v.co.x,v.co.y)>R-5e-6);n=128;e=3e-5;C=lambda q,z:[(q*math.cos(i*math.tau/n),q*math.sin(i*math.tau/n),z) for i in range(n)]
            print('   rim z',round(zr*1000,2));m=bpy.data.meshes.new(key);m.from_pydata(C(r,top+e)+C(R+e,zr+e)+C(R+e,max(0,zr-.0012)),[],[list(range(n))]+[[k*n+i,(k+1)*n+i,(k+1)*n+(i+1)%n,k*n+(i+1)%n] for k in(0,1) for i in range(n)]);m.validate()
            for q in m.polygons:q.use_smooth=len(q.vertices)==4
            m.set_sharp_from_angle(angle=.5);m.materials.append(me.materials[0])
        if len(o.data.materials)>1:o.data.materials[1]=o.data.materials[0]
        c=bpy.data.objects.new('Cap',bpy.data.meshes[key]);c.matrix_world=o.matrix_world.copy();s.collection.objects.link(c)
    if o.type=='MESH' and 'Black' in o.name and (o.name.startswith('OLED') or o.name.startswith('Touch strip')) and len(o.data.materials)>1:
        o.data=o.data.copy();o.data.materials[1]=o.data.materials[0]
off=bpy.data.materials.new('Light off');off.use_nodes=True;b=off.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(.05,.012,.008,1);b.inputs['Roughness'].default_value=.35
for o in bpy.data.objects:
    if o.type=='MESH' and o.name.startswith('Light') and 'Black' in o.name: o.data=o.data.copy();o.data.materials.clear();o.data.materials.append(off)
cam=bpy.data.cameras.new('Skin');cam.type='ORTHO';cam.ortho_scale=.5;cam.clip_start=.005
o=bpy.data.objects.new('Skin',cam);s.collection.objects.link(o);o.location=(-.28,-.06875,2.0)
s.timeline_markers.clear();s.camera=o
s.render.resolution_x,s.render.resolution_y=2400,1410;s.render.resolution_percentage=round(W/24)
s.cycles.device='CPU';s.cycles.samples=sp;s.cycles.adaptive_min_samples=min(32,sp);s.cycles.adaptive_threshold=.015
s.render.image_settings.color_depth='8';s.render.filepath=out
if sp: bpy.ops.render.render(write_still=True)
print('DONE')
