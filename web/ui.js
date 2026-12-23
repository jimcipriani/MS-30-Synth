{
const $=i=>document.getElementById(i),NS='http://www.w3.org/2000/svg';
const el=(n,a,p,t)=>{const e=document.createElementNS(NS,n);for(const k in a)e.setAttribute(k,a[k]);if(t!=null)e.textContent=t;p&&p.append(e);return e};
const feet=(a)=>v=>a[Math.round(v*3)],time=v=>{const s=.001*10000**v;return s<1?Math.round(s*1000)+' ms':s.toFixed(1)+' s'},ten=v=>(v*10).toFixed(1),hz=(b,o)=>v=>{const f=b*2**(v*o);return f<1000?(f<10?f.toFixed(1):Math.round(f))+' Hz':(f/1000).toFixed(1)+' kHz'};
// id, x, y (mm from the panel's own drawing), label, full name, reading, start value, steps, kind
const K=[['w1',-187.5,50,'WAVE','Oscillator 1 wave',feet(['Triangle','Sawtooth','Pulse','Noise']),1/3,3],['pw',-162.5,50,'WIDTH','Oscillator 1 pulse width',ten,0],['o1',-137.5,50,'OCTAVE','Oscillator 1 octave',feet(["32'","16'","8'","4'"]),2/3,3],
['w2',-187.5,25,'WAVE','Oscillator 2 wave',feet(['Sawtooth','Square','Narrow pulse','Ring modulator']),0,3],['pt2',-162.5,25,'PITCH','Oscillator 2 pitch',v=>((v*24-12)>=0?'+':'')+(v*24-12).toFixed(1)+' semitones',.5],['o2',-137.5,25,'OCTAVE','Oscillator 2 octave',feet(["16'","8'","4'","2'"]),1/3,3],
['m1',-187.5,0,'OSC 1','Oscillator 1 level',ten,1],['m2',-162.5,0,'OSC 2','Oscillator 2 level',ten,0],['tune',-137.5,0,'TUNE','Master tune',v=>((v*4-2)>=0?'+':'')+(v*4-2).toFixed(2)+' semitones',.5],
['glide',-187.5,-25,'GLIDE','Glide between notes',ten,0],['fmL',-162.5,-25,'LFO','Pitch: amount from LFO or MOD',ten,0],['fmE',-137.5,-25,'ENV 1','Pitch: amount from envelope 1 or FM',ten,0],
['hpL',-112.5,0,'LFO','High pass: amount from LFO or MOD',ten,0],['hpE',-112.5,-25,'ENV 2','High pass: amount from envelope 2 or HI PASS',ten,0],['lpL',-87.5,0,'LFO','Low pass: amount from LFO or MOD',ten,0],['lpE',-87.5,-25,'ENV 2','Low pass: amount from envelope 2 or LO PASS',ten,0],
['shape',-12.5,50,'SHAPE','LFO shape',v=>v<.35?'Falling ramp '+ten(v):v>.65?'Rising ramp '+ten(v):'Triangle '+ten(v),.5],['rate',12.5,50,'RATE','LFO rate',hz(.08,8.2),.7],
['e1d',-12.5,25,'DELAY','Envelope 1 delay',v=>v<.02?'None':time(v),0],['e1a',12.5,25,'ATTACK','Envelope 1 attack',time,0],['e1r',37.5,25,'RELEASE','Envelope 1 release',time,.3],
['e2h',-12.5,0,'HOLD','Envelope 2 hold',v=>v<.02?'None':time(v),0],['e2a',12.5,0,'ATTACK','Envelope 2 attack',time,.1],['e2d',37.5,0,'DECAY','Envelope 2 decay',time,.6],['e2s',-12.5,-25,'SUSTAIN','Envelope 2 sustain',ten,1],['e2r',12.5,-25,'RELEASE','Envelope 2 release',time,.35],
['xLev',-112.5,-50,'LEVEL','External input level',ten,.35],['xLo',-87.5,-50,'LOW CUT','External input low cut',hz(50,6),0],['xHi',-62.5,-50,'HIGH CUT','External input high cut',hz(100,6),.6],['xAdj',-37.5,-50,'ADJUST','Pitch follower adjust',v=>((v*24-12)>=0?'+':'')+(v*24-12).toFixed(1)+' semitones',.5],['xThr',-12.5,-50,'THRESHOLD','Pulse threshold',ten,.15],
['hpQ',-112.5,25,'PEAK','High pass peak',ten,0,0,1],['lpQ',-87.5,25,'PEAK','Low pass peak',ten,0,0,1],['vol',37.5,-50,'VOLUME','Volume',ten,.72,0,1],['hp',-112.5,46.8,'CUTOFF','High pass cutoff',hz(30,8.6),0,0,2],['lp',-87.5,46.8,'CUTOFF','Low pass cutoff',hz(40,8.7),1,0,2]];
const J=[['MOD',65,50,'MOD','replaces the LFO on every LFO knob'],['FM',85,50,'FM','replaces envelope 1 on the pitch knob'],['HI',105,50,'HI PASS','replaces envelope 2 on the high pass'],['LO',125,50,'LO PASS','replaces envelope 2 on the low pass'],['GAIN',145,50,'GAIN','opens the amplifier'],['EXT',165,50,'EXT','sound into the filters'],['OUT',185,50,'OUT','the finished sound'],
['CV12',65,25,'CV 1+2','sets both oscillators’ pitch'],['CV2',85,25,'CV 2','sets oscillator 2’s pitch'],['TRIG',105,25,'TRIG','starts both envelopes'],['TRIG1',125,25,'TRIG 1','starts envelope 1'],['NOTE',145,25,'NOTE','pitch of the key played'],['GATE',165,25,'GATE','low while a key is down'],['PHONES',185,25,'PHONES','the finished sound'],
['TRI',65,0,'TRI','LFO triangle or ramp'],['SQUARE',85,0,'SQUARE','LFO pulse'],['ENV1',105,0,'ENV 1','envelope 1'],['INV1',125,0,'INV 1','envelope 1 upside down'],['INV2',145,0,'INV 2','envelope 2 upside down'],['PINK',165,0,'PINK','soft noise'],['WHITE',185,0,'WHITE','bright noise'],
['SHIN',65,-25,'S+H IN','the signal to sample'],['CLOCK',85,-25,'CLOCK','when to sample'],['SHOUT',105,-25,'S+H OUT','stepped voltage'],['VCAIN',125,-25,'VCA IN','signal to fade'],['VCACV',145,-25,'VCA CV','replaces envelope 1 on the small amplifier'],['VCAOUT',165,-25,'VCA OUT','faded signal'],['TOUCH',185,-25,'TOUCH','touch strip position'],
['TAP',65,-50,'TAP','low while the strip is touched'],['XIN',85,-50,'EXT IN','outside sound'],['AMP',105,-50,'AMP','amplified outside sound'],['BAND',125,-50,'BAND','after the low and high cut'],['PITCH',145,-50,'PITCH','pitch of the outside sound'],['FOLLOW',165,-50,'FOLLOW','loudness of the outside sound'],['PULSE',185,-50,'PULSE','low when it passes the threshold']];
const kd=Object.fromEntries(K.map(k=>[k[0],k])),jd=Object.fromEntries(J.map(j=>[j[0],j])),isIn=n=>IN.includes(n);
const base=Object.fromEntries(K.map(k=>[k[0],k[6]])),t=1/3,tt=2/3;
const F={'Scream lead':[{w1:t,m2:.8,w2:0,pt2:.504,o2:t,glide:.25,lp:.42,lpQ:.82,lpE:.75,e2a:.05,e2d:.62,e2s:.35,hp:.2,hpQ:.45},{}],
'Plain sawtooth':[{},{}],
'Rubber bass':[{w1:tt,pw:.2,o1:t,m2:.7,o2:0,lp:.2,lpQ:.62,lpE:.82,e2a:0,e2d:.52,e2s:.12,e2r:.3},{}],
'Random notes':[{w1:tt,pw:.3,m2:0,lp:.45,lpQ:.7,lpE:.6,fmE:.72,rate:.72,e2d:.5,e2s:0,e2r:.45,hold:0,e2a:0},{SHIN:'WHITE',CLOCK:'SQUARE',FM:'SHOUT',TRIG:'SQUARE'}],
'Slow vibrato flute':[{w1:0,m2:0,fmL:.17,rate:.72,e1d:.7,e1a:.75,e2a:.45,e2r:.45,lp:.6,hp:.25},{VCAIN:'TRI',MOD:'VCAOUT'}],
'Ring bell':[{m1:0,w2:1,m2:1,pt2:.77,o1:tt,o2:tt,e2a:0,e2d:.8,e2s:0,e2r:.75,hp:.35,lp:.85},{}],
'Kick drum':[{w1:0,o1:0,m1:.3,m2:0,lp:.1,lpQ:.97,lpE:.72,e2a:0,e2d:.5,e2s:0,e2r:.5,vol:.95},{}],
'Wind':[{w1:1,m2:0,lp:.42,lpQ:.72,lpL:.45,rate:.12,hp:.3,e2a:.75,e2r:.8},{}],
'Strip wah':[{w1:tt,pw:.35,m2:.8,pt2:.502,lp:.5,lpQ:.72,lpE:.72,e2s:1},{LO:'TOUCH'}],
'Follow a guitar':[{w1:t,m2:.6,lp:.35,lpQ:.6,lpE:.6,e2a:.05,e2d:.55,e2s:.4,xLev:.42,xHi:.35,xThr:.1},{CV12:'PITCH',TRIG:'PULSE',GAIN:'FOLLOW'},'loop']};
for(const k in F)delete F[k][0].hold;
let st={p:{...base,...F['Scream lead'][0]},c:{},oct:0,name:'Scream lead'},past=[],fut=[];
const snap=()=>JSON.stringify({p:st.p,c:st.c,name:st.name});
const mark=()=>{const s=snap();if(past[past.length-1]!==s){past.push(s);if(past.length>80)past.shift()}fut=[];btns()};
const btns=()=>{$('undo').disabled=!past.length;$('redo').disabled=!fut.length};
const back=(a,b)=>{if(!a.length)return;b.push(snap());Object.assign(st,JSON.parse(a.pop()));all();btns()};

// sound
let ac,node,an,post=()=>{};
async function start(){
  if(ac){if(ac.state!=='running')ac.resume().catch(()=>{});return}
  try{ac=new(window.AudioContext||window.webkitAudioContext)({latencyHint:'interactive'})}catch(e){$('msg').textContent='This browser has no sound support.';return}
  ac.resume().catch(()=>{});an=ac.createAnalyser();an.fftSize=2048;an.connect(ac.destination);
  const code=$('dsp').textContent;let ok=0;
  if(ac.audioWorklet)try{const u=URL.createObjectURL(new Blob([code+`;registerProcessor('ms',class extends AudioWorkletProcessor{constructor(){super();this.s=new Synth(sampleRate);this.k=0;this.port.onmessage=e=>this.s.msg(e.data)}process(i,o){const c=o[0];this.s.process(c[0],c[0].length);for(let j=1;j<c.length;j++)c[j].set(c[0]);if(++this.k%12===0)this.port.postMessage(this.s.L);return true}})`],{type:'text/javascript'}));
    await ac.audioWorklet.addModule(u);node=new AudioWorkletNode(ac,'ms',{numberOfInputs:0,outputChannelCount:[2]});node.port.onmessage=e=>leds(e.data);post=m=>node.port.postMessage(m);ok=1}catch(e){}
  if(!ok){const s=new Synth(ac.sampleRate);node=ac.createScriptProcessor(1024,0,2);node.onaudioprocess=e=>{const b=e.outputBuffer,a=b.getChannelData(0);s.process(a,a.length);b.getChannelData(1).set(a);leds(s.L)};post=m=>s.msg(m)}
  node.connect(an);window.msMode=ok?'worklet':'script';$('start').textContent='Sound is on';$('start').className='on';send(1);post({touch,note:cur,key:held.length||riffOn&&gate?1:0});if(xb)post({x:xb});draw()}
const send=j=>post({p:P.map(k=>st.p[k]),c:IN.map(i=>st.c[i]?OUT.indexOf(st.c[i]):-1),jump:j});
const Ls=[];const leds=l=>l&&l.forEach((v,i)=>Ls[i]&&Ls[i].classList.toggle('on',!!v));
function draw(){const c=$('scope'),g=c.getContext('2d'),d=new Float32Array(an.fftSize);const f=()=>{requestAnimationFrame(f);const w=c.clientWidth*2,h=128;if(c.width!==w){c.width=w;c.height=h}an.getFloatTimeDomainData(d);let s=0;while(s<1000&&!(d[s]<0&&d[s+1]>=0))s++;g.clearRect(0,0,w,h);g.strokeStyle='#e4e5e7';g.lineWidth=3;g.beginPath();for(let i=0;i<1000;i+=2)g.lineTo(i/998*w,h/2-Math.max(-1,Math.min(1,d[s+i]))*h*.45);g.stroke();let o='M';for(let i=0;i<=80;i++){const v=Math.max(-1,Math.min(1,d[s+i*9]*1.6));o+=(i?'L':'')+(X(-156.8)+i*.3).toFixed(2)+' '+(Y(-50)-v*5.8).toFixed(2)}$('oled').setAttribute('d',o)};f()}

// panel
const X=x=>x+200,Y=y=>62.5-y,say=(a,b)=>{$('rn').textContent=a;$('rv').textContent=b};
const rect=(s,w,h,x,y,r=0)=>{for(const c of['gr2','gr'])el('rect',{x:X(x)-w/2,y:Y(y)-h/2+(c==='gr2'?.5:0),width:w,height:h,rx:r,class:c},s)};
const line=(s,x1,y1,x2,y2)=>{el('path',{d:`M${X(x1)+(x1===x2?.5:0)} ${Y(y1)+(y1===y2?.5:0)}L${X(x2)+(x1===x2?.5:0)} ${Y(y2)+(y1===y2?.5:0)}`,class:'gr2'},s);el('path',{d:`M${X(x1)} ${Y(y1)}L${X(x2)} ${Y(y2)}`,class:'gr'},s)};
const kb=$('kb'),pb=$('pb'),ks=$('ks');
for(const s of[kb,pb]){const d=el('defs',{},s);d.innerHTML=`<linearGradient id="g${s.id}" x1="0" y1="0" x2=".5" y2="1"><stop offset="0" stop-color="#37393d"/><stop offset="1" stop-color="#2a2c2f"/></linearGradient><linearGradient id="d${s.id}" x1="0" y1="0" x2=".6" y2="1"><stop offset="0" stop-color="#2f3134"/><stop offset="1" stop-color="#161719"/></linearGradient><linearGradient id="l${s.id}" x1="0" y1="0" x2=".6" y2="1"><stop offset="0" stop-color="#85878b"/><stop offset="1" stop-color="#5b5d61"/></linearGradient>`;el('rect',{x:0,y:0,width:400,height:125,fill:`url(#g${s.id})`},s)}
[[-125,63,-125,-62.5],[-100,63,-100,-37.5],[-75,63,-75,-37.5],[-25,63,-25,-37.5],[-200,-37.5,50,-37.5],[-200,37.5,-125,37.5],[-200,12.5,-125,12.5],[-200,-12.5,-150,-12.5],[-150,12.5,-150,-12.5],[-25,37.5,50,37.5],[-25,12.5,50,12.5],[0,-37.5,0,-62.5],[25,-37.5,25,-62.5],[-200,-62.5,200,-62.5]].forEach(a=>line(kb,...a));line(pb,50,63,50,-62.5);
[[35.4,75,2],[55.4,125,2],[35.4,175,2],[55.4,85,-23],[55.4,145,-23],[115.4,135,-48]].forEach(([w,x,y])=>rect(pb,w,21.6,x,y,2.5));
// section names, centred
[['OSC 1',-162.5,56.4],['OSC 2',-162.5,31.4],['MIX',-175,6.4],['PITCH',-162.5,-18.6],['HIGH PASS',-112.5,56.4],['LOW PASS',-87.5,56.4],['VCA',-50,56.4],['LFO',12.5,56.4],['ENV 1',12.5,31.4],['ENV 2',12.5,6.4],['EXT IN',-62.5,-43.6]].forEach(a=>el('text',{x:X(a[1]),y:Y(a[2])+.3,class:'ti'},kb,a[0]));
el('text',{x:X(-177.2),y:Y(-52.6)+2.6,class:'nm'},kb,'MS-30');
// amplifier symbol and filter curves, in the model's own millimetres
const art=el('g',{transform:`translate(${X(0)} ${Y(0)}) scale(.8 -.8)`,fill:'none',stroke:'#cfd1d3','stroke-width':.6,'stroke-linecap':'round','stroke-linejoin':'round'},kb);
['M-71.6 34V44.14L-54.05 34L-71.6 23.86V34','M-79.725 34H-71.6','M-54.7 34H-45.275','M-62.5 15.475V27.11','M-64.45 24.51L-62.5 27.24L-60.55 24.51',
 'M-78.75-31.45L-77.125-30.2L-75.5-28.84L-73.875-27.3L-72.25-25.62L-70.625-24.8L-69-25.33L-67.375-25.89L-65.75-26.24','M-59.25-26.24L-57.625-25.89L-56-25.33L-54.375-24.8L-52.75-25.62L-51.125-27.3L-49.5-28.84L-47.875-30.2L-46.25-31.45'].forEach(d=>el('path',{d},art));
el('text',{x:X(-50),y:Y(7.2)+1},kb,'ENV 2 + EXT');
// the small screen beside the name: shows the sound as it plays
el('rect',{x:X(-144.8)-13.8,y:Y(-50)-8.8,width:27.6,height:17.6,rx:1.2,fill:'#141517'},kb);
el('rect',{x:X(-144.8)-12.8,y:Y(-50)-6.8,width:25.6,height:13.6,rx:1,fill:'#040506'},kb);
const oled=el('path',{id:'oled',fill:'none',stroke:'#f2f4f5','stroke-width':.65,'stroke-linejoin':'round','stroke-linecap':'round',d:'M'+[0,1.4,2.2,3.4,3.9,2.2,0,-1.4,-3.4,-2.8,-1.6,-1.4,0,1.4,2.2,3.4,3.9,2.2,0,-1.4,-3.4,-2.8,-1.6,-1.4,0].map((v,i)=>`${X(-154.8)+i*20/24} ${Y(-50)-v}`).join('L')},kb);
// wave pictures and octave numbers round the switches
const ic=(x,y,d)=>el('path',{d,transform:`translate(${X(x)} ${Y(y)})`,fill:'none',stroke:'#d3d5d8','stroke-width':.45},kb);
const sp=[[-7.8,-3.4],[-7.8,3.4],[7.8,3.4],[7.8,-3.4]];
[['M-1.4.8L0-.8L1.400.8','M-1.300.8V-.8L1.300.8','M-1.500.8V-.8H0V.8H1.500','M-1.500 0L-1-.8L-.5.8L0-.6L.5.800L1-.8L1.500.3'],['M-1.300.8V-.8L1.300.8','M-1.500.8V-.8H0V.8H1.500','M-1.500.8V-.8H-.7V.8H1.500','M1 0A1 1 0 1 1-1 0A1 1 0 1 1 1 0']].forEach((a,r)=>a.forEach((d,i)=>ic(-187.5+sp[i][0],50-25*r+sp[i][1],d)));
[['32','16','8','4'],['16','8','4','2']].forEach((a,r)=>a.forEach((d,i)=>el('text',{x:X(-137.5+sp[i][0]),y:Y(50-25*r+sp[i][1])+.8,style:'font-size:2.3px'},kb,d)));
const kn={},ang=v=>-150+300*v;
const setK=(id,v,quiet)=>{const k=kd[id];v=Math.max(0,Math.min(1,v));if(k[7])v=Math.round(v*k[7])/k[7];st.p[id]=v;const g=kn[id];let a=ang(v);if(k[7])a=[-116,-64,64,116][Math.round(v*3)];g.r.setAttribute('transform',`rotate(${a})`);g.g.setAttribute('aria-valuenow',Math.round(v*100));g.g.setAttribute('aria-valuetext',k[5](v));if(!quiet){say(k[4],k[5](v));send();keep()}};
for(const k of K){const[id,x,y,lab,full]=k,big=k[8]===2,lt=k[8],R=big?8:5;
  const g=el('g',{class:'kn',tabindex:0,role:'slider','aria-label':full,'aria-valuemin':0,'aria-valuemax':100,transform:`translate(${X(x)} ${Y(y)})`},kb);
  el('ellipse',{cx:.35,cy:big?1.1:.75,rx:R+.3,ry:R+.3,fill:'#0005'},g);el('circle',{r:R+1.8,fill:'transparent'},g);el('circle',{r:R,fill:lt?'url(#lkb)':'url(#dkb)',stroke:lt?'#5a5c5f':'#0e0f10','stroke-width':.3},g);
  const r=el('g',{},g);el('path',{d:big?'M0-7.2V-3':'M0-4.4V-1.7',stroke:lt?'#141516':'#e4e5e7','stroke-width':1,'stroke-linecap':'round'},r);
  el('circle',{r:R+1.3,class:'fo'},g);el('text',{x:X(x),y:Y(y)+(big?13.9:9.6)},kb,lab);kn[id]={g,r};
  let y0,v0;g.addEventListener('pointerdown',e=>{e.preventDefault();g.focus({preventScroll:true});g.setPointerCapture(e.pointerId);start();mark();y0=e.clientY-e.clientX;v0=st.p[id];say(full,k[5](v0));
    const mv=e=>setK(id,v0+(y0-(e.clientY-e.clientX))/(e.shiftKey?900:k[7]?120:200)),up=()=>{g.removeEventListener('pointermove',mv);if(st.p[id]===v0)past.pop(),btns()};g.addEventListener('pointermove',mv);g.addEventListener('pointerup',up,{once:true});g.addEventListener('pointercancel',up,{once:true})});
  g.addEventListener('dblclick',()=>{mark();setK(id,k[6])});
  g.addEventListener('pointerenter',e=>{if(!e.buttons)say(full,k[5](st.p[id]))});
  let wt;g.addEventListener('wheel',e=>{e.preventDefault();if(!wt)mark();clearTimeout(wt);wt=setTimeout(()=>wt=0,500);setK(id,st.p[id]-Math.sign(e.deltaY)*(k[7]?1/k[7]:.02))},{passive:false});
  g.addEventListener('keydown',e=>{const s=k[7]?1/k[7]:e.shiftKey?.002:.02,d={ArrowUp:s,ArrowRight:s,ArrowDown:-s,ArrowLeft:-s,PageUp:.1,PageDown:-.1}[e.key];if(d){mark();setK(id,st.p[id]+d)}else if(e.key==='Home'||e.key==='End'){mark();setK(id,e.key==='End'?1:0)}else return;e.preventDefault()})}
[[37.5,50],[4.5,-46],[4.5,-53],[37.5,-25]].forEach((a,i)=>{Ls.push(el('circle',{cx:X(a[0]),cy:Y(a[1]),r:1.2,class:'led'},kb));el('text',i%3?{x:X(7.5),y:Y(a[1])+.9,style:'text-anchor:start'}:{x:X(a[0]),y:Y(a[1])+6},kb,['RATE','PEAK','GATE','GATE'][i])});

// patch points and cables
const jk={};let pick=null,ghost=null;
for(const[id,x,y,lab,wh]of J){const g=el('g',{class:'jk',tabindex:0,role:'button','data-j':id,'aria-label':`${lab}, ${isIn(id)?'input':'output'}, ${wh}`,transform:`translate(${X(x)} ${Y(y)})`},pb);
  el('circle',{r:8,fill:'transparent'},g);el('circle',{r:4.6,fill:isIn(id)?'#26272a':'#c9cbce',stroke:'#1c1d1f','stroke-width':.3},g);el('circle',{r:3.2,fill:'#8c8e92'},g);el('circle',{r:1.9,fill:'#0d0e0f'},g);el('circle',{r:6,class:'fo'},g);
  el('text',{x:X(x),y:Y(y)-6.1},pb,lab);jk[id]=g;
  g.addEventListener('pointerenter',e=>{if(!e.buttons)say(`${lab} ${isIn(id)?'in':'out'}`,wh[0].toUpperCase()+wh.slice(1)+(st.c[id]?`. Fed by ${jd[st.c[id]][3]}`:''))});
  g.addEventListener('keydown',e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();tap(id)}if(e.key==='Delete'||e.key==='Backspace'){if(st.c[id]){mark();delete st.c[id];cables()}}if(e.key==='Escape')tap(null)});
  g.addEventListener('pointerdown',e=>{e.preventDefault();start();let from=id,moved=0;const sx=e.clientX,sy=e.clientY,was=pick;
    const mv=e=>{if(!moved&&Math.hypot(e.clientX-sx,e.clientY-sy)<6)return;if(!moved){moved=1;tap(null);if(isIn(id)&&st.c[id]){mark();from=st.c[id];delete st.c[id];cables();moved=2}hot(from)}
      const m=pb.getScreenCTM().inverse(),q=new DOMPoint(e.clientX,e.clientY).matrixTransform(m);if(!ghost)ghost=el('path',{class:'cb',style:'stroke:#fff;pointer-events:none'},pb);ghost.setAttribute('d',sag(X(jd[from][1]),Y(jd[from][2]),q.x,q.y))};
    const up=e=>{removeEventListener('pointermove',mv);removeEventListener('pointerup',up);removeEventListener('pointercancel',up);ghost&&ghost.remove();ghost=null;hot(null);if(!moved){pick=was;return tap(id)}
      const o=document.elementFromPoint(e.clientX,e.clientY),j=o&&o.closest&&o.closest('[data-j]');if(j)join(from,j.dataset.j,moved===2)};
    addEventListener('pointermove',mv);addEventListener('pointerup',up);addEventListener('pointercancel',up)})}
