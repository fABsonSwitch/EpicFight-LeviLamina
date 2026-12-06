import convert
fixture={'sword':{'animation':[{'name':'Hand_R','time':[0,0.25,0.25],'transform':[[1.0]*16,{'loc':[0,1,2],'rot':[0,0,0,1],'sca':[1,1,1]},[0]*16],'extra':True}],'meta':'source'}}
b=convert.encode(fixture)
assert convert.decode(b)==fixture
assert convert.encode(convert.decode(b))==b
for broken in (b'bad',b[:-1],b+b'x'):
    try: convert.decode(broken)
    except (ValueError,convert.struct.error,UnicodeError):pass
    else:raise AssertionError('invalid cache accepted')

# Cross-language regression: the Windows C++ importer reads actual Python encoder output.
if __name__=='__main__':
    import sys,pathlib
    if len(sys.argv)==2:pathlib.Path(sys.argv[1]).write_bytes(b)
