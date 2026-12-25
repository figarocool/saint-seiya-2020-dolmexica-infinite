import subprocess,sys,glob
from PIL import Image,ImageDraw
nn=sys.argv[3:]; ini,passo=float(sys.argv[1]),int(sys.argv[2])
o=Image.new('RGB',(1920,190*len(nn)))
for r,n in enumerate(nn):
    subprocess.run(f'rm -rf f31/v{n}; mkdir f31/v{n}; ffmpeg -loglevel error -y -ss {ini} -i mossf/{n}-d.mp4 -t 3 -vf "select=not(mod(n\\,{passo})),scale=320:180" -vsync 0 f31/v{n}/%03d.png',shell=True)
    for k,f in enumerate(sorted(glob.glob(f'f31/v{n}/*.png'))[:9]):
        i=Image.open(f).convert('RGB').crop((0,0,210,180)); ImageDraw.Draw(i).text((4,30),n+' '+str(k),(255,255,0)); o.paste(i,(k*213,r*190))
o.save('d.png')
