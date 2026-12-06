"""Local, lossless source armature hierarchy cache. No mesh or protected pack assets."""
import math,struct
def text(s):
    b=s.encode('utf-8')
    return struct.pack('<I',len(b))+b
def encode(rigs):
    armatures=[(name,rig['armature']) for name,rig in sorted(rigs.items()) if 'armature' in rig]
    out=bytearray(b'EFRG\x01\x00\x00\x00')+struct.pack('<I',len(armatures))
    for name,arm in armatures:
        ids=arm['joints']; roots=arm['hierarchy']
        if len(roots)!=1 or not ids or len(set(ids))!=len(ids) or len(ids)>128:
            raise ValueError('invalid armature '+name)
        index={n:i for i,n in enumerate(ids)}; rows=[]; seen=set()
        def visit(node,parent):
            n=node['name']; m=node['transform']
            if n in seen or n not in index or len(m)!=16 or not all(math.isfinite(v) for v in m):
                raise ValueError('invalid joint '+n)
            seen.add(n); i=len(rows); rows.append((n,index[n],parent,m))
            for child in node.get('children',[]):visit(child,i)
        visit(roots[0],-1)
        if seen!=set(ids):raise ValueError('incomplete hierarchy '+name)
        out+=text(name)+struct.pack('<I',len(rows))
        for n,j,p,m in rows:
            out+=text(n)+struct.pack('<Ii16d',j,p,*m)
    return bytes(out)
if __name__=='__main__':
    import pathlib,sys
    fixture={'entity/test':{'armature':{'joints':['Root','Tool_R','Arm_R'],'hierarchy':[{'name':'Root','transform':[1,0,0,0,0,0,-1,0,0,1,0,0,0,0,0,1],'children':[{'name':'Arm_R','transform':[1,0,0,1,0,1,0,0,0,0,1,0,0,0,0,1],'children':[{'name':'Tool_R','transform':[1,0,0,2,0,1,0,0,0,0,1,0,0,0,0,1]}]}]}]}}}
    pathlib.Path(sys.argv[1]).write_bytes(encode(fixture))
