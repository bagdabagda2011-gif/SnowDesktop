void shadeSurface(V i, inout float3 c, inout float a){
 float2 p=i.uv;float k=i.p.x,t=i.p.z,b=i.p.w;float d=length(p),g=noise(floor(i.pos.xy));

 float h=lerp(i.s.x,i.s.y,p.x*.5+.5);
 float depth=i.pos.y-i.s.z+h;
 float norm=saturate(depth/max(2.5,h));
 float edge=saturate(depth+g*.65)*saturate(i.s.z-i.pos.y+1);
 float crust=exp(-depth*.42);
 float sss=smoothstep(.15,.95,norm);
 float tr=saturate(i.s.w);
 if(abs(season-1)<.5){
  float wave=sin(i.pos.x*.14+simTime*4.2)*.35+sin(i.pos.x*.07-simTime*2.6+i.p.w)*.25;
  float sheen=smoothstep(.45,1,snoise(float2(i.pos.x*.09+simTime*.45,i.pos.y*.18-simTime*.25)));
  float glint=smoothstep(.88,1,snoise(float2(i.pos.x*.22+simTime*1.3,i.pos.y*.15+wave)))*crust;
  float3 deep=float3(.14,.36,.62);
  float3 body=lerp(float3(.34,.64,.88),deep,sss*.78);
  body+=float3(.10,.16,.24)*sheen*(1-norm*.6);
  float meniscus=1-smoothstep(.15,2.6,depth+wave);
  body=lerp(body,float3(.86,.95,1.0),saturate(meniscus*.62+tr*.28+wave*.06));
  c=body+float3(.22,.28,.34)*glint;
  a*=edge*saturate(.46+.30*norm+meniscus*.22+tr*.14);}
 else if(abs(season-2)<.5){
  float n1=snoise(i.pos.xy*float2(.075,.14));
  float n2=snoise(i.pos.xy*float2(.19,.28)+float2(11.3,4.7));
  float mixv=saturate(n1*.65+n2*.35);
  float3 c1=lerp(float3(.62,.19,.07),float3(.88,.38,.09),smoothstep(.15,.55,mixv));
  float3 lc=lerp(c1,float3(.93,.68,.18),smoothstep(.52,.88,mixv));
  float fleck=smoothstep(.62,.9,snoise(i.pos.xy*float2(.32,.42)+float2(3.1,8.9)));
  lc=lerp(lc,float3(.76,.20,.08),fleck*.48);
  c=lerp(lc,lc*float3(.52,.40,.38),sss*.62);
  c=lerp(c,c*.58,tr*.55);
  c+=float3(.11,.08,.03)*crust+.045*(g-.5);
  a*=edge;}
 else if(abs(season-3)<.5){
  float n1=snoise(i.pos.xy*float2(.09,.15));
  float n2=snoise(i.pos.xy*float2(.24,.34)+float2(5.2,9.1));
  float3 pc=lerp(float3(.99,.87,.92),float3(.92,.58,.74),saturate(n1*.6+n2*.4));
  float fleck=smoothstep(.68,.92,n2);
  pc=lerp(pc,float3(1.0,.94,.96),fleck*.42);
  c=lerp(pc,float3(.72,.50,.63),sss*.66);
  c=lerp(c,float3(.64,.44,.58),tr*.45);
  c+=float3(.08,.06,.07)*crust+.038*(g-.5);
  a*=edge;}
 else if(abs(season-4)<.5){
  float n1=snoise(i.pos.xy*float2(.12,.18));
  c=lerp(float3(.99,.98,.93),float3(.82,.80,.72),sss*.52+n1*.15)+.035*(g-.5);
  c=lerp(c,float3(.72,.70,.63),tr*.35);
  a*=edge*(.62+.20*crust);}
 else{
  float glint=noise(floor(i.pos.xy*.5+float2(i.p.z,i.p.w)));
 float spark=smoothstep(.975,1,glint)*crust*(.10+.14*pow(abs(sin(simTime*1.3+glint*138)),8))*(1-tr*.65);
  c=lerp(float3(.92,.965,1),float3(.56,.68,.84),sss);
  c=lerp(c,float3(.46,.59,.78),tr*(.36+.26*(1-norm)));
  c+=float3(.14,.16,.19)*crust*(1-tr*.45)+float3(.06,.08,.1)*tr*(1-smoothstep(0,.16,norm))+spark+.045*(g-.5);
  a*=edge;}
}
