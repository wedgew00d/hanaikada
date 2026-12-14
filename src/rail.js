function trainPose(sec,enabled=true){
 const {cos,sin,floor:fl}=Math;
 const cl=v=>Math.max(0,Math.min(1,v));
 /* SHARED_RAIL */
 return {shift,forward,co,si,lift,cp,sp};
}
// Sort centers also have to move. Store only the animated indices, using the
// original centers every tick so scrubbing and looping have no accumulated error.
function railCenters(ids,bytes,x,y,dx,dy,a){
 for(let j=0;j<ids.length;j++){
  const i=ids[j],part=bytes[16*i+11]>>>4;
  let px=x[i],py=y[i];
  if(part>=4&&part<=11){
   const hub=.22+(part<8?-1.975:1.975)+((part&1)?.405:-.405);
   const u=px-hub,v=py-3.175;
   px=hub+u*a.co-v*a.si;
   py=3.175+u*a.si+v*a.co;
  }else if(part>=2){
   if(part===14)py-=.166*(px>.22?1-a.forward:a.forward);
   const keep=part===3?Math.min(1,Math.max(0,(5.852-py)*1.41)):1;
   const u=px-.22,v=py-3.44;
   px=.22+u*a.cp-v*a.sp;
   py+=keep*(u*a.sp+v*(a.cp-1)+a.lift);
  }
  dx[i]=px+a.shift;dy[i]=py;
 }
}
