#pragma once
enum { RowLimit_scene=160 };
typedef struct {unsigned phase,id,state,sub,ms,frames,mid,draw,half,work,peak,free,models,depth,
    shadow,errors,player,applied,portals,tris,animated,sunny,spill,timeout,cap,clip,stream,missed,late,lost,cut,pauses,worst,eye[3],masks,skies,nearTris,portalUs,stats[34]; } Row_scene;
