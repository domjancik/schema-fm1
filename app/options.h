/* Discrete parameter values use the patch's original 0..100 encoding. */
typedef enum { CONTINUOUS, OSC_WAVE, LFO_WAVE, FILTER_MODE, MIDI_SOURCE,
               MACRO_LANE, LAYER_OFFSET, TIME_SYNC, REPEAT_COUNT } ParameterChoice;

static ParameterChoice parameter_choice(int kind, int field){
 if((kind==LAG||kind==WAIT||kind==GLIDE)&&field==1)return TIME_SYNC;
 if(kind==WAIT&&field==2)return REPEAT_COUNT;
 if(kind==OSC && field==1)return OSC_WAVE;
 if(kind==LFO && field==3)return LFO_WAVE;
 if(kind==FILTER && field==2)return FILTER_MODE;
 if(kind==MIDI && field==0)return MIDI_SOURCE;
 if(kind==MACRO && field==0)return MACRO_LANE;

 if(kind==ABOVE && field==0)return LAYER_OFFSET;
 return CONTINUOUS;
}

static int choice_count(ParameterChoice choice){
 switch(choice){
 case TIME_SYNC:case REPEAT_COUNT:return 5;
 case MACRO_LANE:return 8;
 case OSC_WAVE:case LFO_WAVE:return 4;
 case FILTER_MODE:case MIDI_SOURCE:case LAYER_OFFSET:return 3;
 default:return 0;
 }
}

static int choice_index(ParameterChoice choice,float value){
 float normalized=value*.01f;
 if(choice==LAYER_OFFSET)return bound((int)(value+.5f),0,2);
 if(choice==FILTER_MODE || choice==MIDI_SOURCE)return normalized<.33f?0:normalized<.66f?1:2;
 return (int)(normalized*(choice_count(choice)-1)+.5f);
}

static int step_choice(ParameterChoice choice,int value,int delta){
 int count=choice_count(choice);
 if(!count)return bound(value+delta,0,100);
 int index=choice_index(choice,value),next=bound(index+delta,0,count-1);
 if(next==index)return value;
 if(choice==LAYER_OFFSET)return next;
 return (100*next+(count-1)/2)/(count-1);
}

static const char *choice_label_at(const Graph *g,int id,int field,float value){
 const Node *node=&g->n[id];
 if((node->kind==LAG||node->kind==WAIT||node->kind==GLIDE) && field==0 && node->p[1].v>=13)
  return "Synced";
 ParameterChoice choice=parameter_choice(node->kind,field);
 if(choice==CONTINUOUS)return 0;
 int index=choice_index(choice,value);
 static const char *const wave[]={"Sine","Saw","Pulse","Triangle"};
 static const char *const mode[]={"Low-pass","Band-pass","High-pass"};
 static const char *const source[]={"Velocity","Pressure","MIDI CC"};
 static const char *const macro[]={"Macro 1","Macro 2","Macro 3","Macro 4","Macro 5","Macro 6","Macro 7","Macro 8"};
 static const char *const above[]={"1 above","2 above","3 above"};
 switch(choice){
 case LFO_WAVE:if(index==2)return "Square"; /* fixed half-cycle */
 case OSC_WAVE:return wave[index];
 case FILTER_MODE:return mode[index];
 case TIME_SYNC:return ((const char*[]){"Free","1/32","1/16","1/8","1/8 dot"})[index];
 case REPEAT_COUNT:return ((const char*[]){"Off","1","2","3","4"})[index];
 case MIDI_SOURCE:return source[index];
 case MACRO_LANE:return macro[index];
 case LAYER_OFFSET:return above[index];
 default:return 0;
 }
}

static const char *choice_label(const Graph *g,int id,int field){
 return choice_label_at(g,id,field,g->n[id].p[field].v);
}
