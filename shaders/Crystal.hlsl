void shadeCrystal(V i, inout float3 c, inout float a){
 float2 p=i.uv;float k=i.p.x,t=i.p.z,b=i.p.w;float d=length(p),g=noise(floor(i.pos.xy));

 float q=abs(frac((atan2(p.y,p.x)+t)*.95493+.5)-.5)*1.0472;
 float2 f=float2(cos(q),sin(q))*d;
 float z=min(length(f-float2(min(.9,f.x),0)),min(branch(f,.45+b*.12,.29),branch(f,.22,.17+b*.09)));
 a*=.23*(1-smoothstep(0,1,d))+.77*(1-smoothstep(.018,.065+i.s.x,z));
}
