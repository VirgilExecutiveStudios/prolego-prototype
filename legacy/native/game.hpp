// Native Windows game front door. Reuses the same workspace and paper engines.
namespace game {
#ifdef _WIN32
struct State {int action=0, scene=0, choice=-1, frame=0;};
int score(int choice){return choice==0?50:choice==1?-50:25;}
void paint(HDC d,const State& s){
 using oracle::fill;using oracle::text;
 const auto cyan=RGB(102,255,221),pink=RGB(255,104,176),gold=RGB(255,213,124),white=RGB(226,235,251),red=RGB(255,108,129);
 fill(d,0,0,800,540,RGB(14,18,43));
 for(int i=0;i<37;++i)fill(d,(i*137+41)%800,(i*53+7)%220,(i+s.frame)%7==0?4:2,2,i%3?RGB(78,87,142):cyan);
 for(int i=0;i<10;++i)fill(d,0,343+i*17,800,1,RGB(36,47,87));
 const char* pixels[]={"...######...","..########..",".##++++++##.",".##......##.",".##.x..x.##.",".##......##.","..###..###..",".##++##++##.","###++++++###"};
 for(int y=0;y<9;++y)for(int x=0;x<12;++x){const auto c=pixels[y][x];if(c!='.')fill(d,631+8*x,30+8*y,8,8,c=='#'?pink:c=='+'?RGB(98,63,164):s.frame<3?gold:cyan);}
 SetBkMode(d,TRANSPARENT);auto large=CreateFontW(56,0,0,0,FW_BLACK,0,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,FIXED_PITCH,L"Consolas");auto saved=SelectObject(d,large);
 text(d,43,25,L"PROL\u00c9GO",cyan); SIZE title{};GetTextExtentPoint32W(d,L"PROL\u00c9GO",7,&title);text(d,43+title.cx,25,L".",pink);
 auto font=CreateFontW(20,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,FIXED_PITCH,L"Consolas");SelectObject(d,font);
 text(d,46,99,L"VIRGIL",white);text(d,112,99,L".",pink);text(d,144,99,L"/ PAPER MONEY EDITION",gold);
 auto row=[&](int i,const wchar_t* label){const int y=164+51*i;fill(d,45,y,710,40,RGB(33,42,78));fill(d,45,y,5,40,i%2?pink:cyan);text(d,64,y+9,label,white);};
 if(!s.scene){row(0,L"1   START / SETUP       Choose or create a profile");row(1,L"2   ORACLE              Historical chart and rates");row(2,L"3   CASH MISSION        Pay the bill on time");row(3,L"4   INVESTOR ATLAS      Explore all investor tracks");row(4,L"5   CASH FLOW LAB       Configure paper scenarios");row(5,L"6   QUIT");}
 else if(s.choice<0){text(d,45,133,L"MISSION: You have $250 cash. A $300 bill is due on day 30.",gold);row(0,L"1   Receive a $100 public fund payout by day 17");row(1,L"2   Receive that same payout on day 35 instead");row(2,L"3   Request $300; receive $75 after proration by day 25");row(5,L"6   RETURN TO TITLE");}
 else{const int balance=score(s.choice);text(d,45,164,balance>=0?L"GOAL MET: Bill paid on time":L"GOAL MISSED: $50 short on day 30",balance>=0?cyan:red);text(d,45,208,balance==50?L"$350 settled cash; $50 left after paying.":balance==25?L"$325 settled cash; $25 left after paying.":L"$250 settled cash; $100 still pending at the deadline.",white);text(d,45,252,L"Lesson: settlement date matters as much as payout size.",gold);row(4,L"5   REPLAY MISSION");row(5,L"6   RETURN TO TITLE");}
 text(d,45,495,L"CLICK OR PRESS NUMBER  /  ESC BACK  /  NO REAL TRADES",gold);
 SelectObject(d,saved);DeleteObject(font);DeleteObject(large);
}
void select(HWND h,State& s,int n){
 if(s.scene){if(n==5){s.scene=0;s.choice=-1;}else if(n==4&&s.choice>=0)s.choice=-1;else if(n>=0&&n<=2&&s.choice<0)s.choice=n;}
 else if(n==2){s.scene=1;s.choice=-1;}else if(n>=0&&n<=5){s.action=n==5?0:n+1;DestroyWindow(h);return;}
 InvalidateRect(h,nullptr,FALSE);
}
LRESULT CALLBACK message(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(msg==WM_NCCREATE){auto p=reinterpret_cast<CREATESTRUCTW*>(l);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(p->lpCreateParams));}
 auto s=reinterpret_cast<State*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(!s)return DefWindowProcW(h,msg,w,l);
 switch(msg){
 case WM_PAINT:{PAINTSTRUCT p;auto d=BeginPaint(h,&p);auto m=CreateCompatibleDC(d);auto b=CreateCompatibleBitmap(d,800,540);if(m&&b){auto old=SelectObject(m,b);paint(m,*s);BitBlt(d,0,0,800,540,m,0,0,SRCCOPY);SelectObject(m,old);}else paint(d,*s);if(b)DeleteObject(b);if(m)DeleteDC(m);EndPaint(h,&p);return 0;}
 case WM_TIMER:s->frame=(s->frame+1)%32;InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_ERASEBKGND:return 1;
 case WM_LBUTTONDOWN:{int x=LOWORD(l),y=HIWORD(l)-164;if(x>=45&&x<755&&y>=0&&y%51<40)select(h,*s,y/51);return 0;}
 case WM_KEYDOWN:if(w==VK_ESCAPE){select(h,*s,5);return 0;}if(w>='1'&&w<='6'){select(h,*s,static_cast<int>(w-'1'));return 0;}break;
 case WM_DESTROY:KillTimer(h,1);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
bool interactive(){DWORD mode=0;return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&mode)!=0;}
int title(){State s;auto instance=GetModuleHandleW(nullptr);WNDCLASSW c{};c.hInstance=instance;c.lpfnWndProc=message;c.lpszClassName=L"ProlegoGame";c.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));if(!RegisterClassW(&c)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)fail("Could not register game window");
 constexpr DWORD flags=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT r{0,0,800,540};AdjustWindowRect(&r,flags,FALSE);
 auto h=CreateWindowExW(0,c.lpszClassName,L"PROL\u00c9GO. / Title Screen",flags,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,&s);if(!h)fail("Could not open game window");SetTimer(h,1,180,nullptr);ShowWindow(h,SW_SHOW);MSG m;int ok;while((ok=GetMessageW(&m,nullptr,0,0))>0){TranslateMessage(&m);DispatchMessageW(&m);}if(ok<0)fail("Game window stopped unexpectedly");return s.action;
}
void run(const fs::path& data){while(true){switch(title()){case 1:workspace::run(data);return;case 2:oracle::run(data);break;case 4:investor::menu();break;case 5:cashflow::run();break;default:return;}}}
#else
bool interactive(){return false;}
void run(const fs::path& data){workspace::run(data);}
#endif
}
