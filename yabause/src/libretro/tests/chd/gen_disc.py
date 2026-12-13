import struct, sys, os
# Writes synthetic Saturn discs (cue + bin) and the expected FAD layout.
# A sector holds its own FAD so a misplaced read is visible.
# tracks: list of (type, pregap_mode, pregap, frames_index1)
# pregap_mode: 'idx0' stored in bin, 'cmd' PREGAP command (not stored), None
def bcd(x): return ((x//10)<<4)|(x%10)
def msf(f): return bcd(f//4500), bcd((f//75)%60), bcd(f%75)
def sector(fad, ttype, tno):
    if ttype=='AUDIO':
        return struct.pack('<I',fad)*(2352//4)
    if ttype=='MODE1/2048':
        return struct.pack('<I',fad)*(2048//4)
    if ttype=='MODE2/2336':
        return struct.pack('<I',fad)*(2336//4)
    s=bytearray(2352)
    s[0]=0; s[1:11]=b'\xff'*10; s[11]=0
    m,se,fr=msf(fad); s[12]=m;s[13]=se;s[14]=fr
    s[15]=1 if ttype=='MODE1/2352' else 2
    pay=struct.pack('<II',fad,tno)*((2352-16)//8)
    s[16:16+len(pay)]=pay
    return bytes(s)
def build(name, tracks, single):
    fad=150
    cue=[]; truth=[]  # (fad, track, kind) kind: 'data','zero'
    toc=[]
    f=open(name+'.bin','wb') if single else None
    if single: cue.append('FILE "%s.bin" BINARY'%name)
    off=0
    for i,tr in enumerate(tracks):
        tt,pm,pg,fr=tr[:4]; post=tr[4] if len(tr)>4 else 0
        tno=i+1
        if not single:
            fn='%s_%02d.bin'%(name,tno); f=open(fn,'wb'); off=0
            cue.append('FILE "%s" BINARY'%fn)
        cue.append('  TRACK %02d %s'%(tno,tt))
        if pm=='cmd':
            cue.append('    PREGAP %02d:%02d:%02d'%(pg//4500,(pg//75)%60,pg%75))
            for k in range(pg): truth.append((fad,'zero')); fad+=1
        if pm=='idx0':
            o=off; cue.append('    INDEX 00 %02d:%02d:%02d'%(o//4500,(o//75)%60,o%75))
            for k in range(pg): f.write(sector(fad,tt,tno)); truth.append((fad,'data',tt)); fad+=1; off+=1
        o=off; cue.append('    INDEX 01 %02d:%02d:%02d'%(o//4500,(o//75)%60,o%75))
        toc.append(fad)
        for k in range(fr): f.write(sector(fad,tt,tno)); truth.append((fad,'data',tt)); fad+=1; off+=1
        if post:
            cue.append('    POSTGAP %02d:%02d:%02d'%(post//4500,(post//75)%60,post%75))
            for k in range(post): truth.append((fad,'zero')); fad+=1
        if not single: f.close()
    if single: f.close()
    open(name+'.cue','w').write('\r\n'.join(cue)+'\r\n')
    with open(name+'.truth','w') as t:
        t.write('LEADOUT %d\n'%fad)
        for i,x in enumerate(toc): t.write('TOC %d %d\n'%(i+1,x))
        for e in truth: t.write('S %d %s %s\n'%(e[0],e[1],e[2] if len(e)>2 else '-'))
cases={
 'postg': [('MODE1/2352',None,0,400,0),('AUDIO','idx0',150,300,75),('AUDIO','cmd',60,200,0),('AUDIO',None,0,100,40)],
 'nights': [('MODE1/2352',None,0,600),('MODE2/2352','idx0',225,300),('AUDIO','idx0',150,400),('AUDIO','idx0',150,200)],
 'pgcmd':  [('MODE1/2352',None,0,500),('AUDIO','cmd',150,300),('AUDIO','idx0',75,250),('AUDIO','cmd',33,123)],
 'cooked': [('MODE1/2048',None,0,333),('MODE2/2336','idx0',150,201),('AUDIO','idx0',150,150)],
 'mono':   [('MODE1/2352',None,0,777)],
}
import sys
for n,t in cases.items():
    if len(sys.argv)>1 and n not in sys.argv[1:]: continue
    build(n+'_s',t,True); build(n+'_m',t,False)