const cl=el('g',{},pb),sag=(a,b,c,d)=>{const m=Math.min(26,8+Math.hypot(a-c,b-d)*.22),o=Math.abs(c-a)<14?9:0;return`M${a} ${b}C${a+(c-a)*.15+o} ${b+m},${c-(c-a)*.15+o} ${d+m*(o?.5:1)},${c} ${d}`};
const hot=f=>{for(const i in jk)jk[i].classList.toggle('hot',!!f&&(i===f||isIn(i)!==isIn(f)))};
function tap(id){if(!id){pick=null;return hot(null)}if(pick&&pick!==id&&isIn(pick)!==isIn(id)){const a=pick;pick=null;hot(null);return join(a,id)}if(pick===id){pick=null;return hot(null)}pick=id;hot(id);say(jd[id][3]+' picked',isIn(id)?'Now choose an output to connect it to.':'Now choose an input to connect it to.')}
function join(a,b,done){if(isIn(a)===isIn(b))return say('That can’t connect','A cable runs from an output (light collar) to an input (dark collar).');const i=isIn(a)?a:b,o=isIn(a)?b:a;if(!done)mark();st.c[i]=o;cables();say(`${jd[o][3]} to ${jd[i][3]}`,`${jd[i][3]} ${jd[i][4]}.`)}
const tones=['#f0f0ee','#8f9296','#5f6267','#c3c5c8'];
function cables(){cl.replaceChildren();Object.entries(st.c).forEach(([i,o],n)=>{const d=sag(X(jd[o][1]),Y(jd[o][2]),X(jd[i][1]),Y(jd[i][2])),g=el('g',{role:'button','aria-label':`Remove cable from ${jd[o][3]} to ${jd[i][3]}`},cl);el('path',{d,class:'cs',transform:'translate(.6 1.400)'},g);el('path',{d,class:'cb',stroke:tones[n%4]},g);for(const j of[i,o])el('circle',{cx:X(jd[j][1]),cy:Y(jd[j][2]),r:3,fill:'#17181a',stroke:tones[n%4],'stroke-width':1,'pointer-events':'none'},g);
    const w=el('path',{d,class:'cw'},g);w.addEventListener('click',()=>{mark();delete st.c[i];cables();say('Cable removed',`${jd[o][3]} to ${jd[i][3]}`)})});
  // keep the sockets above the cables' grab area, so a new cable can start there
  $('clear').disabled=!Object.keys(st.c).length;send();keep()}
