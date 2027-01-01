void shadeDandelion(V i, inout float3 c, inout float a){
 float2 p=i.uv;float k=i.p.x,t=i.p.z,b=i.p.w;float d=length(p),g=noise(floor(i.pos.xy));

    // A seed hangs below a curved stem and a fan of fine filaments.
    float2 q=float2(p.x*cos(t)+p.y*sin(t),p.y*cos(t)-p.x*sin(t));
    float2 root=float2(0,-.12);
    float2 f=q-root;
    float theta=atan2(f.x,-f.y);
    float span=1-smoothstep(1.03,1.30,abs(theta));
    float radial=length(f);
    float lengthLimit=.63+.125*cos(theta*1.4)+.04*cos(theta*11+b);
    float fine=pow(abs(cos(theta*13+b)),5);
    float fan=span*(1-smoothstep(lengthLimit-.08,lengthLimit+.04,radial))*
              (.30+.58*fine+.35*smoothstep(.3,.76,radial));
    float shaft=1-smoothstep(.022,.078,segment(q,root,float2(.10,.61)));
    float seed=1-smoothstep(.05,.10,segment(q,float2(.10,.59),float2(.14,.82)));
    c=lerp(float3(.98,1,1),float3(.86,.61,.3),seed);
    a*=saturate(fan+shaft*.94+seed);

}
