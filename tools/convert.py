#!/usr/bin/env python3
"""Lossless source-space EFAC v1 cache; not Bedrock rendering data."""
import argparse, collections, hashlib, json, math, pathlib, struct, zipfile
import rig_cache
SHA='e8029554e4056da805edd4a86b99fc872c9ec4e6b4d2e7658a4184a6f8754e43'
PREFIX='assets/epicfight/animmodels/'
def canonical(x):
    return json.dumps(x,sort_keys=True,separators=(',',':'),ensure_ascii=False,allow_nan=False).encode()
def string(s):
    b=s.encode();return struct.pack('<I',len(b))+b
def encode(clips):
    cache=bytearray(b'EFAC\x01\x00\x00\x00')+struct.pack('<I',len(clips))
    for path,d in sorted(clips.items()):
        cache+=string(path)+struct.pack('<I',len(d['animation']))
        for track in d['animation']:
            name=track['name']; ts=track['time']; poses=track['transform']
            if not ts or len(ts)!=len(poses):raise ValueError('invalid track length')
            cache+=string(name)+struct.pack('<I',len(ts))
            for t,p in zip(ts,poses):
                if isinstance(p,list) and len(p)==16:kind=0;vals=p
                elif isinstance(p,dict) and set(p)=={'loc','rot','sca'} and tuple(map(len,(p['loc'],p['rot'],p['sca'])))==(3,4,3):
                    kind=1;vals=p['loc']+p['rot']+p['sca']
                else:raise ValueError('unknown transform')
                if not all(math.isfinite(v) for v in [t,*vals]):raise ValueError('nonfinite')
                cache+=struct.pack('<Bd'+'d'*len(vals),kind,t,*vals)
            cache+=string(canonical({k:v for k,v in track.items() if k not in ('name','time','transform')}).decode())
        cache+=string(canonical({k:v for k,v in d.items() if k!='animation'}).decode())
    return bytes(cache)
def decode(data):
    if data[:8]!=b'EFAC\x01\x00\x00\x00':raise ValueError('bad header')
    pos=8
    def read(fmt):
        nonlocal pos
        v=struct.unpack_from('<'+fmt,data,pos);pos+=struct.calcsize('<'+fmt);return v
    def text():
        nonlocal pos
        n,=read('I')
        if n>len(data)-pos:raise ValueError('truncated string')
        v=data[pos:pos+n].decode();pos+=n;return v
    count,=read('I');clips={}
    for _ in range(count):
        path=text();n,=read('I');tracks=[]
        for _ in range(n):
            name=text();m,=read('I');times=[];poses=[]
            for _ in range(m):
                kind,t=read('Bd');times.append(t)
                if kind==0:poses.append(list(read('16d')))
                elif kind==1:
                    v=read('10d');poses.append({'loc':list(v[:3]),'rot':list(v[3:7]),'sca':list(v[7:])})
                else:raise ValueError('bad key type')
            tracks.append({'name':name,'time':times,'transform':poses,**json.loads(text())})
        clips[path]={'animation':tracks,**json.loads(text())}
    if pos!=len(data):raise ValueError('trailing bytes')
    return clips
def convert(jar,out):
    if hashlib.sha256(jar.read_bytes()).hexdigest()!=SHA:raise ValueError('wrong reference SHA256')
    clips={};rigs={};metadata={};skills={};notices={}
    with zipfile.ZipFile(jar) as z:
        for p in sorted(z.namelist()):
            if p.startswith(PREFIX) and p.endswith('.json'):
                key=p[len(PREFIX):-5];d=json.loads(z.read(p))
                if key.startswith('animations/') and '/data/' not in key:clips[key[11:]]=d
                elif key.startswith('entity/'):rigs[key]=d
                else:metadata[key]=d
            elif p in ('LICENSE','LICENSE-ASSETS','assets/epicfight/LICENSE-ASSETS','assets/minecraft/LICENSE-ASSETS'):
                notices[p]=z.read(p).decode()
            elif p.startswith('data/epicfight/skill_parameters/') and p.endswith('.json'):skills[p]=json.loads(z.read(p))
    if len(clips)!=376 or skills['data/epicfight/skill_parameters/roll.json']['consumption']!=4.0:raise ValueError('unexpected inventory')
    cache=encode(clips)
    if decode(cache)!=clips:raise ValueError('lossy conversion')
    out.mkdir(parents=True,exist_ok=True)
    payloads={'animations.efac':cache,'rigs.json':canonical(rigs),'armatures.efrg':rig_cache.encode(rigs),'metadata.json':canonical(metadata),'skills.json':canonical(skills),'upstream-notices.json':canonical(notices)}
    for name,data in payloads.items():(out/name).write_bytes(data)
    report={'source_sha256':SHA,'clip_count':len(clips),'keyframes':sum(len(t['time']) for c in clips.values() for t in c['animation']),'rig_files':len(rigs),'metadata_files':len(metadata),'skill_files':len(skills),'non_strict_tracks':[[p,t['name']] for p,c in clips.items() for t in c['animation'] if any(a>=b for a,b in zip(t['time'],t['time'][1:]))],'assets':{n:hashlib.sha256(d).hexdigest() for n,d in payloads.items()}}
    (out/'inventory.json').write_bytes(canonical(report));return report
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('jar',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args();print(json.dumps(convert(a.jar,a.output),indent=2))
