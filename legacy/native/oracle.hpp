// Native retro dashboard, using only Windows APIs already on the machine.
namespace oracle {
#ifdef _WIN32
struct Screen {
 std::vector<Row> rows; std::vector<Marks> marks;
 N start=2500, weight=60; int at=0, tick=0, fund=1, preset=1;
 int tab=0; market::Curve curve; S message; std::future<market::Curve> job;
 bool playing=true, motion=true, cash=false;
 void recalc(){marks=simulate(rows,start,weight/100);}
};
void text(HDC d,int x,int y,const std::wstring& s,COLORREF c){SetTextColor(d,c);TextOutW(d,x,y,s.c_str(),static_cast<int>(s.size()));}
std::wstring wide(const S& s){return {s.begin(),s.end()};}
void fill(HDC d,int x,int y,int w,int h,COLORREF c){RECT r{x,y,x+w,y+h};auto b=CreateSolidBrush(c);FillRect(d,&r,b);DeleteObject(b);}
void draw(HDC d,const Screen& s){
 const auto ink=RGB(219,234,255), cyan=RGB(90,236,247), pink=RGB(255,113,184), green=RGB(111,247,164), red=RGB(255,112,130), amber=RGB(255,205,118);
 fill(d,0,0,880,580,RGB(13,17,34)); SetBkMode(d,TRANSPARENT);
 auto font=CreateFontW(21,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,0,FIXED_PITCH,L"Consolas");auto old=SelectObject(d,font);
 const char* art[]={"....####....","..##++++##..",".##++++++##.",".##......##.",".##.*..*.##.","..##....##..","..###..###..",".##++##++##.","###++++++###","############"};
 for(int y=0;y<10;++y)for(int x=0;x<12;++x){const char p=art[y][x];if(p!='.')fill(d,26+x*6,18+y*6,6,6,p=='#'?pink:p=='+'?RGB(90,60,174):s.tick%29<3?RGB(90,60,174):cyan);}
 text(d,115,20,L"PROL\u00c9GO",cyan);text(d,184,20,L".",pink);text(d,220,20,L"/ ORACLE DASHBOARD",amber);
 text(d,115,48,L"VIRGIL",ink);text(d,184,48,L".",pink);text(d,220,48,L"PAPER ONLY  /  NO FORECASTS OR LIVE QUOTES",ink);
 auto button=[&](int x,int y,int w,const wchar_t* label,bool active){fill(d,x,y,w,33,active?RGB(65,49,111):RGB(33,43,70));text(d,x+8,y+6,label,active?pink:ink);};
 button(24,93,170,L"ETF REPLAY",!s.cash);button(204,93,170,L"CASH FLOW",s.cash);button(384,93,170,L"RATES",s.tab==2);button(684,93,172,s.motion?L"MOTION ON":L"MOTION OFF",false);
 fill(d,24,143,832,354,RGB(20,29,50));
 if(s.tab==2){
  text(d,44,158,L"U.S. TREASURY / PAR YIELDS (%)",cyan);
  text(d,44,187,wide(s.curve.date.empty()?"NO OBSERVATION":market::age(s.curve)+" | "+s.curve.date),amber);
  for(size_t i=0;i<market::labels.size()&&!s.curve.date.empty();++i){int x=48+static_cast<int>(i/7)*375,y=227+static_cast<int>(i%7)*34;text(d,x,y,wide(S(market::labels[i])+"  "+fmt(s.curve.yields[i])+"%"),ink);}
  button(24,516,145,L"REFRESH",false);text(d,185,523,wide(s.message),ink);
 }else if(!s.cash){
  button(24,516,115,s.playing?L"PAUSE":L"PLAY",false);button(149,516,105,L"RESET",false);
  button(274,516,105,L"20/80",s.weight==20);button(389,516,105,L"60/40",s.weight==60);button(504,516,105,L"80/20",s.weight==80);
  text(d,632,523,L"Click chart to scrub",ink);
  const N v=s.marks[s.at].mix, pnl=v-s.start;
  text(d,42,158,wide(s.rows[s.at].date+"  |  VALUE $"+fmt(v)+"  |  P/L $"+fmt(pnl)),pnl<0?red:pnl>0?green:ink);
  text(d,42,188,wide("VTI "+fmt(s.weight,0)+"% / BND "+fmt(100-s.weight,0)+"%  |  Worst drawdown "+fmt(s.marks[s.at].worst)+"%"),ink);
  N low=s.start,high=s.start;for(auto q:s.marks){low=std::min(low,q.mix);high=std::max(high,q.mix);}high=std::max(high,low+1);
  for(int i=0;i<5;++i)fill(d,55,228+i*55,770,1,RGB(47,61,85));
  auto xy=[&](int i){return POINT{55+static_cast<LONG>(770*i/(s.marks.size()-1)),448-static_cast<LONG>(220*(s.marks[i].mix-low)/(high-low))};};
  for(int i=1;i<=s.at;++i){const auto a=xy(i-1),b=xy(i);auto pen=CreatePen(PS_SOLID,3,s.marks[i].mix>=s.marks[i-1].mix?green:red);auto prev=SelectObject(d,pen);MoveToEx(d,a.x,a.y,nullptr);LineTo(d,b.x,b.y);SelectObject(d,prev);DeleteObject(pen);}
  const auto p=xy(s.at);fill(d,p.x-4,p.y-4,9,9,cyan);
  fill(d,55,470,770,4,RGB(65,72,115));fill(d,p.x-4,464,9,16,pink);
 }else{
  button(24,516,100,L"PUBLIC",s.fund==1);button(134,516,115,L"INTERVAL",s.fund==2);button(259,516,105,L"PRIVATE",s.fund==3);
  button(385,516,136,L"FAVORABLE",s.preset==1);button(531,516,135,L"STRESSED",s.preset==2);button(676,516,115,L"SEVERE",s.preset==3);
  const auto c=cashflow::example(s.fund,s.preset);const auto r=cashflow::calculate(c);
  const bool met=r.billPaid+.005L>=c.bill && r.after+.005L>=c.reserve && r.unpaid<.005L && r.available+.005L>=r.fee;
  text(d,44,158,met?L"GOAL MET":L"GOAL MISSED",met?green:red);
  text(d,44,187,wide("Bill gap $"+fmt(c.bill-r.billPaid)+"  |  Cash after bill $"+fmt(r.after)),ink);
  const N amounts[]={r.available,r.pending,r.marked,r.uncalled,r.unpaid};const wchar_t* names[]={L"Settled cash",L"Pending",L"Marked value",L"Uncalled",L"Overdue call"};
  const COLORREF colors[]={green,amber,cyan,amber,red};N scale=1;for(auto n:amounts)scale=std::max(scale,n);
  for(int i=0;i<5;++i){const int y=229+48*i;text(d,44,y,names[i],ink);fill(d,220,y+2,420,20,RGB(35,46,72));fill(d,220,y+2,static_cast<int>(420*amounts[i]/scale),20,colors[i]);text(d,660,y,wide("$"+fmt(amounts[i])),colors[i]);}
 }
 SelectObject(d,old);DeleteObject(font);
}
LRESULT CALLBACK procedure(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_NCCREATE){auto c=reinterpret_cast<CREATESTRUCTW*>(l);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(c->lpCreateParams));}
 auto* s=reinterpret_cast<Screen*>(GetWindowLongPtrW(h,GWLP_USERDATA));
 if(!s)return DefWindowProcW(h,msg,w,l);
 switch(msg){
  case WM_PAINT:{PAINTSTRUCT p;auto d=BeginPaint(h,&p);auto buffer=CreateCompatibleDC(d);auto image=CreateCompatibleBitmap(d,880,580);if(buffer&&image){auto old=SelectObject(buffer,image);draw(buffer,*s);BitBlt(d,0,0,880,580,buffer,0,0,SRCCOPY);SelectObject(buffer,old);}else draw(d,*s);if(image)DeleteObject(image);if(buffer)DeleteDC(buffer);EndPaint(h,&p);return 0;}
  case WM_TIMER: if(s->job.valid()&&s->job.wait_for(std::chrono::seconds(0))==std::future_status::ready){try{s->curve=s->job.get();s->message="Updated from Treasury HTTPS";}catch(...){s->message="Offline / last observation retained";}InvalidateRect(h,nullptr,FALSE);} if(s->motion){s->tick=(s->tick+1)%1740;}if(!s->cash&&s->playing&&++s->at>=static_cast<int>(s->rows.size())-1){s->at=static_cast<int>(s->rows.size())-1;s->playing=false;}if(s->motion||(!s->cash))InvalidateRect(h,nullptr,FALSE);return 0;
  case WM_LBUTTONDOWN:{const int x=LOWORD(l),y=HIWORD(l);
   if(y>=93&&y<126){if(x>=24&&x<194){s->cash=false;s->tab=0;}else if(x>=204&&x<374){s->cash=true;s->tab=1;}else if(x>=384&&x<554){s->tab=2;s->playing=false;}else if(x>=684&&x<856){s->motion=!s->motion;if(!s->motion){s->tick=4;s->playing=false;}}}
   if(s->tab==2){if(y>=516&&y<549&&x>=24&&x<169&&!s->job.valid()){s->message="Refreshing...";s->job=std::async(std::launch::async, market::refresh);}InvalidateRect(h,nullptr,FALSE);return 0;}
   if(y>=516&&y<549&&s->cash){if(x>=24&&x<124)s->fund=1;else if(x>=134&&x<249)s->fund=2;else if(x>=259&&x<364)s->fund=3;else if(x>=385&&x<521)s->preset=1;else if(x>=531&&x<666)s->preset=2;else if(x>=676&&x<791)s->preset=3;}
   else if(y>=516&&y<549){if(x>=24&&x<139){if(!s->playing&&s->at==static_cast<int>(s->rows.size())-1)s->at=0;s->playing=!s->playing;}else if(x>=149&&x<254){s->at=0;s->playing=false;}else {N v=x>=274&&x<379?20:x>=389&&x<494?60:x>=504&&x<609?80:0;if(v){s->weight=v;s->recalc();}}}
   else if(!s->cash&&x>=55&&x<=825&&y>=218&&y<=483){s->at=static_cast<int>(std::round((x-55)*(s->rows.size()-1)/770.0));s->playing=false;}
   InvalidateRect(h,nullptr,FALSE);return 0;}
  case WM_KEYDOWN:if(w==VK_ESCAPE){DestroyWindow(h);return 0;}break;
  case WM_DESTROY:KillTimer(h,1);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
void run(const fs::path& data,N initial=2500,N weight=60){
 Screen s;try{s.curve=market::offline();}catch(...){}s.rows=read_prices(data);s.start=initial;s.weight=weight;s.recalc();
 const auto instance=GetModuleHandleW(nullptr);WNDCLASSW c{};c.hInstance=instance;c.lpfnWndProc=procedure;c.lpszClassName=L"ProlegoOracle";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
 if(!RegisterClassW(&c)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)fail("Could not register Oracle window.");
 constexpr DWORD flags=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT r{0,0,880,580};AdjustWindowRect(&r,flags,FALSE);
 auto h=CreateWindowExW(0,c.lpszClassName,L"PROL\u00c9GO. / Oracle Dashboard",flags,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,&s);
 if(!h)fail("Could not open Oracle window.");if(!SetTimer(h,1,240,nullptr)){DestroyWindow(h);fail("Could not start dashboard timer.");}
 ShowWindow(h,SW_SHOW);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
}
#else
void run(const fs::path&,N=2500,N=60){fail("Oracle graphical dashboard is Windows-only. Use replay, windows, or cashflow here.");}
#endif
}
