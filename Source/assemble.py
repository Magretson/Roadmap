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
locals_seen=set()
storage=[]
for line in open(sys.argv[1]):
 a=line.strip()
 if a.startswith(".local " ) or a.startswith(".local\t"):
    locals_seen.add(a.split()[1])
    continue
 if a.startswith(('.file','.type','.size','.ident','.section\t.note','.local')):continue
 if a.startswith('.section\t.rodata'):line='.section .rdata,"dr"\n'
 line=line.replace('@PLT','')
 if a.startswith(".comm"):
    # GNU ld's PE common symbols may lose their COFF alignment hints.
    # Use explicitly padded BSS and keep C file-local symbols private.
    name,size,alignment=(v.strip() for v in a.split(None,1)[1].split(","))
    if name not in locals_seen: storage.append(".globl "+name+"\n")
    storage.append(f".balign {int(alignment)}\n{name}:\n.zero {int(size)}\n")
    continue
 src.append(line)
if storage:
 src.append("\n.bss\n")
 src.extend(storage)
asm=''.join(src).encode()
call("SetModuleInlineAsm2",None,(p,m),(s,asm),(c_size_t,len(asm)))
assert not call("TargetMachineEmitToFile",i,(p,tm),(p,m),(s,sys.argv[2].encode()),(i,1),(p,byref(err))),err.value
