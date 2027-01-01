void shadeSnowball(V i, inout float3 c, inout float a){
 float2 p=i.uv;float k=i.p.x,t=i.p.z,b=i.p.w;float d=length(p),g=noise(floor(i.pos.xy));

 float angle=atan2(p.y,p.x)+t;
 d+=sin(angle*7+b)*.019+sin(angle*13)*.012;
 if(k == SpriteStain)d+=.094*cos(5*angle+b)+.07*sin(9*angle);
 float3 n=float3(p,sqrt(saturate(1-d*d)));
 float light=saturate(dot(n,float3(-.41,-.62,.66)));
 float2 q=float2(cos(t),sin(t));
 float grain=noise(floor(float2(dot(p,q),dot(p,float2(-q.y,q.x)))*24));
 c=lerp(float3(.51,.66,.82),float3(1,1,1),.19+.81*light)+.08*(grain-.5)+.07*(g-.5);
 if(k == SpriteStain){
  float crater=(1-smoothstep(.12,.52,d));
  float rim=exp(-pow(abs((d-.56)/.14),2));
  c=lerp(c,float3(.63,.75,.88),crater*.28)+float3(.08,.09,.11)*rim;
 }
 a*=1-smoothstep(k == SpriteStain?.76:.91,k == SpriteStain?.84:.98,d);
}
