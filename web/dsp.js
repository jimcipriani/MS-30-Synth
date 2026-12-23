// Order of the 36 knobs, all stored as 0 to 1
const P=['w1','pw','o1','w2','pt2','o2','m1','m2','tune','glide','fmL','fmE','hpL','hpE','lpL','lpE','shape','rate','e1d','e1a','e1r','e2h','e2a','e2d','e2s','e2r','xLev','xLo','xHi','xAdj','xThr','hpQ','lpQ','vol','hp','lp'];
// Patch points. Voltages: pitch is 1 V at the lowest key and doubles each octave (Hz/V); triggers are active when low
const IN=['MOD','FM','HI','LO','GAIN','EXT','CV12','CV2','TRIG','TRIG1','SHIN','CLOCK','VCAIN','VCACV','XIN'];
const OUT=['OUT','NOTE','GATE','PHONES','TRI','SQUARE','ENV1','INV1','INV2','PINK','WHITE','SHOUT','VCAOUT','TOUCH','TAP','AMP','BAND','PITCH','FOLLOW','PULSE'];
class Synth{
  constructor(sr){this.sr=sr;this.p=new Float32Array(P.length);this.t=new Float32Array(P.length);this.c=new Int8Array(IN.length).fill(-1);
    this.O=new Float64Array(OUT.length);this.key=0;this.touch=0;this.tap=0;this.note=1;this.cv=1;this.ph1=0;this.ph2=0;this.lf=0;
    this.e1=0;this.e1t=0;this.e1s=0;this.e2=0;this.e2s=0;this.hold=0;this.g1=0;this.g2=0;this.f=[0,0,0,0];this.b=[0,0,0,0,0,0,0];this.sh=0;this.ck=0;
    this.x=null;this.xi=0;this.b1=0;this.b2=0;this.zc=0;this.per=0;this.pv=0;this.ef=0;this.dc=0;this.dx=0;this.seed=12345;this.n=0}
  msg(m){if(m.p){this.t.set(m.p);if(m.jump)this.p.set(m.p)}if(m.c)this.c.set(m.c);if('key'in m)this.key=m.key;if('note'in m)this.note=2**(m.note/12);
    if('touch'in m)this.touch=m.touch;if('tap'in m)this.tap=m.tap;if('x'in m){this.x=m.x;this.xi=0}}
  blep(t,d){if(t<d){t/=d;return t+t-t*t-1}if(t>1-d){t=(t-1)/d;return t*t+t+t+1}return 0}
  sq(ph,d,w){let v=ph<w?1:-1;v+=this.blep(ph,d);let q=ph-w;if(q<0)q+=1;return v-this.blep(q,d)}
  // Two-pole filter whose resonance feedback passes through a soft clipper, which is what makes it growl. h: 1 high pass, 0 low pass
  filt(x,hz,q,h){const f=this.f,i=h*2,g=Math.tan(Math.PI*Math.min(hz,this.sr*.9)/(2*this.sr)*1);let s1=f[i],s2=f[i+1],y=0,b=this['bp'+h]||0;
    const K=q*2.35;for(let k=0;k<2;k++){const u=K*b,a=Math.abs(u)<1e-6?K:1.1*Math.tanh(u/1.1)/b,d=2-a;b=(g*(x-s2)+s1)/(1+g*(g+d));const l=s2+g*b;s1=2*b-s1;s2=2*l-s2;y+=h?x-d*b-l+b:l}
    f[i]=s1;f[i+1]=s2;this['bp'+h]=b;return y*.5}
  process(out,n){const{p,t,c,O,sr}=this,T=1/sr,ks=1-Math.exp(-n/(sr*.012));for(let i=0;i<p.length;i++)p[i]+=(t[i]-p[i])*ks;
    const v=k=>p[P.indexOf(k)],q=(i,d)=>c[i]<0?d:O[c[i]],sq=x=>x*x,tm=x=>.001*Math.pow(10000,x);
    const w1=Math.round(t[0]*3),w2=Math.round(t[3]*3),pw=.5-.488*v('pw'),r1=65.406*2**(Math.round(t[2]*3)-2),r2=65.406*2**(Math.round(t[5]*3)-1)*2**(v('pt2')*2-1),
     tune=2**((v('tune')*4-2)/12),gl=v('glide'),gk=gl<.01?1:1-Math.exp(-T/(.6*gl*gl)),fmL=sq(v('fmL'))*.6,fmE=sq(v('fmE'))*.6,m1=v('m1')*.5,m2=v('m2')*.5,
     hz=30*2**(v('hp')*8.6),lz=40*2**(v('lp')*8.7),hL=sq(v('hpL'))*1.2,hE=sq(v('hpE'))*1.2,lL=sq(v('lpL'))*1.2,lE=sq(v('lpE'))*1.2,hQ=v('hpQ'),lQ=v('lpQ'),
     lr=.08*2**(v('rate')*8.2),sp=.01+.98*v('shape'),lw=.03+.94*v('shape'),d1=v('e1d')<.02?0:tm(v('e1d'))*.6,a1=T/tm(v('e1a')),k1=1-Math.exp(-3*T/tm(v('e1r'))),
     ho=v('e2h')<.02?0:tm(v('e2h')),a2=T/tm(v('e2a')),k2=1-Math.exp(-3*T/tm(v('e2d'))),su=v('e2s'),k3=1-Math.exp(-3*T/tm(v('e2r'))),
     xg=60*Math.pow(v('xLev'),3),kl=1-Math.exp(-2*Math.PI*T*(50*2**(v('xLo')*6))),kh=1-Math.exp(-2*Math.PI*T*(100*2**(v('xHi')*6))),xa=2**(v('xAdj')*2-1),th=.05+4.5*v('xThr'),vol=1.2*sq(v('vol'));
    const B=this.b;
    for(let i=0;i<n;i++){
      // noise
      this.seed=(this.seed*1664525+1013904223)>>>0;const wn=this.seed/2147483648-1;
      B[0]=.99765*B[0]+wn*.099046;B[1]=.963*B[1]+wn*.2965164;B[2]=.57*B[2]+wn*1.0526913;const pk=(B[0]+B[1]+B[2]+wn*.1848)*.22;
      // modulation generator: one triangle that leans, one pulse that narrows
      this.lf+=lr*T;if(this.lf>=1)this.lf-=1;const L=this.lf,tri=L<sp?L/sp*10-5:5-(L-sp)/(1-sp)*10,rec=L<lw?5:0;
      // pitch
      this.cv+=(this.note-this.cv)*gk;const cv=Math.max(.02,q(6,this.cv)),cb=Math.max(.02,c[7]<0?cv:O[c[7]]);
      const mod=q(0,tri),fm=2**Math.max(-8,Math.min(8,mod*fmL+q(1,this.e1*5)*fmE))*tune,mx=sr*.45;
      const f1=Math.min(mx,cv*r1*fm)*T,f2=Math.min(mx,cb*r2*fm)*T;this.ph1+=f1;this.ph1-=Math.floor(this.ph1);this.ph2+=f2;this.ph2-=Math.floor(this.ph2);
      const x1=this.ph1,x2=this.ph2;let s1,s2;
      s1=w1===0?4*Math.abs(x1-.5)-1:w1===1?1-2*x1+this.blep(x1,f1):w1===2?this.sq(x1,f1,Math.max(pw,.004)):wn;if(w1===2)s1-=2*pw-1;
      s2=w2===0?1-2*x2+this.blep(x2,f2):w2===1?this.sq(x2,f2,.5):w2===2?this.sq(x2,f2,.12)+.76:this.sq(x1,f1,.5)*this.sq(x2,f2,.5);
      // triggers
      const t2=c[8]<0?this.key:O[c[8]]<1.5?1:0,t1=c[9]<0?t2:O[c[9]]<1.5?1:0;
      if(t1&&!this.g1){this.e1t=0;this.e1s=1}this.g1=t1;
      if(t1){if(this.e1s){this.e1t+=T;if(this.e1t>=d1)this.e1=Math.min(1,this.e1+a1)}}else{this.e1s=0;this.e1-=this.e1*k1}
      if(t2){if(!this.g2)this.e2s=1;this.hold=ho}else if(this.hold>0)this.hold-=T;const on=t2||this.hold>0;this.g2=t2;
      if(on){if(this.e2s===1){this.e2+=a2;if(this.e2>=1){this.e2=1;this.e2s=2}}else this.e2+=(su-this.e2)*k2}else{this.e2-=this.e2*k3;this.e2s=1}
      const E2=this.e2*5;
      // filters and amplifier
      let a=s1*m1+s2*m2+wn*.0008+(c[5]<0?0:O[c[5]]/5);
      a=this.filt(a,hz*2**Math.max(-6,Math.min(8,mod*hL+q(2,E2)*hE)),hQ,1);a=this.filt(a,lz*2**Math.max(-9,Math.min(8,mod*lL+q(3,E2)*lE)),lQ,0);
      const am=Math.max(0,Math.min(1,this.e2+(c[4]<0?0:O[c[4]]/5)));a*=am;this.dc+=(a-this.dc)*15*T;a=Math.tanh((a-this.dc)*1.4);out[i]=a*vol;
      // sample and hold
      const ck=c[11]<0?0:O[c[11]]<1.5?1:0;if(ck&&!this.ck)this.sh=q(10,0);this.ck=ck;
      const va=q(12,0)*Math.max(0,Math.min(1,q(13,this.e1*5)/5));
      // external signal processor
      let xs=0;if(c[14]>=0)xs=O[c[14]]/5;else if(this.x){xs=this.x[this.xi++];if(this.xi>=this.x.length)this.xi=0}
      const amp=Math.max(-1,Math.min(1,xs*xg));this.b1+=(amp-this.b1)*kl;this.b2+=(amp-this.b1-this.b2)*kh;const bd=this.b2;
      this.per++;if(this.zc<=0&&bd>.02){this.zc=1;const hz=sr/this.per;if(hz>25&&hz<4000)this.pv+=(hz/65.406*xa-this.pv)*.35;this.per=0}else if(bd<-.02)this.zc=0;
      const r=Math.abs(amp);this.ef+=(r-this.ef)*(r>this.ef?.004:.0004);const fo=this.ef*7;
      // patch outputs, read by the inputs on the next sample
      O[0]=O[3]=out[i]*5;O[1]=this.cv;O[2]=this.key?0:5;O[4]=tri;O[5]=rec;O[6]=this.e1*5;O[7]=5-this.e1*5;O[8]=-E2;O[9]=pk*5;O[10]=wn*5;O[11]=this.sh;O[12]=va;O[13]=this.touch;O[14]=this.tap?0:5;O[15]=amp*5;O[16]=bd*5;O[17]=Math.min(10,this.pv);O[18]=Math.min(5,fo);O[19]=fo>th?0:5;
      this.peak=Math.max(r>.98?1:0,(this.peak||0)*.9998);
    }
    this.L=[O[5]>1?1:0,this.peak>.3?1:0,O[19]<1?1:0,this.g2?1:0]}
}
