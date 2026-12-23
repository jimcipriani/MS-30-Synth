import bpy,sys
import os
BLEND=os.path.join(os.path.dirname(os.path.abspath(__file__)),'out','MS-30.blend')
bpy.ops.wm.open_mainfile(filepath=BLEND)
pc,sp,out=sys.argv[1:4];out=os.path.abspath(out)
s=bpy.context.scene
for c in bpy.data.collections:
    if 'Silver' in c.name or c.name=='Patch cables Black': c.hide_render=True
for o in bpy.data.objects:
    if 'Silver' in o.name and o.type!='CAMERA': o.hide_render=True
cam=bpy.data.cameras.new('Top black');cam.type='ORTHO';cam.ortho_scale=.535;cam.clip_start=.005
o=bpy.data.objects.new('Top black',cam);s.collection.objects.link(o);o.location=(-.28,-.069,2.0);o.rotation_euler=(0,0,0)
s.timeline_markers.clear();s.camera=o
s.render.resolution_x,s.render.resolution_y=3840,2304;s.render.resolution_percentage=int(pc)
s.cycles.device='CPU';s.cycles.samples=int(sp);s.cycles.adaptive_min_samples=min(32,int(sp));s.cycles.adaptive_threshold=.015
s.render.image_settings.color_depth='8';s.render.filepath=out
bpy.ops.render.render(write_still=True);print('DONE')
