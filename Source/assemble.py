# Cross-assemble GCC's Microsoft ABI output using LLVM's Windows COFF backend.
from ctypes import *
import sys,re
lib=CDLL("libLLVM-19.so")
p=c_void_p
s=c_char_p
i=c_int
def call(name,ret,*args):
 f=getattr(lib,"LLVM"+name)
 f.argtypes=[t for t,v in args]; f.restype=ret
 return f(*(v for t,v in args))
for name in ['TargetInfo','Target','TargetMC','AsmPrinter','AsmParser']:
 call("InitializeX86"+name,None)
triple=b"x86_64-pc-windows-msvc"
target=p(); err=s()
assert not call("GetTargetFromTriple",i,(s,triple),(p,byref(target)),(p,byref(err))),err.value
tm=call("CreateTargetMachine",p,(p,target),(s,triple),(s,b"generic"),(s,b""),(i,2),(i,0),(i,0))
m=call("ModuleCreateWithName",p,(s,b"application"))
call("SetTarget",None,(p,m),(s,triple))
src=[]
for line in open(sys.argv[1]):
 a=line.strip()
 if a.startswith(('.file','.type','.size','.ident','.section\t.note','.local')):continue
 if a.startswith('.section\t.rodata'):line='.section .rdata,"dr"\n'
 line=line.replace('@PLT','')
 if a.startswith(".comm"):line=line.rsplit(",",1)[0]+",4\n"
 src.append(line)
asm=''.join(src).encode()
call("SetModuleInlineAsm2",None,(p,m),(s,asm),(c_size_t,len(asm)))
assert not call("TargetMachineEmitToFile",i,(p,tm),(p,m),(s,sys.argv[2].encode()),(i,1),(p,byref(err))),err.value