pb.addEventListener('pointerdown',e=>{if(e.target.classList.contains('cw')){const q=new DOMPoint(e.clientX,e.clientY).matrixTransform(pb.getScreenCTM().inverse());const j=J.find(j=>Math.hypot(X(j[1])-q.x,Y(j[2])-q.y)<5.5);if(j){e.stopPropagation();const w=e.target;w.style.pointerEvents='none';jk[j[0]].dispatchEvent(new PointerEvent('pointerdown',e));setTimeout(()=>w.style.pointerEvents='',400)}}},true);

// keyboard and strip
el('rect',{x:0,y:125,width:400,height:110,fill:'#2a2c2f'},ks);el('path',{d:'M0 125.300H400',class:'gr'},ks);
el('rect',{x:X(-154.9)-.8,y:Y(-81),width:347,height:92.500,fill:'#1c1d1f'},ks);
const ke=[],W=[0,2,4,5,7,9,11];
for(let i=0;i<22;i++){const n=12*Math.floor(i/7)+W[i%7];ke[n]=el('path',{d:`M${X(-154.6)+i*15.7+.2} 143.700h15.300v88.500a1.200 1.200 0 0 1-1.200 1.200h-12.900a1.200 1.200 0 0 1-1.200-1.200z`,class:'wk','data-n':n},ks)}
for(let i=0;i<21;i++)if(![2,6].includes(i%7)){const n=12*Math.floor(i/7)+W[i%7]+1,off={1:-1.400,3:1.400,6:-1.700,8:0,10:1.700}[n%12];ke[n]=el('rect',{x:X(-154.6)+(i+1)*15.7-4.2+off,y:143.500,width:8.400,height:57,rx:.8,class:'bk','data-n':n},ks)}
el('rect',{x:X(-178)-11,y:Y(-117)-38.500,width:22,height:77,rx:4,fill:'#242527',stroke:'#1a1b1c','stroke-width':.6},ks);
const sl=el('path',{d:'M27.500 147V212',stroke:'#0e0f10','stroke-width':.8},ks),dot=el('circle',{cx:27.500,cy:179.500,r:1.3,fill:'#fff'},ks);el('text',{x:22,y:225},ks,'TOUCH');
const sr=el('rect',{x:11,y:141,width:22,height:77,rx:4,fill:'transparent',style:'cursor:ns-resize',tabindex:0,role:'slider','aria-label':'Touch strip','aria-valuemin':-5,'aria-valuemax':5,'aria-valuenow':0},ks);
let touch=0;const setT=(v,tp)=>{touch=Math.max(-5,Math.min(5,v));dot.setAttribute('cy',179.5-touch*6.3);sr.setAttribute('aria-valuenow',touch.toFixed(1));post({touch,tap:tp});say('Touch strip',(touch>0?'+':'')+touch.toFixed(1)+' V'+(OUTused('TOUCH')||OUTused('TAP')?'':'. Patch TOUCH or TAP to use it'))};const OUTused=o=>Object.values(st.c).includes(o);
sr.addEventListener('pointerdown',e=>{e.preventDefault();sr.setPointerCapture(e.pointerId);start();const f=e=>{const q=new DOMPoint(e.clientX,e.clientY).matrixTransform(ks.getScreenCTM().inverse());setT((179.5-q.y)/6.3,1)};f(e);sr.onpointermove=f;sr.onpointerup=sr.onpointercancel=()=>{sr.onpointermove=null;post({tap:0})}});
sr.addEventListener('keydown',e=>{const d={ArrowUp:.5,ArrowDown:-.5}[e.key];if(d){e.preventDefault();setT(touch+d,1);setTimeout(()=>post({tap:0}),120)}});
let held=[],cur=12,last=12,latch=0,riffOn=0,gate=0,rt;
const show=()=>ke.forEach((k,n)=>k.classList.toggle('dn',held.includes(n)||riffOn&&gate&&n===cur||latch&&!held.length&&n===cur));
const nn=n=>['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'][n%12]+(2+Math.floor(n/12));
function on(n){if(!ke[n]||held.includes(n))return;start();held.push(n);last=n;if(!riffOn){cur=n;post({note:n,key:1})}say('Note '+nn(n),'');show()}
function off(n){held=held.filter(x=>x!==n);if(riffOn)return show();if(held.length){cur=held[held.length-1];post({note:cur,key:1})}else if(!latch)post({key:0});show()}
const pt={};ks.addEventListener('pointerdown',e=>{const n=e.target.dataset.n;if(n==null)return;e.preventDefault();pt[e.pointerId]=+n;on(+n)});
addEventListener('pointermove',e=>{if(pt[e.pointerId]==null)return;const o=document.elementFromPoint(e.clientX,e.clientY),n=o&&o.dataset&&o.dataset.n;if(n!=null&&+n!==pt[e.pointerId]){const a=pt[e.pointerId];pt[e.pointerId]=+n;on(+n);off(a)}});
for(const x of['pointerup','pointercancel'])addEventListener(x,e=>{if(pt[e.pointerId]!=null){off(pt[e.pointerId]);delete pt[e.pointerId]}});
const map='awsedftgyhujkolp',dn={};
addEventListener('keydown',e=>{if(/INPUT|TEXTAREA|SELECT/.test(e.target.tagName))return;const k=e.key.toLowerCase();if((e.metaKey||e.ctrlKey)&&k==='z'){e.preventDefault();return e.shiftKey?back(fut,past):back(past,fut)}if(e.metaKey||e.ctrlKey||e.altKey||e.repeat)return;if(k==='z'||k==='x'){st.oct=Math.max(-1,Math.min(1,st.oct+(k==='x'?1:-1)));return say('Computer keys','Octave '+(st.oct>0?'+':'')+st.oct)}const i=map.indexOf(k);if(i>=0){const n=12+12*st.oct+i;dn[k]=n;on(n)}});
addEventListener('keyup',e=>{const k=e.key.toLowerCase();if(dn[k]!=null){off(dn[k]);delete dn[k]}});
addEventListener('blur',()=>{[...held].forEach(off);for(const k in dn)delete dn[k]});
$('latch').onclick=()=>{start();latch=!latch;$('latch').setAttribute('aria-pressed',latch);if(latch){if(riffOn)$('riff').click();post({note:cur,key:1})}else if(!held.length)post({key:0});show()};
let stp=0;const rf=[0,0,12,0,3,5,7,10];
function tick(){const l=60000/$('bpm').value/2;let n=last+rf[stp++%8];while(n>36)n-=12;cur=n;gate=1;post({note:n,key:1});show();clearTimeout(rt);rt=setTimeout(()=>{gate=0;post({key:0});show();rt=setTimeout(tick,l*.4)},l*.6)}
$('riff').onclick=async()=>{await start();riffOn=!riffOn;$('riff').setAttribute('aria-pressed',riffOn);$('riff').textContent=riffOn?'Stop riff':'Play riff';clearTimeout(rt);if(riffOn){if(latch){latch=0;$('latch').setAttribute('aria-pressed',false)}stp=0;tick()}else{gate=0;post({key:0});show()}};
$('bpm').oninput=()=>$('bpmv').textContent=$('bpm').value+' bpm';

