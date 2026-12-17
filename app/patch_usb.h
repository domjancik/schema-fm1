/* Schéma Sound-1 USB patch protocol v1. Payloads contain only 7-bit fields. */
enum {P_HELLO,P_LIVE_READ,P_SLOT_READ,P_LIVE_WRITE,P_SLOT_WRITE};
_Static_assert(sizeof(Patch)==362 && sizeof(Node)==22 && sizeof(Graph)==353,"patch wire layout");
static const uint8_t patch_tag[]={125,83,67,72,1};
static int patch_ok(const Patch *p){
 if(!valid(&p->g)||p->algo>31)return 0;
 for(int i=0;i<16;i++)if(!p->g.n[i].kind && p->g.n[i].count)return 0;
 for(int i=0;i<8;i++)if(p->mac[i]>100)return 0;
 return 1;
}
/* q and reply must not overlap. Return reply body length, zero for other protocols. */
static unsigned patch_request(const uint8_t*q,unsigned n,uint8_t*r){
 if(n<9||memcmp(q,patch_tag,5)||q[5]>P_SLOT_WRITE)return 0;
 unsigned op=q[5],slot=q[7],err=0,sum=0,len=9;
 memcpy(r,q,8);r[5]+=32;
 for(unsigned i=0;i<n;i++){sum+=q[i];if(q[i]>127)err=1;}
 if((sum&127)||slot>127||n!=9+(op>=P_LIVE_WRITE?sizeof(Patch):0))err=1;
 if(!err){
  if(trial.active && op!=P_HELLO && op!=P_SLOT_READ)err=3;
  else if(op==P_HELLO){r[len++]=mem.current;}
  else if(op==P_SLOT_READ){memcpy(r+len,slot_at(slot),sizeof(Patch));len+=sizeof(Patch);}
  else if(op==P_LIVE_READ){
   Patch p;uint32_t l=plat_lock();p.g=syn.g;memcpy(p.mac,syn.mac,8);p.algo=syn.algorithm;plat_unlock(l);
   memcpy(r+len,&p,sizeof p);len+=sizeof p;
  }else{
   Patch p;memcpy(&p,q+8,sizeof p);
   if(!upgrade_graph(&p.g)||!patch_ok(&p))err=2;
   else if(write_pending)err=3;
   else if(op==P_LIVE_WRITE){
    uint32_t l=plat_lock();stop_step();panic_all(&syn);
    pick_finish(0);map_open=0;map_gesture.pending=0;syn.g=p.g;memcpy(syn.mac,p.mac,8);syn.algorithm=p.algo;syn.sel=p.g.root;
    syn.slot=syn.field=syn.failed=0;syn.mark=-1;memset(&syn.undo,0,sizeof syn.undo);
    dirty_screen=1;plat_unlock(l);
   }else{
    Patch*dst=slot_at(slot);Patch old=*dst;*dst=p;
    if(plat_store_save(OBJ_BANK+slot/8,&banks[slot/8],sizeof(PatchBank))!=0){*dst=old;err=4;}
   }
  }
 }
 r[8]=err;sum=0;for(unsigned i=0;i<len;i++)sum+=r[i];r[len++]=(-sum)&127;return len;
}
int app_sysex(const uint8_t*p,uint32_t n){
 static uint8_t tx[384];unsigned count=patch_request(p,n,tx+1);
 if(!count)return 0;
 tx[0]=0xf0;tx[count+1]=0xf7;plat_sysex_send(tx,count+2);return 1;
}
