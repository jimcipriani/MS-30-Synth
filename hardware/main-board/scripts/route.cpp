// negotiated-congestion grid router, 2 layers
#include <bits/stdc++.h>
using namespace std;
const double G=0.125, TW=0.2, CL=0.186, VR=0.3;
int W,H; double ox,oy,ex1,ey1;
struct Pad{double x0,y0,x1,y1;int net;int layers;};   // net 0 = obstacle
int main(){
  ifstream in("route.in"); double tx0,ty,tx1; in>>ox>>oy>>ex1>>ey1>>tx0>>ty>>tx1; double bodyTop=oy; oy=ty;
  W=int((ex1-ox)/G)+1; H=int((ey1-oy)/G)+1; int N=W*H;
  int nh; in>>nh; vector<array<double,2>> holes(nh); for(auto&h:holes) in>>h[0]>>h[1];
  int np; in>>np; vector<Pad> pads(np); for(auto&p:pads) in>>p.x0>>p.y0>>p.x1>>p.y1>>p.net>>p.layers;
  int nn; in>>nn; vector<vector<int>> netp(nn+1); vector<int> isg(nn+1,0);
  for(int i=1;i<=nn;i++){int k; in>>isg[i]>>k; netp[i].resize(k); for(int&v:netp[i]) in>>v;}
  // fixed ownership: 0 free, n owned by net n, -1 blocked
  vector<int> own[2], vown[2], raw[2];
  for(int l=0;l<2;l++){own[l].assign(N,0);vown[l].assign(N,0);raw[l].assign(N,0);}
  auto claim=[&](vector<int>&g,int c,int n){ if(n==0) g[c]=-1; else if(g[c]==0) g[c]=n; else if(g[c]!=n) g[c]=-1; };
  auto stamp=[&](vector<int>&g,const Pad&p,double r){
    int a=max(0,int(floor((p.x0-r-ox)/G))),b=min(W-1,int(ceil((p.x1+r-ox)/G))),c=max(0,int(floor((p.y0-r-oy)/G))),d=min(H-1,int(ceil((p.y1+r-oy)/G)));
    for(int y=c;y<=d;y++)for(int x=a;x<=b;x++){double X=ox+x*G,Y=oy+y*G;double dx=max({p.x0-X,0.0,X-p.x1}),dy=max({p.y0-Y,0.0,Y-p.y1}); if(dx*dx+dy*dy<r*r) claim(g,y*W+x,p.net);} };
  for(auto&p:pads) for(int l=0;l<2;l++) if(p.layers>>l&1){
    stamp(own[l],p,CL+TW/2); stamp(vown[l],p,CL+VR);
    for(int y=max(0,int(ceil((p.y0-oy)/G)));y<=min(H-1,int(floor((p.y1-oy)/G)));y++)for(int x=max(0,int(ceil((p.x0-ox)/G)));x<=min(W-1,int(floor((p.x1-ox)/G)));x++) raw[l][y*W+x]=p.net?p.net:-1;
  }
  for(int l=0;l<2;l++){
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){int c=y*W+x;double X=ox+x*G,Y=oy+y*G;
      bool inTab=X>tx0+0.6&&X<tx1-0.6&&Y>ty+0.6; bool edge=X<ox+0.6||X>ex1-0.6||(Y<bodyTop+0.6&&!inTab)||Y>ey1-0.6;
      for(auto&h:holes) if(hypot(X-h[0],Y-h[1])<3.8+0.75) edge=true;
      if(edge){own[l][c]=-1;vown[l][c]=-1;raw[l][c]=0;}
      if(raw[l][c]>0){own[l][c]=raw[l][c];}
    }
  }
  vector<uint16_t> use[2]; vector<float> hist[2]; for(int l=0;l<2;l++){use[l].assign(N,0);hist[l].assign(N,0);}
  struct Path{vector<int> cells; vector<int> vias; vector<vector<int>> segs;};
  vector<Path> paths(nn+1);
  auto disc=[&](int c,double r,int l,vector<int>&out){int x=c%W,y=c/W,k=int(ceil(r/G));for(int dy=-k;dy<=k;dy++)for(int dx=-k;dx<=k;dx++){if(hypot(dx*G,dy*G)>=r)continue;int X=x+dx,Y=y+dy;if(X<0||Y<0||X>=W||Y>=H)continue;out.push_back((Y*W+X)*2+l);}};
  auto footprint=[&](const Path&p){vector<int> s; for(int u:p.cells) disc(u/2,TW+CL,u&1,s); for(int v:p.vias){disc(v,VR+CL+TW/2,0,s);disc(v,VR+CL+TW/2,1,s);} sort(s.begin(),s.end());s.erase(unique(s.begin(),s.end()),s.end());return s;};
  vector<vector<int>> fp(nn+1);
  vector<float> g(2*N); vector<int> par(2*N),gen(2*N,0),closed(2*N,0),tree(2*N,0); int G_=0,T_=0;
  double pres=0.6;
  auto padcells=[&](int pi){vector<int> c;Pad p=pads[pi];{double sx=(p.x1-p.x0)*0.25,sy=(p.y1-p.y0)*0.25;p.x0+=sx;p.x1-=sx;p.y0+=sy;p.y1-=sy;}for(int l=0;l<2;l++)if(p.layers>>l&1){
      for(int y=max(0,int(ceil((p.y0-oy)/G)));y<=min(H-1,int(floor((p.y1-oy)/G)));y++)for(int x=max(0,int(ceil((p.x0-ox)/G)));x<=min(W-1,int(floor((p.x1-ox)/G)));x++)c.push_back((y*W+x)*2+l);
      if(c.empty()){int x=int(round(((p.x0+p.x1)/2-ox)/G)),y=int(round(((p.y0+p.y1)/2-oy)/G));c.push_back((y*W+x)*2+l);}
    } return c;};
  set<int> gv;
  auto viaok=[&](int c,int n){return (vown[0][c]==0||vown[0][c]==n)&&(vown[1][c]==0||vown[1][c]==n);};
  auto viacost=[&](int c){int k=1;float s=0;int x=c%W,y=c/W;for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int X=x+dx,Y=y+dy;if(X<0||Y<0||X>=W||Y>=H)continue;for(int l=0;l<2;l++)s+=use[l][Y*W+X];}return s;};
  // search from source set to target cells (or, for ground, to any legal via spot)
  auto search=[&](int n,const vector<int>&src,int tpad,bool gnd,vector<int>&out,bool&ok){
    ++G_; ok=false; double tx=0,ty=0; if(!gnd){const Pad&p=pads[tpad];tx=((p.x0+p.x1)/2-ox)/G;ty=((p.y0+p.y1)/2-oy)/G; ++T_; for(int c:padcells(tpad))tree[c]=T_;}
    auto h=[&](int u)->float{ if(gnd) return 0; int c=u/2;double dx=fabs(c%W-tx),dy=fabs(c/W-ty);return float((max(dx,dy)+0.414*min(dx,dy))*1.05);};
    priority_queue<pair<float,int>,vector<pair<float,int>>,greater<pair<float,int>>> q;
    for(int u:src){gen[u]=G_;g[u]=0;par[u]=-1;q.push({h(u),u});}
    int dx[8]={1,-1,0,0,1,1,-1,-1},dy[8]={0,0,1,-1,1,-1,1,-1};
    while(!q.empty()){
      int u=q.top().second;q.pop(); if(closed[u]==G_)continue; closed[u]=G_;
      int c=u/2,l=u&1,x=c%W,y=c/W;
      bool goal=!gnd&&tree[u]==T_;
      if(gnd&&g[u]>5&&viaok(c,n)&&viacost(c)==0){goal=true; for(int v:gv){double d=hypot((v%W-x)*G,(v/W-y)*G); if(v!=c&&d<0.75){goal=false;break;}}}
      if(goal){for(int v=u;v>=0;v=par[v])out.push_back(v);ok=true;return;}
      auto relax=[&](int v,float nd){ if(gen[v]!=G_||nd<g[v]){gen[v]=G_;g[v]=nd;par[v]=u;q.push({nd+h(v),v});} };
      for(int d=0;d<8;d++){int X=x+dx[d],Y=y+dy[d];if(X<0||Y<0||X>=W||Y>=H)continue;int nc=Y*W+X;int o=own[l][nc];if(o!=0&&o!=n)continue;
        float step=(d<4?1.f:1.414f)*(1+hist[l][nc])*float(1+pres*use[l][nc]);
        if(l==0 && d>=2 && d<4) step*=1.15f; if(l==1 && d<2) step*=1.15f;
        relax(nc*2+l,g[u]+step);}
      if(viaok(c,n)){int nl=1-l;int o=own[nl][c];if(o==0||o==n){ relax(c*2+nl,g[u]+12*(1+hist[nl][c])+float(pres*4*viacost(c))); }}
    }
  };
  for(int i=0;i<0;i++){}
  vector<int> order; for(int i=1;i<=nn;i++) if(netp[i].size()>=2||isg[i]) order.push_back(i);
  auto span=[&](int n){double a=1e9,b=-1e9,c=1e9,d=-1e9;for(int p:netp[n]){a=min(a,pads[p].x0);b=max(b,pads[p].x1);c=min(c,pads[p].y0);d=max(d,pads[p].y1);}return b-a+d-c;};
  sort(order.begin(),order.end(),[&](int a,int b){if(isg[a]!=isg[b])return isg[a]>isg[b];return span(a)<span(b);});
  int fails=0,over=0;
  vector<char> dirty(nn+1,1);
  for(int it=0;it<80;it++){
    fails=0;
    for(int n:order){
      if(!dirty[n])continue;
      for(int u:fp[n])use[u&1][u/2]--; fp[n].clear(); Path P;
      if(isg[n]){
        gv.clear();
        for(int pi:netp[n]){ if(pads[pi].layers==3) continue; vector<int> out;bool ok; search(n,padcells(pi),-1,true,out,ok);
          if(!ok){fails++;fprintf(stderr,"gnd fail pad %.1f %.1f\n",pads[pi].x0,pads[pi].y0);continue;}
          P.vias.push_back(out[0]/2); gv.insert(out[0]/2); for(int u:out)P.cells.push_back(u); reverse(out.begin(),out.end()); P.segs.push_back(out); }
      } else {
        vector<int> src=padcells(netp[n][0]); vector<int> left(netp[n].begin()+1,netp[n].end());
        while(!left.empty()){
          // nearest remaining pad to any connected cell
          int bi=0;double bd=1e18; for(int i=0;i<(int)left.size();i++){const Pad&p=pads[left[i]];double px=((p.x0+p.x1)/2-ox)/G,py=((p.y0+p.y1)/2-oy)/G;for(size_t k=0;k<src.size();k+=7){int c=src[k]/2;double d=fabs(c%W-px)+fabs(c/W-py);if(d<bd){bd=d;bi=i;}}}
          int t=left[bi];left.erase(left.begin()+bi); vector<int> out;bool ok; search(n,src,t,false,out,ok);
          if(!ok){fails++;fprintf(stderr,"fail net %d at %.1f %.1f\n",n,pads[t].x0,pads[t].y0);continue;}
          reverse(out.begin(),out.end()); P.segs.push_back(out);
          for(size_t i=1;i<out.size();i++) if((out[i]&1)!=(out[i-1]&1)) P.vias.push_back(out[i]/2);
          for(int u:out){P.cells.push_back(u);src.push_back(u);} for(int u:padcells(t))src.push_back(u);
        }
      }
      paths[n]=P; fp[n]=footprint(P); for(int u:fp[n])use[u&1][u/2]++;
    }
    // find conflicts
    over=0; vector<char> nd(nn+1,0);
    for(int n:order){bool bad=false; auto&P=paths[n];
      for(int u:P.cells) if(use[u&1][u/2]>1){bad=true;hist[u&1][u/2]+=0.5f;over++;}
      for(int v:P.vias){ for(int l=0;l<2;l++){vector<int> s;disc(v,TW/2+0.01,l,s); for(int u:s) if(use[l][u/2]>1){bad=true;hist[l][u/2]+=0.5f;over++;}}}
      nd[n]=bad;}
    fprintf(stderr,"iter %d overused %d fails %d\n",it,over,fails);
    if(over==0)break; dirty=nd; pres=min(pres*1.6,200.0);
  }
  FILE*f=fopen("route.out","w");
  for(int n:order){auto&P=paths[n];
    for(auto&s:P.segs){ // merge collinear runs
      size_t i=0; while(i+1<s.size()){ if((s[i]&1)!=(s[i+1]&1)){i++;continue;} int dc=s[i+1]/2-s[i]/2; size_t j=i+1; while(j+1<s.size()&&(s[j+1]&1)==(s[j]&1)&&s[j+1]/2-s[j]/2==dc)j++;
        int a=s[i]/2,b=s[j]/2; fprintf(f,"T %d %d %.3f %.3f %.3f %.3f\n",n,s[i]&1,ox+a%W*G,oy+a/W*G,ox+b%W*G,oy+b/W*G); i=j; } }
    set<int> vs(P.vias.begin(),P.vias.end()); for(int v:vs) fprintf(f,"V %d %.3f %.3f\n",n,ox+v%W*G,oy+v/W*G);
  }
  int gn=0; for(int n:order) if(isg[n]) gn=n; int st=0;
  vector<array<int,2>> placed; if(gn) for(int pass=0;pass<1;pass++) for(int y=8;y<H-8;y+=(pass?5:30)) for(int x=8;x<W-8;x+=(pass?5:30)){ bool ok=true; if(pass) for(auto&q:placed) if(hypot(q[0]-x,q[1]-y)<18){ok=false;break;}
    for(int dy=(pass?-1:-5);dy<=(pass?1:5)&&ok;dy++)for(int dx=(pass?-1:-5);dx<=(pass?1:5);dx++){int c=(y+dy)*W+x+dx; if(use[0][c]||use[1][c]||own[0][c]||own[1][c]||vown[0][c]||vown[1][c]){ok=false;break;}}
    if(ok){fprintf(f,"V %d %.3f %.3f\n",gn,ox+x*G,oy+y*G);st++;placed.push_back({x,y});} }
  fprintf(stderr,"stitch %d\n",st);
  fclose(f); fprintf(stderr,"done overused %d fails %d\n",over,fails);
}
