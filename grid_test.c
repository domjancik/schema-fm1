#include <assert.h>
#include <stdio.h>
#include "core.h"
static Synth syn;
enum{B_REC=0,B_PLAY=1,B_ARP=2,B_SEQ=3};
#include "app/grid.h"
static void tx_off(int n,int v){(void)n;(void)v;}
int main(void){
 init(&syn,tx_off);syn.choice=ADD;command(&syn,0);int mix=syn.sel;
 syn.choice=OSC;command(&syn,1);int right=syn.sel;
 Grid g=grid_measure(&syn.g);
 assert(g.col[0]==0 && g.col[right]==1 && g.span[mix]==2);
 assert(g.row[right]+1==g.row[mix] && g.row[mix]+1==g.row[g.order[0]]);
 assert(grid_measure_from(&syn.g,mix).cols==2);
 grid_navigate(1<<B_ARP);assert(syn.sel==0);
 grid_navigate(1<<B_SEQ);assert(syn.sel==right);
 grid_navigate(1<<B_PLAY);assert(syn.sel==mix);
 grid_input_turn(1);assert(input_edge(&syn)==1);
 grid_navigate(1<<B_REC);assert(syn.sel==right);
 grid_navigate(1<<B_PLAY);
 syn.slot=0;grid_navigate(1<<B_REC);assert(syn.sel==0);
 for(int i=0;i<5;i++){syn.choice=ADD;command(&syn,0);syn.choice=OSC;command(&syn,1);}
 g=grid_measure(&syn.g);assert(g.cols>3 && g.rows>4);
 int l=0,t=0;
 for(int j=g.count-1;j>=0;j--){
 int id=g.order[j];
 grid_follow(&l,g.col[id],g.span[id],3,g.cols);
 grid_follow(&t,g.row[id],1,4,g.rows);
 assert(l>=0&&l<=g.cols-3&&t>=0&&t<=g.rows-4);
 assert(g.row[id]>=t&&g.row[id]<t+4);
 assert(g.col[id]<l+3 && g.col[id]+g.span[id]>l);
 }
 init(&syn,tx_off);syn.choice=ADD;command(&syn,0);mix=syn.sel;
 for(int i=1;i<4;i++)assert(attach(&syn.g,mix,OSC,i)>=0);
 Node *m=syn.g.n+mix;int child=m->in[2];
 m->p[2]=(Param){31,3,5,84};Graph prior=syn.g;
 syn.slot=4;grid_input_turn(-2);assert(input_edge(&syn)==2);
 syn.choice=WAIT;command(&syn,1);
 assert(!syn.failed && m->count==4 && m->in[2]==syn.sel && syn.g.n[syn.sel].in[0]==child);
 assert(!memcmp(m->p,prior.n[mix].p,sizeof m->p));
 command(&syn,11);assert(!memcmp(&syn.g,&prior,sizeof prior));
 grid_select(mix);grid_input_turn(-1);grid_input_turn(1);assert(input_edge(&syn)<0);
 puts("PASS: full mix branch base, mapped levels, navigation and undo");
 printf("PASS: touching spans, four directions, viewport %d cols x %d rows\n",g.cols,g.rows);
}
