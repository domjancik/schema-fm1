/* Values stay normalized on disk. Convert only when painting a readout. */
static const char *unit_text(float value,int decimals,const char *suffix){
 static char buf[20];char *end=buf+sizeof buf;*--end=0;
 int n=0;while(suffix[n])n++;while(n)*--end=suffix[--n];
 int negative=value<0;if(negative)value=-value;
 unsigned scaled=(unsigned)(value*(decimals==2?100:decimals==1?10:1)+.5f);
 for(int i=0;i<decimals;i++){*--end='0'+scaled%10;scaled/=10;}
 if(decimals)*--end='.';
 do{*--end='0'+scaled%10;scaled/=10;}while(scaled);
 if(negative)*--end='-';return end;
}
static const char *property_units(int kind,int f,float v){
 float a=v*.01f;
 if((kind==LAG||kind==WAIT||kind==GLIDE)&&f==0)return unit_text(1000*a*a,0," ms");
 if(kind==OSC && f==0)return unit_text((int)(v*.48f+.5f)-24,0," st");
 if(kind==ENV && (f==0||f==3))return unit_text((1+44100*a*a)/44.1f,0," ms");
 if(kind==ENV && f==1)return unit_text((1+11025*a*a)/44.1f,0," ms");
 if(kind==DELAY_FX && f==0)return unit_text(16*(1+509*a*a)/44.1f,1," ms");
 if(kind==LFO && f==0)return unit_text(.05f+30*a*a,2," Hz");
 if((kind==TREMOLO_FX||kind==PHASER_FX)&&f==0)return unit_text(.1f+12*a*a,2," Hz");
 if((kind==CHORUS_FX||kind==FLANGER_FX)&&f==0)return unit_text(.08f+4*a*a,2," Hz");
 return 0;
}
static const char *master_units(MasterStage p){
 if(p.type==0||p.type==6)return unit_text(master_delay_tap(p.tone)*(p.type==6?LONG_DELAY_STRIDE:1)/44.1f,1," ms");
 if(p.type==1||p.type==2)return unit_text(44100*(.000001f+.00000016f*p.tone),2," Hz");
 if(p.type==3)return unit_text(1+.08f*p.tone,1,"x");
 return unit_text(p.tone,0,"%");
}
