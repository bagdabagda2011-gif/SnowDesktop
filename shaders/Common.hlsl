cbuffer Screen:register(b0){float2 screen;float season;float simTime;};
 Buffer<float4> data:register(t0);
 struct V{float4 pos:SV_POSITION;float2 uv:TEXCOORD0;nointerpolation float4 p:TEXCOORD1;nointerpolation float4 s:TEXCOORD2;};
 V vertex(uint i:SV_VertexID,uint n:SV_InstanceID){
 V o;float4 rect=data[n*3];o.p=data[n*3+1];o.s=data[n*3+2];
 o.uv=float2(i&1,i>>1)*2-1;
 float2 offset=o.uv*rect.zw;
 // Rotate the thin strip once per vertex, instead of shading an entire transparent square.
 if(o.p.x == SpriteRain){
    float sn,cs;sincos(o.p.z,sn,cs);
    offset=float2(offset.x*cs-offset.y*sn,offset.x*sn+offset.y*cs);
    o.uv.y*=o.s.x;
 }
 float2 xy=rect.xy+offset;
 o.pos=float4(xy/screen*float2(2,-2)+float2(-1,1),0,1);return o;}
 float noise(float2 v){float3 p=frac(v.xyx*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
 float snoise(float2 v){
  float2 f=floor(v),u=frac(v);u=u*u*(3-2*u);
  return lerp(lerp(noise(f),noise(f+float2(1,0)),u.x),lerp(noise(f+float2(0,1)),noise(f+float2(1,1)),u.x),u.y);}
 float branch(float2 p,float start,float len){
 p.x-=start;return length(p-clamp(dot(p,float2(.8,.6)),0,len)*float2(.8,.6));}

float segment(float2 p,float2 a,float2 b){
  float2 v=b-a;
  return length(p-a-v*saturate(dot(p-a,v)/max(1e-6,dot(v,v))));
}
