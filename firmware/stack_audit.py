#!/usr/bin/env python3
"""Conservative AVR linked-code stack estimate for this exact candidate.
Sum every PUSH, local frame decrement and RCALL .+0 in each function,
then follow direct call/tail-jump chains. Assumes no nested IRQ and the
compiler jump table helper only jumps within its caller (inspect manually).
Not a general AVR analyzer; flag other SP writes for manual review.
"""
import re, sys
from functools import lru_cache
from collections import defaultdict
s=open(sys.argv[1],encoding='latin-1').read(); funcs={}; cur=None
for line in s.splitlines():
 m=re.match(r'^([0-9a-f]+) <(.+)>:',line)
 if m: cur=int(m[1],16);funcs[cur]=[m[2],[]];continue
 m=re.match(r'^\s*([0-9a-f]+):\s+(?:[0-9a-f]{2} )+\s*([a-z]+)\s*(.*)',line)
 if m and cur is not None:funcs[cur][1].append((int(m[1],16),m[2],m[3]))
frames={}; graph=defaultdict(set)
for addr,(name,ins) in funcs.items():
 size=0;fromSP=False
 for k,(pc,op,arg) in enumerate(ins):
  if op=='push':size+=1
  if op=='rcall' and arg.startswith('.+0 '):size+=2;continue
  # Y loaded from SP (in r28, 0x3d): the next subtraction from Y is the frame.
  # Frames over 63 bytes use subi r28/sbci r29; elsewhere r28 is an ordinary
  # register or Y is a data pointer, so subi r28 alone is not a frame.
  if op=='in' and arg.startswith('r28, 0x3d'):fromSP=True
  if op=='sbiw' and arg.startswith('r28,'):size+=int(re.search(r'0x([0-9a-f]+)',arg)[1],16);fromSP=False
  if op=='subi' and arg.startswith('r28,') and fromSP:
   nxt=ins[k+1] if k+1<len(ins) else (0,'','')
   if nxt[1]=='sbci' and nxt[2].startswith('r29,'):hi=int(re.search(r'0x([0-9a-f]+)',nxt[2])[1],16)
   elif nxt[1]=='sbc' and nxt[2].replace(' ','')=='r29,r1':hi=0 # r1 is zero
   else:raise SystemExit('unrecognised frame set-up in '+name+' at '+hex(pc))
   v=int(re.search(r'0x([0-9a-f]+)',arg)[1],16)|(hi<<8)
   size+=v;fromSP=False
   if v>0x7fff:raise SystemExit('frame set-up adds to SP in '+name+' at '+hex(pc))
  if op=='out' and arg.startswith('0x3d'):fromSP=False
  if op in ('icall','eicall','eijmp','ijmp') and name!='__tablejump2__':raise SystemExit('Unresolved indirect control flow '+name)
  if op in ('call','rcall','jmp','rjmp'):
   m=re.search(r'(?:^|;\s*)0x([0-9a-f]+)',arg)
   if m:
    target=int(m[1],16)
    if target in funcs and target!=addr:graph[addr].add(target)
    elif target==addr and op in ('call','rcall'):raise SystemExit('recursive call '+name)
 frames[addr]=size
@lru_cache(None)
def bound(a):
 choices=[(0,[])]
 for b in graph[a]:
  n,path=bound(b);choices.append((n,path))
 n,path=max(choices,key=lambda x:x[0]);return frames[a]+2+n,[(funcs[a][0],frames[a]+2)]+path
# The RF clock handler serves INT0 and INT1 (one is an alias of the other),
# so it may be listed under either name.
roots={n:a for a,(n,_) in funcs.items() if n in ('main','__vector_1','__vector_2','__vector_18')}
for n,a in roots.items():print(n,bound(a))
fg=bound(roots['main'])[0];irq=max(bound(roots[x])[0] for x in ('__vector_1','__vector_2','__vector_18') if x in roots)
assert ('__vector_1' in roots or '__vector_2' in roots) and '__vector_18' in roots,'interrupt handlers not found';print('conservative foreground + non-nested interrupt:',fg+irq,'bytes; includes 2-byte return address at each node')
# Optional: the RAM free for the stack (RAM less .data, .bss and .noinit)
# and the least margin to leave; fails the build if the stack could come
# closer than that.
if len(sys.argv)>=4:
 free=int(sys.argv[2]);margin=int(sys.argv[3])
 print('RAM free for the stack:',free,'bytes; margin',free-fg-irq,'(at least',margin,'required)')
 if free-fg-irq<margin:raise SystemExit('stack margin too small')
