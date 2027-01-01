void shadeSakura(V i, inout float3 c, inout float a){
 float2 p=i.uv;float k=i.p.x,t=i.p.z,b=i.p.w;float d=length(p),g=noise(floor(i.pos.xy));

 float cs=cos(t),sn=sin(t);
 float2 q=float2(p.x*cs+p.y*sn,-p.x*sn+p.y*cs);
 q.y/=max(.30,i.s.w);
 float u=q.x*.95;
 float notch=.15*exp(-q.y*q.y*26.0)*smoothstep(.15,.78,u);
 float t0=(u+.08)/.88;
 float w=.58*sqrt(saturate(1-t0*t0))*smoothstep(-.95,-.20,u);
 float pd=max(abs(q.y)-w,max(u-(.78-notch),-.86-u));
 float mask=1-smoothstep(-.05,.05,pd);
 float grad=saturate((u+.75)/1.5);
 float vein=exp(-abs(q.y)*18.0)*(1-grad)*.14;
 c=lerp(i.s.xyz*float3(.95,.78,.85),float3(1.0,.96,.98),grad*.55)-vein;
 c+=.18*exp(-abs(pd)*26)+.035*sin(9*q.y+q.x*2);
 a*=mask;
}
