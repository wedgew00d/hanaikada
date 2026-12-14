// The CPU renderer and WebGL client share this analytic, periodic water model.
// Inputs are the original Gaussian, its index within its material, stable
// random numbers and a clock in turns. All cycle counts are integers.
float tau=6.28318530718;
float q=t*tau;
float a=op,ca=cr,cb=cg,cc=cb0;
float u=0,v=0,gx=0,gz=0,theta=0;
if(enabled==0){
 if(mat==4||mat==8){
  float old=x*9+z*16-y*16-q*(mat==8?14:5);
  y+=.006*sin(old);
  float b=1+(mat==4?.103:.317)*cos(old);
  ca*=b;cb*=b;cc*=b;
 }
 if(mat>=11)a=0;
}else if(mat==4){
 // Crossed wave trains, bent by the channel. The crests and the glints share
 // the same slopes, while the reflected lantern light stays over the bank.
 float high=cl((y-.17)*1.6);
 float runs=cl(1.5-.75*ab(x+.24));
 float h0=z*8.8+2.55*x+1.13*sin(3.1*x+q)-q*12;
 float h1=z*18.4-4.47*x+1.33*sin(4.47*x-.81*z-q*2)-q*22;
 float h2=z*33.3+8.2*x+1.74*sin(9*x+1.72*z+q*3)-q*32;
 float h3=z*4.1-3*x+sin(x*6.25+q*2)-q*5;
 float crest=sin(h0)*.58+sin(h1)*.32+sin(h2)*.22;
 float slope=.58*cos(h0)+.56*cos(h1)+.34*cos(h2);
 float amp=.72+.28*runs-.26*high;
 float wave=amp*(.027*crest+.013*sin(h3));
 float crash=cl(1-ab(z-1.85)*1.7)*cl(1.4-ab(x+.18));
 y+=wave+crash*.012*sin(h1+h3);
 gx=amp*(-.049*cos(h0)+.036*cos(h1)-.03*cos(h2)+.029*cos(h3));
 gz=-.215*amp*slope-.045*cos(h3);
 u=.034;v=.032;
 float shade=.77+.23*high+.28*crest+.12*sin(h3);
 float light=cl(.47*slope+.35*crest+.09);
 float sky=light*light*(.55+.45*runs)*(.91+.29*ez);
 float glint=cl((slope+.3*crest-.65)*1.94);
 float shine=glint*glint*cl(.42+.48*sin(h3+.5*x)+.16*cos(x*14-q*4));
 float split=.088*sin(h0+q)+.045*sin(h2)+.042*sin(h1);
 float right=x-(.74-.08*z)+split-.31*ex;
 float left=x+.68+.15*ex+split;
 float gold=(1-high)*cl((z-1.76)*1.85)*cl(1-1.02*ab(z-3.32))*bell(29*right*right);
 gold+=high*cl(1-.75*ab(z-.18))*bell(97*left*left);
 gold+=high*cl(1-1.3*ab(z-.57))*bell(66*(x-.49+split-.18*ex)*(x-.49+split-.18*ex));
 gold*=cl(.34+.52*slope+.17*sin(h2+.9))*1.06;
 if(op>.9){
  ca=cr*.57*shade+5+18*sky+59*shine+139*gold;
  cb=cg*.56*shade+20+61*sky+71*shine+66*gold+6*crest;
  cc=cb0*.57*shade+22+68*sky+71*shine+19*gold+6*crest;
 }else{
  y+=.002+.005*sin(h1);
  u=.018+.061*r2;v=.004+.009*r3;
  theta=.147*sin(h0-.4)+.09*sin(h2);
  ca=97+136*gold+74*shine;cb=177+14*gold+51*shine;cc=185-64*gold+32*shine;
  a=cl(.05+.34*sky+.57*shine+.52*gold)*(.48+.52*r1);
 }
}else if(mat==8){
 // 19 droplets in each ribbon, then ballistic drops and a boiling apron.
 float lane=fl(j/32.0);
 float it=j-32*lane;
 float xx=-.953+1.497*grp;
 float lip=1.47+.205*sin(xx*3.23)-.08*cos(7*xx);
 float foot=lip+.284;
 if(it<19){
  float cycle=16+fl(grp2*5);
  float w=fr(t*cycle+(it+.46*r1)/19+grp);
  float swell=sin(12*xx+q*3+1.2*sin(21*xx-q*4));
  float broad=.031*sin(q*3+xx*11-3.7*w);
  x=xx+broad+(.015*r2-.007)*w;
  z=lip-.124+.416*w+.021*sin(xx*20+q*4)*w;
  y=.833-.686*w*w+.014*swell*(1-w);
  float veins=cl(.59+.3*swell+.29*cos(53*xx-q*2)+.176*sin(13*w-q*8+xx*11));
  float plume=cl(.3+.43*sin(23*xx+q*2)+.32*sin(37*xx-15*w+4*q));
  float jet=.59+.41*cl(.53+.41*cos(26*xx+3.73*sin(5*w-q*6)+.96*sin(33*xx+q*2))+.41*sin(17*w-q*16+23*xx));
  ca=(38+102*veins+43*plume+28*w)*jet;
  cb=(102+81*veins+27*plume+22*w)*(.26+.74*jet);
  cc=(116+72*veins+17*plume+20*w)*(.28+.72*jet);
  u=.026+.043*w+.015*r3;v=.006+.009*r2;
  gz=3.298*w;theta=tau*.25;
  a=cl(w*18)*cl((1-w)*16)*(.38+.52*veins);
 }else if(it<24){
  float w=fr(t*(18+fl(11*r1))+r2);
  float speed=.059+.215*r3*r3*r3;
  x=xx+(r2-.5)*.319*w+.016*sin(q*2+r2*9);
  z=foot+.04+.317*r1*w;
  y=.172+4*speed*w*(1-w);
  u=.004+.010*r2;v=u*(.72+.22*r3);
  ca=163+66*r1;cb=215+27*r1;cc=223+22*r1;
  a=cl(w*6)*cl((1-w)*4)*(.33+.61*r3);
 }else{
  float w=fr(t*(7+fl(r3*7))+r1);
  x=xx+(r2-.5)*(.147+.119*w);
  z=foot-.055+(.152+.33*r1)*w+.066*sin(23*xx+q*4);
  y=.165+.047*sin(w*3.14159)+.032*sin(q*7+xx*13+r3*7)+.039*cos(q*5+xx*17);
  u=.014+.025*r2;v=.013+.024*r3;gx=.04;gz=1.18;
  float froth=.726+.265*sin(23*xx+10*w-q*8);
  ca=(122+74*r1)*froth;cb=(175+45*r1)*(.38+.62*froth);cc=(186+43*r1)*(.41+.59*froth);
  a=cl(6*w)*cl(4*(1-w))*.64;
 }
}else if(mat==10){
 // One material ID survives a complete trip from behind the arch over
 // the brink to the downstream pool. Fast free fall, slower drift at edges.
 float lane=.96*(r2-.5);
 float time=fr(r1+t*(r2>.22&&r2<.78?3:2));
 float xx=lane-.179+.053*sin(7*r1+q*2);
 float lip=1.47+.205*sin(xx*3.23)-.08*cos(7*xx);
 float s=cl((time-.447)/.106);
 float lo=cl((time-.553)/.447);
 float hi=cl(time/.447);
 float wob=.012*sin(q*11+15*r1);
 x=xx+.516*(1-hi)+.099*sin(hi*6+4*r2)*sin(hi*3.141593);
 z=-1.36+(lip+1.236)*hi+.416*s;
 y=.868-.684*s*s+wob;
 gz=s*3.29*(1-cl(lo*12));
 if(time>.553){
  z+=(3.93-z)*(.79*lo+.21*(1-(1-lo)*(1-lo)*(1-lo)));
  x+=-.318*sin(3.141593*lo)+.244*lo+lo*lane*.85+.122*sin(q*2+lo*8+r2*6)*lo;
  y=.184+.018*sin(z*8.8+2.55*x+1.13*sin(3.1*x+q)-q*12)+.011*sin(z*17.2-21*q)+.034*cl(1-lo*6);
 }
 u=.018+.012*r2;v=.011+.007*r3;theta=7*r2+q*2+.79*sin(4*q+11*r1);
 gx=.254*cos(theta);
 ca=241;cb=97+78*r3;cc=137+56*r3;
 a=cl(time*23)*cl((1-time)*26)*.97;
}else if(mat==11){
 // Tufts of foam separate and break up as the current fans out.
 float w=fr(phase0+t*(3+fl(3*grp2)));
 float xx=grp*1.24-.819;
 float foot=1.754+.205*sin(xx*3.23)-.08*cos(7*xx);
 float d=cl(w*(1.06+.67*grp2));
 float dist=(3.93-foot)*(.65*w+.35*(1-(1-w)*(1-w)*(1-w)));
 float swirl=sin(7*w+grp*18+2*q);
 x=xx-.291*sin(w*3.14159)+.16*w+.089*swirl+(r1-.5)*(.088+.35*w);
 z=foot+.05+dist+(r2-.5)*(.19+.37*w);
 y=.161+.016*sin(z*8.8+2.55*x+1.13*sin(3.1*x+q)-q*12)+.012*sin(z*17.2-21*q)+.024*r2;
 ca=145+59*r3;cb=202+42*r3;cc=210+39*r3;
 u=(.014+.029*r3)*(1-.41*d);v=.006+.012*r1;
 theta=1.41+.55*swirl+1.02*r2;
 a=.59*cl(6*w)*cl((3.906-z)*10)*cl(1-w*w)*cl(1.2-.84*d);
}else if(mat==12){
 // Partial expanding wavefronts rather than complete circles.
 float w=fr(phase0+t*(5+fl(4*grp2)));
 float ang=(j-60*fl(j/60.0))/59;
 float xx=grp*1.44-.89;
 float arc=.23+ang*2.68+.47*sin(phase0*17);
 float r=.072+.73*w;
 x=xx+cos(arc)*r-.12*w;
 z=1.795+.205*sin(xx*3.23)-.08*cos(7*xx)+sin(arc)*r*.68+.43*w;
 y=.159+.016*sin(z*8.8+2.55*x+1.13*sin(3.1*x+q)-q*12)+.011*sin(z*17.2-21*q);
 u=.014+.017*w;v=.006+.004*r2;theta=arc+1.57;
 ca=113;cb=199;cc=213;
 a=.33*cl(w*4)*cl(2-2*w)*cl(ang*6)*cl(6-6*ang)*cl(.4+.48*sin(12*arc+grp*31+q*4)+.26*r1);
}
