void shadeAutumn(V i, inout float3 c, inout float a){
 float2 p=i.uv;float k=i.p.x,t=i.p.z,b=i.p.w;float d=length(p),g=noise(floor(i.pos.xy));

 float cs=cos(t),sn=sin(t);
 float2 q=float2(p.x*cs+p.y*sn,-p.x*sn+p.y*cs);
 q.y/=max(.26,i.s.w);
 float edgeDist=1;
 if(b<.35){
  float th=atan2(q.y,q.x);
  float m1=max(0,cos(th));
  float m2=max(0,cos(th-1.12)),m3=max(0,cos(th+1.12));
  float m4=max(0,cos(th-2.05)),m5=max(0,cos(th+2.05));
  float p1=m1*m1*m1*m1*m1;
  float p23=max(m2,m3);p23=p23*p23*p23*p23*p23;
  float p45=max(m4,m5);p45=p45*p45*p45*p45*p45;
  float maple=.20+.68*max(max(p1,.88*p23),.62*p45);
  edgeDist=length(q)-maple;}
 else if(b<.70){
  float u=saturate(1-abs(q.x)*1.12);
  float env=pow(max(1e-4,u),.75)*(.54-.15*q.x);
  edgeDist=max(abs(q.y)-env,abs(q.x)-.89);}
 else{
  float wave=1+.20*sin(q.x*11.0);
  float env=sqrt(saturate(1-q.x*q.x*1.25))*.45*wave;
  edgeDist=max(abs(q.y)-env,abs(q.x)-.89);}
 float stem=max(abs(q.y)-.035,max(-.92-q.x,q.x+.12));
 float leafMask=1-smoothstep(-.04,.04,min(edgeDist,stem));
 float vein=exp(-abs(q.y)*24.0)*smoothstep(-.35,.55,q.x);
 float branches=exp(-abs(frac(q.x-abs(q.y)*.86+.5+q.x*2.3)-.5)*16);
 vein+=branches*.39*saturate(1.3-length(q))*smoothstep(.02,.10,abs(q.y));
 float shade=.80+.20*saturate(.5-q.y*1.2+.3*q.x);
 c=i.s.xyz*shade*(1-.26*vein)+.04*(g-.5)+.12*exp(-abs(edgeDist)*30);
 a*=leafMask;
}
