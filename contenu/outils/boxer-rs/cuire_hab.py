import os
from habitacle import *
import cadran,time
t=time.time(); reset()
bpy.ops.wm.open_mainfile(filepath=os.path.abspath('habitacle.blend')); h=bpy.data.objects['HABITACLE']; s=bpy.context.scene
L=K.cuire(h,2048,'DIFFUSE',int(sys.argv[2]) if len(sys.argv)>2 else 96,6,{'DIRECT','INDIRECT'})[...,:4]; np.save('lum.npy',L); print('lumiere',time.time()-t)
c=K.cuire(h,4096,'DIFFUSE',2,4,{'COLOR'})[...,:3]; np.save('coul.npy',c.astype('f2')); print('couleur',time.time()-t)
