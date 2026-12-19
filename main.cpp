// __IPHONEOS__ is defined by SDL_platform.h, so it is not available before SDL.h is included.
#if defined(__APPLE__) && defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__)
#define GANGQIN_IOS 1
#endif
#if !defined(GANGQIN_IOS) && !defined(__ANDROID__)
#define SDL_MAIN_HANDLED
#endif
#if defined(GANGQIN_IOS)

#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#else

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>

#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <cstring>
#include <tuple>
#include <iterator>
#include <map>
#include <random>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#endif
using namespace std;
static const double PI=3.14159265358979323846;
static SDL_Window* win=nullptr; static SDL_Renderer* ren=nullptr; static TTF_Font *font=nullptr,*big=nullptr,*small=nullptr,*musicFont=nullptr;
static int W=1170,H=675; static mt19937 rng{random_device{}()};
struct Color {Uint8 r,g,b,a=255;};
static Color bg{237,243,249},ink{36,52,73},blue{37,99,235},muted{100,116,139},green{22,163,74},yellow{250,204,21};
static void color(Color c){SDL_SetRenderDrawColor(ren,c.r,c.g,c.b,c.a);} static void fill(SDL_Rect r,Color c){color(c);SDL_RenderFillRect(ren,&r);} static void border(SDL_Rect r,Color c){color(c);SDL_RenderDrawRect(ren,&r);}
static void text(const string&s,int x,int y,Color c,TTF_Font*f=nullptr,bool center=false){if(!f)f=font;if(!f||s.empty())return;SDL_Color cc{c.r,c.g,c.b,c.a};auto surf=TTF_RenderUTF8_Blended(f,s.c_str(),cc);if(!surf)return;auto tex=SDL_CreateTextureFromSurface(ren,surf);if(tex){SDL_Rect d{x-(center?surf->w/2:0),y,surf->w,surf->h};SDL_RenderCopy(ren,tex,nullptr,&d);SDL_DestroyTexture(tex);}SDL_FreeSurface(surf);}
static string utf8(uint32_t cp){string o;if(cp<128)o+=char(cp);else if(cp<2048){o+=char(192|(cp>>6));o+=char(128|(cp&63));}else{o+=char(224|(cp>>12));o+=char(128|((cp>>6)&63));o+=char(128|(cp&63));}return o;}
static void glyph(uint32_t cp,int x,int y,int h,Color c){if(!musicFont)return;SDL_Color fg{c.r,c.g,c.b,c.a};SDL_Surface* sf=TTF_RenderUTF8_Blended(musicFont,utf8(cp).c_str(),fg);if(!sf)return;SDL_Texture* tx=SDL_CreateTextureFromSurface(ren,sf);if(tx){int w=max(1,int(double(sf->w)*h/max(1,sf->h)));SDL_Rect r{x-w/2,y-h/2,w,h};SDL_RenderCopy(ren,tx,nullptr,&r);SDL_DestroyTexture(tx);}SDL_FreeSurface(sf);}
static void ellipse(int x,int y,int rx,int ry,Color c){
    color(c);const double a=-22.0*PI/180.0,ca=cos(a),sa=sin(a);
    int bx=int(ceil(sqrt(rx*rx*ca*ca+ry*ry*sa*sa)));
    int by=int(ceil(sqrt(rx*rx*sa*sa+ry*ry*ca*ca)));
    for(int yy=-by;yy<=by;yy++){
        int left=10000,right=-10000;
        for(int xx=-bx;xx<=bx;xx++){
            double u=xx*ca+yy*sa,v=-xx*sa+yy*ca;
            if(u*u/(rx*rx)+v*v/(ry*ry)<=1.0){left=min(left,xx);right=max(right,xx);}
        }
        if(left<=right)SDL_RenderDrawLine(ren,x+left,y+yy,x+right,y+yy);
    }
}
static void dot(int x,int y,Color c){ellipse(x,y,3,3,c);}
static void numberAt(int n,SDL_Rect r,int y,Color c){text(to_string(n),r.x+r.w/2,y,c,small,true);}
static bool hit(SDL_Rect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static const char* scales[]={"C大调","D大调","E大调","F大调","G大调"};
static const int pcs[5][7]={{0,2,4,5,7,9,11},{2,4,6,7,9,11,1},{4,6,8,9,11,1,3},{5,7,9,10,0,2,4},{7,9,11,0,2,4,6}};
static const char* spell[5][7]={{"C","D","E","F","G","A","B"},{"D","E","F♯","G","A","B","C♯"},{"E","F♯","G♯","A","B","C♯","D♯"},{"F","G","A","B♭","C","D","E"},{"G","A","B","C","D","E","F♯"}};
static const char* names[]={"C","C♯","D","D♯","E","F","F♯","G","G♯","A","A♯","B"};
static string noteName(int m){return string(names[m%12])+to_string(m/12-1);} static bool black(int m){int p=m%12;return p==1||p==3||p==6||p==8||p==10;}
static int degree(int scale,int m){for(int i=0;i<7;i++)if(pcs[scale][i]==m%12)return i+1;return 0;}
static int keyToMidi(SDL_Keycode k,int scale){
    const string middle="1234567",low="qwertyu",high="asdfghj";
    int octave=0,degreeIndex=-1;
    auto findKey=[&](const string& keys){auto i=keys.find(char(k));return i==string::npos?-1:int(i);};
    if((degreeIndex=findKey(middle))>=0)octave=0;
    else if((degreeIndex=findKey(low))>=0)octave=-1;
    else if((degreeIndex=findKey(high))>=0)octave=1;
    else return -1;
    int root=pcs[scale][0],pc=pcs[scale][degreeIndex];
    return 60+root+((pc-root+12)%12)+12*octave;
}
static int octaveShift(int midi,int scale){int root=60+pcs[scale][0];int delta=midi-root;return delta>=0?delta/12:-((-delta+11)/12);}
static void drawDots(int midi,int scale,int x,int above,int below){int shift=octaveShift(midi,scale);int count=min(3,abs(shift));for(int i=0;i<count;i++)dot(x,shift>0?above-i*10:below+i*10,blue);}
static Mix_Chunk* chunks[61]{};static int audioRate=22050;
static Mix_Chunk* sound(int midi){if(midi<36||midi>96)return nullptr;auto &ch=chunks[midi-36];if(ch)return ch;int n=int(audioRate*1.25);vector<int16_t> pcm(n);double freq=440*pow(2.,(midi-69)/12.);double amps[]={.74,.22,.12,.065,.035,.018};for(int i=0;i<n;i++){double t=double(i)/audioRate,env=min(1.,t/.009)*min(1.,(1.25-t)/.18)*exp(-2.35*t),v=0;for(int k=1;k<=6;k++)v+=amps[k-1]*sin(2*PI*freq*k*t)*exp(-.48*(k-1)*t);v+=.07*sin(2*PI*freq*8*t)*exp(-65*t);pcm[i]=int16_t(clamp(v*env*.72,-1.,1.)*32767);}ch=Mix_QuickLoad_RAW((Uint8*)SDL_malloc(n*2),n*2);if(ch){memcpy(ch->abuf,pcm.data(),n*2);ch->allocated=1;}return ch;}
static void play(int m){auto c=sound(m);if(c){Mix_HaltChannel(0);Mix_Volume(0,108);Mix_PlayChannel(0,c,0);}}
struct Button{SDL_Rect r;string label;function<void()> action;bool enabled=true;};
struct Combo{SDL_Rect r;vector<string> items;int selected=0;bool opened=false;function<void()> changed;string value()const{return items.empty()?"":items[selected];}};
static vector<Button> buttons;static vector<Combo> combos;
static int mode(){return combos.empty()?0:combos[0].selected;}

static void button(SDL_Rect r,string s,function<void()>f){buttons.push_back({r,s,f,true});}
static void combo(SDL_Rect r,vector<string> a,function<void()>f={}){combos.push_back({r,a,0,false,f});}
static int target=-1,active=-1,hint=-1,currentScale=0,correct=0,attempts=0,notationMidi=-1,notationDegree=0;
static string notationSpell="",status="点击「开始训练」，听音后选择对应琴键",mapInfo="",demoName="";
static bool locked=false,playing=false,micOn=false,mapVisible=true,notationVisible=true;
static int performanceScale=0;static vector<pair<int,double>> scoreNotes;
static Uint32 nextAt=0,animAt=0;static int animPhase=25;
static vector<pair<int,double>> sequence;static size_t seqPos=0;static int seqScale=0;static double beatMs=440;
static map<int,vector<pair<int,double>>> imported;
static SDL_Rect pianoRect{18,480,1134,175},notationRect{18,78,1134,150};
static float pianoScroll=0.0f;
#if defined(__IPHONEOS__)
static bool touchScrolling=false;
static float touchStartX=0,touchLastX=0;
static bool touchDragged=false;
static SDL_FingerID scrollingFinger=0;
#endif
static float whiteWidth(){
#if defined(__IPHONEOS__)
    return 57.0f;
#else
    return float(pianoRect.w)/36.0f;
#endif
}
#if defined(__IPHONEOS__)
static float pianoMaxScroll(){return max(0.0f,36.0f*whiteWidth()-pianoRect.w);}
#endif
static void setMobileLayout(){
#if defined(__IPHONEOS__)
    pianoRect={12,H-220,W-24,202};
    notationRect={12,110,W-24,145};
    int margin=12,gap=8,cw=max(100,(W-2*margin-5*gap)/6);
    // The first selector stays visible in all modes.
    combos[0].r={margin,52,cw*2+gap,42};
    if(mode()!=2){
        buttons[0].r={margin,265,cw,43};buttons[1].r={margin+cw+gap,265,cw,43};
        buttons[2].r={margin+2*(cw+gap),265,cw*2+gap,43};
        combos[1].r={margin+4*(cw+gap),265,cw,43};
        combos[2].r={margin+5*(cw+gap),265,cw,43};
        buttons[3].r={margin,319,cw*2+gap,43};
        combos[3].r={margin+2*(cw+gap),319,cw*2+gap,43};
        combos[4].r={margin+4*(cw+gap),319,cw,43};
        buttons[4].r={margin+5*(cw+gap),319,cw,43};
        buttons[5].r={margin,374,cw*2+gap,43};
        buttons[6].r={margin+2*(cw+gap),374,cw,43};
        buttons[7].r={margin+3*(cw+gap),374,cw*2+gap,43};
        combos[5].r={margin+5*(cw+gap),374,cw,43};
        buttons[8].r={margin,428,cw*2+gap,43};
    }
#endif
}

static void setNotation(int m,int d,string s){notationMidi=m;notationDegree=d;notationSpell=s;animPhase=0;animAt=SDL_GetTicks();}
static void refreshMap(){int s=target>=0?currentScale:combos[2].selected-1;if(s<0){mapInfo="随机大调：训练前预览 C大调；开始后显示本题调式。";return;}mapInfo=string(scales[s])+"：";for(int i=0;i<7;i++)mapInfo+=to_string(i+1)+"="+spell[s][i]+"  ";}
static void stopDemo(){playing=false;sequence.clear();seqPos=0;Mix_HaltChannel(0);active=-1;}
static void stopMic();static void nextQuestion();
static void startTraining(){stopMic();stopDemo();correct=attempts=0;target=-1;nextQuestion();}
static void nextQuestion(){locked=false;active=hint=-1;int s=combos[2].selected-1;if(s<0)s=uniform_int_distribution<int>(0,4)(rng);currentScale=s;int lows[]={60,48,36},highs[]={71,83,96},idx=combos[1].selected;vector<int> opts;for(int m=lows[idx];m<=highs[idx];m++)if(degree(s,m)&&m!=target)opts.push_back(m);if(opts.empty())return;target=opts[uniform_int_distribution<int>(0,(int)opts.size()-1)(rng)];int d=degree(s,target);setNotation(target,d,spell[s][d-1]);notationVisible=combos[0].selected==0;refreshMap();status=notationVisible?string("🎵 ")+scales[s]+" · 第 "+to_string(d)+" 级音：请听音并点击对应琴键":"🎵 考试模式：请听音并点击对应琴键（答案隐藏）";play(target);}
static void choose(int m){play(m);if(micOn||playing||target<0||locked)return;active=m;attempts++;if(m!=target){status="❌ 错误，请重新选择！可以重听或显示答案。";}else{correct++;locked=true;notationVisible=true;status="✅ 正确！"+noteName(m)+"（"+scales[currentScale]+" 简谱 "+to_string(degree(currentScale,m))+"），即将播放下一题";nextAt=SDL_GetTicks()+1300;}}
static void showHint(){if(target>=0&&!locked&&!playing){hint=target;notationVisible=true;status="💡 黄色琴键是正确答案，请亲自点击。";}}
static void sequenceStep(){if(!playing)return;if(seqPos>=sequence.size()){playing=false;active=-1;status="✅ "+demoName+" 播放结束。";return;}auto [m,b]=sequence[seqPos++];active=m;int d=degree(seqScale,m);setNotation(m,d,d?spell[seqScale][d-1]:names[m%12]);notationVisible=true;status="🎹 "+demoName+"  第 "+to_string(seqPos)+"/"+to_string(sequence.size())+" 音："+noteName(m);play(m);nextAt=SDL_GetTicks()+(Uint32)max(160.,b*beatMs);}
static void beginSequence(vector<pair<int,double>> a,string title,int s,double ms){stopMic();stopDemo();target=-1;locked=true;sequence=move(a);demoName=title;seqScale=s;beatMs=ms;playing=true;sequenceStep();}
static void scaleDemo(){int s=combos[2].selected-1;if(s<0)s=currentScale;int root=pcs[s][0],base=60+root;vector<pair<int,double>> a;for(int i=0;i<7;i++)a.push_back({base+(pcs[s][i]-root+12)%12,1});a.push_back({base+12,1.7});beginSequence(a,string(scales[s])+"音阶示范",s,500);}
static const vector<pair<int,double>> canon={{66,1},{64,1},{62,1},{61,1},{59,1},{57,1},{59,1},{61,1},{62,1},{61,1},{59,1},{57,1},{59,1},{61,1},{62,2}};
static const vector<pair<int,double>> elise={{76,.5},{75,.5},{76,.5},{75,.5},{76,.5},{71,.5},{74,.5},{72,.5},{69,1},{60,.5},{64,.5},{69,.5},{71,1},{64,.5},{68,.5},{71,.5},{72,1}};
static void songDemo(){int i=combos[3].selected,s=combos[4].selected;vector<pair<int,double>> a;if(imported.count(i))a=imported[i];else if(i==0)a=canon;else if(i==1)a=elise;else{SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,"需要 MIDI","此曲目需要导入你有权使用的 MIDI 文件。",win);return;}beginSequence(a,combos[3].value(),s,440);}
static uint32_t be32(const vector<uint8_t>&b,size_t p){return (uint32_t(b[p])<<24)|(uint32_t(b[p+1])<<16)|(uint32_t(b[p+2])<<8)|b[p+3];}
static uint16_t be16(const vector<uint8_t>&b,size_t p){return uint16_t(b[p]<<8|b[p+1]);}
static bool vlq(const vector<uint8_t>&b,size_t &p,size_t end,uint32_t &v){v=0;for(int i=0;i<4;i++){if(p>=end)return false;uint8_t c=b[p++];v=(v<<7)|(c&127);if(!(c&128))return true;}return false;}
static bool parseMidi(const string&path,vector<pair<int,double>>&out,string&err){ifstream f(path,ios::binary);if(!f){err="无法打开文件";return false;}vector<uint8_t>b((istreambuf_iterator<char>(f)),{});if(b.size()<14||string((char*)b.data(),4)!="MThd"){err="不是标准 MIDI 文件";return false;}uint32_t header=be32(b,4);if(header<6||8+header>b.size()){err="MIDI 头损坏";return false;}uint16_t tracks=be16(b,10),division=be16(b,12);if(!division||(division&0x8000)){err="暂不支持 SMPTE 时间格式";return false;}size_t p=8+header;vector<tuple<uint32_t,int,uint32_t>> best;for(int t=0;t<tracks&&p+8<=b.size();t++){if(string((char*)&b[p],4)!="MTrk")break;uint32_t len=be32(b,p+4);p+=8;size_t end=min(b.size(),p+(size_t)len),q=p;uint32_t tick=0;uint8_t running=0;map<int,vector<uint32_t>> starts;vector<tuple<uint32_t,int,uint32_t>> events;while(q<end){uint32_t delta;if(!vlq(b,q,end,delta))break;tick+=delta;if(q>=end)break;uint8_t st=b[q];if(st&128){q++;if(st<0xf0)running=st;}else{if(!running)break;st=running;}if(st==0xff){if(q>=end)break;q++;uint32_t n;if(!vlq(b,q,end,n)||n>end-q)break;q+=n;continue;}if(st==0xf0||st==0xf7){uint32_t n;if(!vlq(b,q,end,n)||n>end-q)break;q+=n;continue;}int typ=st&0xf0;if(typ<0x80||typ>0xe0)break;int n=(typ==0xc0||typ==0xd0)?1:2;if(q+n>end)break;int key=b[q],vel=n==2?b[q+1]:0;q+=n;if(typ==0x90&&vel>0)starts[key].push_back(tick);if((typ==0x80||(typ==0x90&&vel==0))&&starts.count(key)&&!starts[key].empty()){uint32_t begin=starts[key].front();starts[key].erase(starts[key].begin());if(key>=36&&key<=96)events.emplace_back(begin,key,max(1u,tick-begin));}}if(events.size()>best.size())best=move(events);p=end;}if(best.empty()){err="没有 C2-C7 范围内的有效音符";return false;}sort(best.begin(),best.end(),[](auto&a,auto&b){return get<0>(a)<get<0>(b)||(get<0>(a)==get<0>(b)&&get<1>(a)>get<1>(b));});uint32_t last=UINT32_MAX;for(auto&e:best){if(get<0>(e)==last)continue;last=get<0>(e);out.push_back({get<1>(e),clamp(double(get<2>(e))/division,.25,3.)});if(out.size()>=180)break;}return true;}
static void importMidi(){
#ifdef _WIN32
char filename[MAX_PATH]="";OPENFILENAMEA ofn{};ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=GetActiveWindow();ofn.lpstrFilter="MIDI Files\0*.mid;*.midi\0All Files\0*.*\0";ofn.lpstrFile=filename;ofn.nMaxFile=MAX_PATH;ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;if(!GetOpenFileNameA(&ofn))return;vector<pair<int,double>> a;string err;if(parseMidi(filename,a,err)){imported[combos[3].selected]=move(a);status="MIDI 导入成功："+to_string(imported[combos[3].selected].size())+" 个单音";}else SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,"MIDI 导入失败",err.c_str(),win);
#else
SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,"MIDI","此示例的文件选择器仅支持 Windows。",win);
#endif
}
static SDL_AudioDeviceID capture=0;static SDL_AudioSpec captureSpec{};static vector<float> micBuffer;static int lastMic=-1,micStable=0,micEmitted=-1;static Uint32 micCheck=0;
static void stopMic(){if(capture){SDL_CloseAudioDevice(capture);capture=0;}micOn=false;micBuffer.clear();lastMic=-1;micStable=0;micEmitted=-1;}
static void toggleMic(){if(micOn){stopMic();status="麦克风已关闭";return;}stopDemo();target=-1;SDL_AudioSpec want{};want.freq=22050;want.format=AUDIO_F32SYS;want.channels=1;want.samples=2048;capture=SDL_OpenAudioDevice(nullptr,1,&want,&captureSpec,0);if(!capture){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,"麦克风打开失败",SDL_GetError(),win);return;}micOn=true;micBuffer.reserve(8192);SDL_PauseAudioDevice(capture,0);status="🎤 麦克风监听中：请弹奏一个单音。";}
// Harmonic correlation over the last 8192 samples; no external FFT library required.
static void pollMic(){if(!micOn||!capture||SDL_GetTicks()-micCheck<90)return;micCheck=SDL_GetTicks();Uint32 avail=SDL_GetQueuedAudioSize(capture);if(avail>65536){SDL_ClearQueuedAudio(capture);return;}if(avail<2048*sizeof(float))return;vector<float> incoming(avail/sizeof(float));Uint32 got=SDL_DequeueAudio(capture,incoming.data(),avail);incoming.resize(got/sizeof(float));micBuffer.insert(micBuffer.end(),incoming.begin(),incoming.end());if(micBuffer.size()>8192)micBuffer.erase(micBuffer.begin(),micBuffer.end()-8192);if(micBuffer.size()<8192)return;double rms=0;for(float v:micBuffer)rms+=v*v;rms=sqrt(rms/micBuffer.size());if(rms<.008){lastMic=-1;micStable=0;micEmitted=-1;return;} // Goertzel harmonic scoring
int best=36;double bestScore=0;for(int m=36;m<=96;m++){double freq=440*pow(2.,(m-69)/12.),score=0;for(int k=1;k<=3;k++){double f=freq*k;if(f>captureSpec.freq*.48)continue;double omega=2*PI*f/captureSpec.freq,co=2*cos(omega),a=0,b=0;for(size_t i=0;i<micBuffer.size();i+=2){double z=micBuffer[i]*(.5-.5*cos(2*PI*i/8191))+co*a-b;b=a;a=z;}double power=sqrt(max(0.,a*a+b*b-co*a*b));score+=power/(k==1?1.0:k==2?1.82:3.57);}if(score>bestScore){bestScore=score;best=m;}}if(bestScore<.9)return;if(best==lastMic)micStable++;else{lastMic=best;micStable=1;}if(micStable>=3&&best!=micEmitted){micEmitted=best;active=hint=best;int s=combos[5].selected,d=degree(s,best);setNotation(best,d,d?spell[s][d-1]:names[best%12]);notationVisible=true;status="🎤 识别到 "+noteName(best)+" | "+scales[s]+"："+(d?"简谱 "+to_string(d):"调外音");}}
static void initUI(){buttons.clear();combos.clear();combo({18,259,180,35},{"学习模式：显示音阶","考试模式：隐藏答案","弹奏模式"},[]{if(mode()==2){stopMic();stopDemo();target=-1;locked=false;active=hint=-1;performanceScale=max(0,combos[2].selected-1);int si=combos[3].selected;scoreNotes=imported.count(si)?imported[si]:(si==1?elise:canon);}notationVisible=mode()==0;refreshMap();setMobileLayout();});button({204,259,112,35},"▶ 开始训练",startTraining);button({322,259,83,35},"🔊 重听",[]{if(target>=0&&!playing)play(target);});button({411,259,152,35},"💡 显示正确琴键",showHint);combo({569,259,178,35},{"初级 C4-B4","进阶 C3-B5","挑战 61键 C2-C7"});combo({753,259,196,35},{"随机五种大调","C大调","D大调","E大调","F大调","G大调"},refreshMap);button({18,306,193,35},"▶ 播放当前大调音阶",scaleDemo);combo({217,306,236,35},{"卡侬（古典旋律节选）","致爱丽丝（主题节选）","天空之城（导入 MIDI）","梦中的婚礼（导入 MIDI）","Kiss the Rain（导入 MIDI）"});combo({459,306,115,35},{"C大调","D大调","E大调","F大调","G大调"});button({580,306,139,35},"♫ 播放示范曲",songDemo);button({725,306,161,35},"导入示范曲 MIDI",importMidi);button({892,306,124,35},"■ 停止示范",[]{stopDemo();status="示范播放已停止";});button({18,353,203,35},"🎤 开启/关闭麦克风",toggleMic);combo({360,353,145,35},{"C大调","D大调","E大调","F大调","G大调"});button({18,402,213,35},"🎹 显示/隐藏音阶位置",[]{if(mode()==0){mapVisible=!mapVisible;refreshMap();}});refreshMap();}
static void drawPiano(){
    fill(pianoRect,{255,255,255});
    SDL_RenderSetClipRect(ren,&pianoRect);
    vector<int> whites;
    for(int m=36;m<=96;m++)if(!black(m))whites.push_back(m);
    float ww=whiteWidth();
    int scale=mode()==2?performanceScale:(target>=0?currentScale:max(0,combos[2].selected-1));
    for(size_t i=0;i<whites.size();i++){
        int m=whites[i],x=pianoRect.x+int(i*ww-pianoScroll);
        SDL_Rect r{x,pianoRect.y,int(ceil(ww))+1,pianoRect.h};
        if(x+r.w<pianoRect.x||x>pianoRect.x+pianoRect.w)continue;
        fill(r,hint==m?yellow:active==m?Color{134,239,172}:Color{255,255,255});border(r,{53,64,82});
        if(m%12==0)text(noteName(m),r.x+4,r.y+r.h-22,muted,small);
        if((mode()==2||(mode()==0&&mapVisible))&&scale>=0){int d=degree(scale,m);if(d)numberAt(d,r,r.y+r.h-59,{7,89,133});}
    }
    for(int m=36;m<=96;m++)if(black(m)){
        int prev=int(find(whites.begin(),whites.end(),m-1)-whites.begin());
        if(prev>=int(whites.size()))continue;
        SDL_Rect r{pianoRect.x+int((prev+1)*ww-ww*.32f-pianoScroll),pianoRect.y,int(ww*.64f),int(pianoRect.h*.61f)};
        if(r.x+r.w<pianoRect.x||r.x>pianoRect.x+pianoRect.w)continue;
        fill(r,hint==m?yellow:active==m?green:Color{30,41,59});border(r,{15,23,42});
        if((mode()==2||(mode()==0&&mapVisible))&&scale>=0){int d=degree(scale,m);if(d)numberAt(d,r,r.y+r.h-28,{254,240,138});}
    }
    SDL_RenderSetClipRect(ren,nullptr);
#if defined(__IPHONEOS__)
    if(pianoMaxScroll()>0){
        SDL_Rect track{pianoRect.x,pianoRect.y+pianoRect.h-5,pianoRect.w,4};fill(track,{200,210,223});
        int thumbW=max(28,int(pianoRect.w*pianoRect.w/(36*ww)));
        int thumbX=pianoRect.x+int((pianoRect.w-thumbW)*pianoScroll/pianoMaxScroll());
        fill({thumbX,track.y,thumbW,4},blue);
    }
#endif
}
static int keyAt(int x,int y){
    if(!hit(pianoRect,x,y))return -1;
    vector<int> whites;for(int m=36;m<=96;m++)if(!black(m))whites.push_back(m);
    float ww=whiteWidth();float xx=x-pianoRect.x+pianoScroll;
    for(int m=36;m<=96;m++)if(black(m)){
        int prev=int(find(whites.begin(),whites.end(),m-1)-whites.begin());
        if(prev>=int(whites.size()))continue;
        float a=(prev+1)*ww-ww*.32f;
        if(xx>=a&&xx<a+ww*.64f&&y<pianoRect.y+pianoRect.h*.61f)return m;
    }
    int i=clamp(int(xx/ww),0,int(whites.size())-1);return whites[i];
}
static void drawNotation(){
    fill(notationRect,{255,255,255});text("五线谱",notationRect.x+12,notationRect.y+7,muted,small);
    if(!notationVisible||notationMidi<0){text("播放后显示五线谱与简谱",W/2,notationRect.y+66,muted,font,true);return;}
    int bottom=notationRect.y+111,gap=15,x=notationRect.x+int(notationRect.w*.36);
    for(int i=0;i<5;i++){color({122,138,157});SDL_RenderDrawLine(ren,notationRect.x+54,bottom-i*gap,notationRect.x+int(notationRect.w*.65),bottom-i*gap);}
    bool bass=notationMidi<60;
    // Larger and slightly heavier clef, aligned to the staff.
    int clefX=notationRect.x+70;
    int clefY=bass?bottom-3*gap:bottom-gap;
    int clefHeight=bass?105:150;
    glyph(bass?0xE062:0xE050,clefX,clefY,clefHeight,ink);
    glyph(bass?0xE062:0xE050,clefX+1,clefY,clefHeight,ink);
    string letters="CDEFGAB";int idx=int(letters.find(notationSpell.substr(0,1)));if(idx<0||idx>6)idx=0;
    int octave=notationMidi/12-1,ref=(bass?2:4)*7+(bass?4:2),steps=octave*7+idx-ref;
    int y=bottom-int(steps*7.5)+int(11*(1.-min(animPhase/25.,1.)));
    for(int st=-2;st>=steps;st-=2){int yy=bottom-int(st*7.5);color(muted);SDL_RenderDrawLine(ren,x-24,yy,x+26,yy);}
    for(int st=10;st<=steps;st+=2){int yy=bottom-int(st*7.5);color(muted);SDL_RenderDrawLine(ren,x-24,yy,x+26,yy);}
    ellipse(x,y,12,7,blue);color(blue);SDL_RenderDrawLine(ren,x+10,y,x+10,y-38);
    if(notationSpell.find("♯")!=string::npos){glyph(0xE262,x-38,y,31,{217,119,6});}
    else if(notationSpell.find("♭")!=string::npos){glyph(0xE260,x-38,y,31,{217,119,6});}
    text("简谱（当前大调）",notationRect.x+int(notationRect.w*.68),notationRect.y+8,muted,small);
    int nx=notationRect.x+int(notationRect.w*.79);
    text(notationDegree?to_string(notationDegree):"♯/♭",nx,notationRect.y+49,blue,big,true);
    int s=micOn?combos[5].selected:(playing?seqScale:currentScale);
    drawDots(notationMidi,s,nx,notationRect.y+42,notationRect.y+101);
    text(notationSpell+to_string(octave),notationRect.x+int(notationRect.w*.75),notationRect.y+113,muted,small);
}
static void drawScore(){
    fill({18,110,max(200,W-36),max(180,pianoRect.y-118)},{255,255,255});
    text("弹奏模式  |  当前调式："+string(scales[performanceScale])+"  |  1-7 中音 / QWERTYU 低音 / ASDFGHJ 高音",32,88,ink,small);
    text("曲谱：卡侬（内置旋律节选）  |  鼠标点击琴键或使用键盘弹奏",32,116,muted,small);
    const auto& notes=scoreNotes.empty()?canon:scoreNotes;
    int columns=max(5,(W-110)/52),staffY=165,rowHeight=130;
    for(size_t i=0;i<notes.size();i++){
        int row=int(i)/columns,col=int(i)%columns,x=83+col*52,bottom=staffY+row*rowHeight+62;
        if(col==0){for(int j=0;j<5;j++){color({122,138,157});SDL_RenderDrawLine(ren,52,bottom-j*12,min(W-38,52+columns*52),bottom-j*12);}glyph(0xE050,67,bottom-12,61,ink);}
        int midi=notes[i].first,d=degree(performanceScale,midi);
        int letter=string("CDEFGAB").find(string(names[midi%12]).substr(0,1));
        if(letter<0||letter>6)letter=0;
        int steps=(midi/12-1)*7+letter-(4*7+2),y=bottom-steps*6;
        if(y>bottom+16||y<bottom-64)continue;
        ellipse(x,y,7,4,blue);color(blue);SDL_RenderDrawLine(ren,x+6,y,x+6,y-24);
        text(d?to_string(d):"♯",x,bottom+18,blue,small,true);
        drawDots(midi,performanceScale,x,bottom+14,bottom+43);
    }
}
static void drawUI(){
    fill({0,0,W,H},bg);
    text("钢琴听音辨键训练 V5.1 · SDL2",W/2,10,ink,big,true);
    if(mode()==2){
        #if !defined(__IPHONEOS__)
        combos[0].r.y=40;
#endif
        // Only the mode selector is shown in the upper controls area.
        drawScore();
        Combo &c=combos[0];fill(c.r,{255,255,255});border(c.r,{170,182,198});text(c.value(),c.r.x+6,c.r.y+8,ink,small);
        #if !defined(__IPHONEOS__)
        text("弹奏调式："+string(scales[performanceScale])+"  （切回学习模式可选择调式）",220,267,muted,small);
#endif
    }else{
        #if !defined(__IPHONEOS__)
        combos[0].r.y=259;
#endif
        #if defined(__IPHONEOS__)
        text(status,W/2,18,ink,small,true);
#else
        text(status,W/2,47,ink,font,true);
#endif
        #if defined(__IPHONEOS__)
        text("答对 "+to_string(correct)+" 题 · 尝试 "+to_string(attempts)+" 次",W-160,76,muted,small,true);
#else
        text("答对 "+to_string(correct)+" 题 · 尝试 "+to_string(attempts)+" 次",W/2,229,muted,font,true);
#endif
        drawNotation();
        for(auto &b:buttons){if(b.r.y==402)b.label=mapVisible?"隐藏音阶位置":"显示音阶位置";
            bool disable=(b.label.find("重听")!=string::npos||b.label.find("正确琴键")!=string::npos)&&(target<0||playing||micOn);
            fill(b.r,disable?Color{148,163,184}:blue);text(b.label,b.r.x+b.r.w/2,b.r.y+8,{255,255,255},small,true);
        }
        for(auto &c:combos){fill(c.r,{255,255,255});border(c.r,{170,182,198});text(c.value(),c.r.x+6,c.r.y+8,ink,small);text("▾",c.r.x+c.r.w-17,c.r.y+7,muted,small);}
        #if !defined(__IPHONEOS__)
        text("识音简谱调式：",235,361,ink,small);text(mapInfo,242,409,muted,small);
#endif
        #if !defined(__IPHONEOS__)
        text("提示：黄色琴键是答案提示；绿色是你点击的琴键。",18,449,muted,small);
#endif
    }
    drawPiano();
    for(size_t ci=0;ci<combos.size();ci++){auto &c=combos[ci];if(!c.opened||(mode()==2&&ci!=0))continue;
        for(size_t i=0;i<c.items.size();i++){SDL_Rect r{c.r.x,c.r.y+c.r.h+int(i)*30,c.r.w,30};fill(r,i==size_t(c.selected)?Color{219,234,254}:Color{255,255,255});border(r,{170,182,198});text(c.items[i],r.x+6,r.y+6,ink,small);}
    }
    SDL_RenderPresent(ren);
}
static bool exists(const string& path){ifstream f(path,ios::binary);return f.good();}
static string resourceFont(const string& filename){
    vector<string> paths;
    char* base=SDL_GetBasePath();
    if(base){string root(base);SDL_free(base);paths.push_back(root+filename);paths.push_back(root+"Resources/"+filename);paths.push_back(root+"fonts/"+filename);}
#if defined(_WIN32)
    paths.push_back("D:/gangqin/fonts/"+filename);
    paths.push_back("C:/Windows/Fonts/"+filename);
#endif
    paths.push_back("fonts/"+filename);
    for(const auto& path:paths)if(exists(path))return path;
    return "";
}
static string findFont(){string p=resourceFont("sun.ttf");if(!p.empty())return p;
#if defined(_WIN32)
    p=resourceFont("msyh.ttc");if(!p.empty())return p;
#endif
    return "";
}
static void pointerDown(int x,int y){
    bool consumed=false;
    for(auto &c:combos)if(c.opened){
        int idx=(y-c.r.y-c.r.h)/30;
        if(x>=c.r.x&&x<c.r.x+c.r.w&&y>=c.r.y+c.r.h&&idx>=0&&idx<(int)c.items.size()){
            c.selected=idx;if(c.changed)c.changed();consumed=true;
        }
        c.opened=false;
    }
    if(consumed)return;
    for(size_t ci=0;ci<combos.size();ci++){
        auto &c=combos[ci];if(mode()==2&&ci!=0)continue;
        if(hit(c.r,x,y)){c.opened=!c.opened;return;}
    }
    for(auto &b:buttons)if(mode()!=2&&hit(b.r,x,y)){if(b.action)b.action();return;}
    int m=keyAt(x,y);if(m>=0){active=m;choose(m);}
}
int main(int argc,char**argv){
#if defined(SDL_MAIN_HANDLED)
    SDL_SetMainReady();
#endif
if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_TIMER)<0){fprintf(stderr,"SDL_Init: %s\n",SDL_GetError());return 1;}if(TTF_Init()<0){fprintf(stderr,"TTF_Init: %s\n",TTF_GetError());return 1;}win=SDL_CreateWindow("钢琴听音辨键训练 V5.1 - SDL2",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,SDL_WINDOW_SHOWN|SDL_WINDOW_RESIZABLE
#if defined(__IPHONEOS__)
    |SDL_WINDOW_ALLOW_HIGHDPI|SDL_WINDOW_FULLSCREEN_DESKTOP
#endif
    );ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);if(!ren)ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if(!win||!ren)return 1;
