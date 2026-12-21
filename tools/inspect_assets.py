#!/usr/bin/env python3
"""Read-only metadata inspection of Protein UF2 and SysEx, no execution."""
import collections,hashlib,json,pathlib,struct,sys
def inspect_uf2(path):
 b=path.read_bytes()
 if len(b)%512:raise ValueError('UF2 not aligned to 512-byte blocks')
 targets=[];family=[];indices=[];count=[]
 for off in range(0,len(b),512):
  magic1,magic2,flags,addr,size,num,total,fam=struct.unpack_from('<8I',b,off)
  if (magic1,magic2)!=(0x0a324655,0x9e5d5157) or b[off+508:off+512]!=bytes.fromhex('306fb10a') or size>476:raise ValueError(f'Invalid UF2 block at {off}')
  targets.append(addr);family.append(fam);indices.append(num);count.append(total)
 return dict(size=len(b),blocks=len(targets),target_range=[hex(min(targets)),hex(max(targets))],family_ids=[hex(x) for x in sorted(set(family))],block_indices_unique=len(set(indices))==len(indices),declared_blocks=sorted(set(count)),sha256=hashlib.sha256(b).hexdigest())
def inspect_syx(path):
 b=path.read_bytes();msgs=[];start=None
 for i,byte in enumerate(b):
  if byte==240:
   if start is not None:raise ValueError('Nested SysEx')
   start=i
  elif byte==247:
   if start is None:raise ValueError('Stray terminator')
   msgs.append(b[start:i+1]);start=None
 if start is not None:raise ValueError('Unterminated SysEx')
 if sum(map(len,msgs))!=len(b):raise ValueError('Unexpected bytes outside messages')
 names=[]
 for m in msgs:
  if len(m)==1016 and m[:4]==bytes.fromhex('f03e2f00'):
   raw=m[10:32].split(b'\0')[0];names.append(raw.decode('ascii','replace').strip())
 return dict(size=len(b),messages=len(msgs),message_sizes=dict(collections.Counter(map(len,msgs))),presets_detected=len(names),names=names,sha256=hashlib.sha256(b).hexdigest())
if __name__=='__main__':
 for arg in sys.argv[1:]:
  p=pathlib.Path(arg);print(json.dumps({p.name:inspect_uf2(p) if p.suffix.lower()=='.uf2' else inspect_syx(p)},indent=2))