// outside sound
let xb=null;const setX=(b,n)=>{xb=b;post({x:b});$('loop').setAttribute('aria-pressed',n==='loop')};
function loop(){const r=ac.sampleRate,n=[45,45,52,50,48,45,43,40],l=Math.floor(r*.3),b=new Float32Array(l*8);n.forEach((m,i)=>{const f=440*2**((m-69)/12),N=Math.round(r/f),d=Array.from({length:N},(_,j)=>Math.sin(6.2832*j/N)+.5*Math.sin(12.566*j/N)+.25*Math.sin(18.85*j/N));for(let j=0;j<l;j++){const k=j%N;b[i*l+j]=.5*d[k]*Math.min(1,(l-j)/600);d[k]=.995*(.6*d[k]+.4*d[(k+1)%N])}});return b}
$('loop').onclick=async()=>{await start();if(!ac)return;if($('loop').getAttribute('aria-pressed')==='true')return setX(null);setX(loop(),'loop');say('Test loop into EXT IN','It is only heard through what you patch.')};
$('stopx').onclick=()=>setX(null);
$('file').onchange=async e=>{const f=e.target.files[0];if(!f)return;await start();try{const a=await ac.decodeAudioData(await f.arrayBuffer());setX(a.getChannelData(0).slice(0,ac.sampleRate*120));say(f.name,'Playing into EXT IN. Patch AMP to EXT to hear it.')}catch(x){say('That file won’t play','Try an MP3 or WAV.')}};

