void shadeRain(V i, inout float3 c, inout float a){
 float2 p=i.uv;float k=i.p.x,t=i.p.z,b=i.p.w;float d=length(p),g=noise(floor(i.pos.xy));

 float2 q=p;
 float along=saturate((q.x+.95)/1.85);
 float tail=smoothstep(-.95,-.05,q.x)*(1-smoothstep(.76,.98,q.x));
 float w=max(.020,i.s.x)*lerp(.18,1.0,along);
 float body=1-smoothstep(w*.12,w,abs(q.y));
 c=lerp(float3(.62,.80,.97),float3(.93,.97,1.0),along*along);
 a*=body*tail;
}
