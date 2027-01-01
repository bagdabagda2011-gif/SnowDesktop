float4 pixel(V i):SV_Target{
 float2 p=i.uv;float k=i.p.x,a=i.p.y,t=i.p.z,b=i.p.w;
 float d=length(p);float3 c=float3(.94,.975,1);
 float g=noise(floor(i.pos.xy));
 if(k == SpritePowder){a*=1-smoothstep(.12,1,d);}
 else if(k == SpriteCrystal) shadeCrystal(i,c,a);
 else if(k == SpriteFluff){a*=(1-smoothstep(.06,.98,d+.065*sin(5*atan2(p.y,p.x)+t)))*(.91+.09*g);}
 else if(k == SpriteLayer) shadeSurface(i,c,a);
 else if(k == SpriteHint){
 float ring=1-smoothstep(.045,.13,abs(d-.82));
 c=i.s.xyz;a*=ring;}
 else if(k == SpriteRipple){
 float thick=max(.04,i.s.w);
 float ring=1-smoothstep(thick*.35,thick,abs(d-.8));
 c=i.s.xyz;a*=ring;}
 else if(k == SpriteRain) shadeRain(i,c,a);
 else if(k == SpriteLeaf) shadeAutumn(i,c,a);
 else if(k == SpritePetal) shadeSakura(i,c,a);
 else if(k == SpriteSeed) shadeDandelion(i,c,a);
 else if(k == SpriteGlow) shadeFireflies(i,c,a);
 else if(k == SpriteBall||k == SpriteStain) shadeSnowball(i,c,a);
 else{c=i.s.xyz;a*=1-smoothstep(.78,1,d);}
 return float4(c*a,a);}
