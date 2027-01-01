void shadeFireflies(V i, inout float3 c, inout float a){
 float2 p=i.uv;float k=i.p.x,t=i.p.z,b=i.p.w;float d=length(p),g=noise(floor(i.pos.xy));

    float core=exp(-d*d*76);
    float halo=exp(-d*d*5.2)*(1-smoothstep(.67,1,d));
    float bright=exp(-d*d*20);
    c=lerp(i.s.xyz,float3(1,1,.86),core*.94);
    a*=saturate(.37*halo+.30*bright+core);

}
