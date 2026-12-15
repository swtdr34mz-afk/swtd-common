import sys; from PIL import Image,ImageDraw
ims=[(r,Image.open(f'/tmp/k/{r}.png').convert('RGB')) for r in sys.argv[2:]]
w=max(i.width for _,i in ims); rows=[]
for r,i in ims:
    i=i.resize((min(w,700),int(i.height*min(w,700)/i.width))); c=Image.new('RGB',(720,i.height+26),(20,20,20)); c.paste(i,(10,24)); ImageDraw.Draw(c).text((10,5),r,fill=(255,255,255)); rows.append(c)
H=sum(c.height for c in rows); out=Image.new('RGB',(720,H)); y=0
for c in rows: out.paste(c,(0,y)); y+=c.height
out.save(sys.argv[1])
