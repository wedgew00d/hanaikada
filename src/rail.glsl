 // group 0 stays in world space. Recalculate occlusion and the pool of
 // light on the bridge after subtracting the train's original baked lighting.
 mat2 Q=mat2(1.);
 if(part==0){
  if(p.y>2.49&&p.y<3.15&&abs(p.z+.45)<1.15&&m<=2){
   float q=p.x-.22-rail.x,distanceX=abs(q),zoff=abs(p.z+.45);
   float shadow=clamp((3.24-distanceX)*2.3,0.,1.)*clamp((1.08-zoff)*2.6,0.,1.);
   float w=clamp((p.y-2.49)*5.,0.,1.);
   float beam=clamp((distanceX-2.99)*3.,0.,1.)*clamp((4.95-distanceX)*.74,0.,1.)*(q>0.?rail.y:1.-rail.y);
   color.rgb=color.rgb*(1.-.57*shadow*w)+vec3(45.,25.,8.)/255.*(beam*w*clamp((1.13-zoff)*1.6,0.,1.));
  }
 }else{
  if(part>=4&&part<=11){
   vec2 hub=vec2(.22+(part<8?-1.975:1.975)+((part&1)==1?.405:-.405),3.175);
   Q=mat2(rail.z,rail.w,-rail.w,rail.z);
   p.xy=hub+Q*(p.xy-hub);
  }else if(part>=2){
   float offsetX=p.x-.22,head=offsetX>0.?rail.y:1.-rail.y;
   if(part==12)color.rgb=mix(vec3(68,46,32)/255.,color.rgb,head);
   if(part==13)color.rgb=mix(vec3(255,51,18)/255.,vec3(105,38,20)/255.,head);
   if(part==14){
    color.rgb=mix(vec3(255,37,7)/255.,color.rgb,head);
    color.a*=.29+.71*head;
    p.y-=.166*(1.-head);
   }
   if(abs(offsetX)>2.86&&m<=1){
    float edge=clamp((abs(offsetX)-2.86)*8.,0.,1.),lamp=clamp(1.2-abs(p.y-3.835)*1.55,0.,1.);
    color.rgb*=1.-.4*(1.-head)*edge*lamp;
   }
   float keep=part==3?clamp((5.852-p.y)*1.41,0.,1.):1.;
   Q=mat2(spring.y,spring.z,-spring.z,spring.y);
   vec2 pivot=vec2(.22,3.44),q=pivot+Q*(p.xy-pivot);
   p.y=mix(p.y,q.y+spring.x,keep);p.x=q.x;
  }
  p.x+=rail.x;
 }