#if defined(__IPHONEOS__)
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");
#endif
    #if defined(__IPHONEOS__)
    // Fill landscape display while keeping logical height; wider screens show more controls.
    int rw=0,rh=0;SDL_GetRendererOutputSize(ren,&rw,&rh);
    W=max(1170,int(675.0*rw/max(1,rh)));H=675;
    SDL_RenderSetLogicalSize(ren,W,H);
#else
    SDL_RenderSetLogicalSize(ren,1170,675);
#endif
    string path=findFont();font=TTF_OpenFont(path.c_str(),18);small=TTF_OpenFont(path.c_str(),14);big=TTF_OpenFont(path.c_str(),29);
string musicPath=resourceFont("Bravura.otf");
musicFont=TTF_OpenFont(musicPath.c_str(),64);
if(!musicFont){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"音乐字体","无法加载 Bravura.otf",win);return 2;}
if(!font||!small||!big){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"缺少字体","无法加载字体 D:\\gangqin\\fonts\\sun.ttf，请检查文件",win);return 2;}if(Mix_OpenAudio(audioRate,AUDIO_S16SYS,1,1024)<0){SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"音频初始化失败",Mix_GetError(),win);return 3;}initUI();setMobileLayout();scoreNotes=canon;bool running=true;while(running){SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)running=false;if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED){
#if !defined(__IPHONEOS__)
    W=e.window.data1;H=e.window.data2;
    SDL_RenderSetLogicalSize(ren,W,H);
    pianoRect={18,H-195,max(200,W-36),175};notationRect.w=max(200,W-36);
#endif
}if(e.type==SDL_KEYDOWN && !e.key.repeat){
    int scale=mode()==2?performanceScale:(target>=0?currentScale:max(0,combos[2].selected-1));
    int m=keyToMidi(e.key.keysym.sym,scale);
    if(m>=36&&m<=96){active=m;choose(m);}
}
if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){
#if !defined(__IPHONEOS__)
    pointerDown(e.button.x,e.button.y);
#endif
}
#if defined(__IPHONEOS__)
if(e.type==SDL_FINGERDOWN||e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP){
    int outputW=0,outputH=0;SDL_GetRendererOutputSize(ren,&outputW,&outputH);
    float sx=outputW>0?float(outputW)/W:1.0f,sy=outputH>0?float(outputH)/H:1.0f;
    float factor=min(sx,sy);
    float ox=(outputW-W*factor)*0.5f,oy=(outputH-H*factor)*0.5f;
    float x=(e.tfinger.x*outputW-ox)/factor,y=(e.tfinger.y*outputH-oy)/factor;
    if(e.type==SDL_FINGERDOWN){
        touchScrolling=hit(pianoRect,int(x),int(y));
        touchStartX=touchLastX=x;touchDragged=false;
        scrollingFinger=e.tfinger.fingerId;
    }else if(e.tfinger.fingerId==scrollingFinger&&e.type==SDL_FINGERMOTION){
        if(touchScrolling&&fabs(x-touchStartX)>12)touchDragged=true;
        if(touchScrolling&&touchDragged)pianoScroll=clamp(pianoScroll+touchLastX-x,0.0f,pianoMaxScroll());
        touchLastX=x;
    }else if(e.tfinger.fingerId==scrollingFinger&&e.type==SDL_FINGERUP){
        if(!touchDragged)pointerDown(int(x),int(y));
        touchScrolling=false;
    }
}
#endif
}Uint32 now=SDL_GetTicks();if(nextAt&&now>=nextAt){nextAt=0;if(playing)sequenceStep();else if(locked&&target>=0)nextQuestion();}if(animPhase<25&&now-animAt>=35){animPhase++;animAt=now;}pollMic();drawUI();SDL_Delay(12);}stopMic();Mix_HaltChannel(-1);for(auto &c:chunks)if(c)Mix_FreeChunk(c);Mix_CloseAudio();TTF_CloseFont(font);TTF_CloseFont(small);TTF_CloseFont(big);TTF_CloseFont(musicFont);SDL_DestroyRenderer(ren);SDL_DestroyWindow(win);TTF_Quit();SDL_Quit();return 0;}