// sounds
const KEY='ms30-sounds';let mine={};try{mine=JSON.parse(localStorage.getItem(KEY))||{}}catch(e){}
const store=()=>{try{localStorage.setItem(KEY,JSON.stringify(mine));return 1}catch(e){return 0}};
const clean=s=>{const p={...base},c={};for(const k in base)if(isFinite(s.p&&s.p[k])&&s.p[k]!==null)p[k]=Math.max(0,Math.min(1,+s.p[k]));for(const i of IN)if(s.c&&OUT.includes(s.c[i]))c[i]=s.c[i];return{p,c}};
function list(){const s=$('preset');s.replaceChildren();const g=(l,a,pre)=>{if(!a.length)return;const o=document.createElement('optgroup');o.label=l;a.forEach(n=>{const x=document.createElement('option');x.value=pre+n;x.textContent=n;o.append(x)});s.append(o)};g('Starter sounds',Object.keys(F),'f:');g('Saved here',Object.keys(mine),'m:');s.value=(F[st.name]?'f:':'m:')+st.name}
$('preset').onchange=async()=>{const v=$('preset').value,n=v.slice(2),s=v[0]==='f'?{p:F[n][0],c:F[n][1]}:mine[n];mark();Object.assign(st,clean(s),{name:n});all();if(v[0]==='f'&&F[n][2]&&$('loop').getAttribute('aria-pressed')!=='true')$('loop').click();if(v[0]==='f'&&F[n][2]&&riffOn)$('riff').click();say(n,v[0]==='f'?({'Random notes':'The LFO plays it. No keys needed.','Strip wah':'Hold a key and slide on the touch strip.','Follow a guitar':'The test loop plays the synth. No keys needed.','Kick drum':'Only the low pass is sounding, driven past whistling.','Slow vibrato flute':'Hold a long note and the wobble fades in.'}[n]||'Press Play riff or use the keys.'):'')};
$('save').onclick=()=>{const n=$('nm').value.trim();if(!n)return $('msg').textContent='Give it a name first.';mine[n]=clean(st);st.name=n;$('msg').textContent=store()?`Saved “${n}”.`:'This browser won’t save here. Use Copy this sound.';list()};
$('del').onclick=()=>{const n=$('preset').value.slice(2);if($('preset').value[0]!=='m'||!mine[n])return $('msg').textContent='Choose one of your saved sounds first.';delete mine[n];store();list();$('msg').textContent=`Deleted “${n}”.`};
$('copy').onclick=async()=>{const s=JSON.stringify({p:Object.fromEntries(Object.entries(st.p).map(([k,v])=>[k,+v.toFixed(3)])),c:st.c});$('code').value=s;try{await navigator.clipboard.writeText(s);$('msg').textContent='Copied.'}catch(e){$('code').select();$('msg').textContent='Select the code above and copy it.'}};
$('load').onclick=()=>{try{const s=clean(JSON.parse($('code').value));mark();Object.assign(st,s);all();$('msg').textContent='Loaded.'}catch(e){$('msg').textContent='That code isn’t a sound. Copy the whole line.'}};
$('undo').onclick=()=>back(past,fut);$('redo').onclick=()=>back(fut,past);$('clear').onclick=()=>{mark();st.c={};cables();say('Cables removed','Undo brings them back.')};$('start').onclick=start;
function keep(){window.claude?.hot?.snapshot(()=>({p:st.p,c:st.c,name:st.name,nm:$('nm').value,code:$('code').value,bpm:$('bpm').value}))}
function all(){for(const k in st.p)setK(k,st.p[k],1);cables();list()}
for(const i of['nm','code','bpm'])$(i).addEventListener('input',keep);
const boot=d=>{if(d&&d.p){Object.assign(st,clean(d),{name:d.name||st.name});$('nm').value=d.nm||'';$('code').value=d.code||'';if(d.bpm)$('bpm').value=d.bpm;$('bpm').oninput()}all()};
all();window.claude?.hot?.ready?window.claude.hot.ready(boot):boot(window.claude?.hot?.data);
}
