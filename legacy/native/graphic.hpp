// Windows graphical front door. Shared C++ engines and on-disk formats are unchanged.
namespace graphic {
#ifdef _WIN32
#include "compliance.hpp"
using W=std::wstring;
const COLORREF white=RGB(255,255,255),pink=RGB(255,105,180),green=RGB(114,245,143),red=RGB(255,92,102),yellow=RGB(255,221,97),black=RGB(0,0,0);
W w(const S& s){if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),static_cast<int>(s.size()),nullptr,0);if(!n)return W(s.begin(),s.end());W out(static_cast<size_t>(n),L'\0');MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),out.data(),n);return out;}
S utf8(const W& s){if(s.empty())return {};int n=WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0,nullptr,nullptr);S out(static_cast<size_t>(n),'\0');WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),out.data(),n,nullptr,nullptr);return out;}
#include "character.hpp"
#include "life.hpp"
#include "banking.hpp"
#include "budget.hpp"
S capture(const std::function<void()>& f){std::ostringstream out;auto* previous=std::cout.rdbuf(out.rdbuf());try{f();}catch(...){std::cout.rdbuf(previous);throw;}std::cout.rdbuf(previous);return out.str();}
struct Button{W name;COLORREF color;std::function<void()> run;};
struct Field{W label,value;};
W machine(){wchar_t buf[MAX_COMPUTERNAME_LENGTH+1]{};DWORD n=MAX_COMPUTERNAME_LENGTH+1;if(!GetComputerNameW(buf,&n))return {};return W(buf,n);}
fs::path device_file(){return workspace::root/"device.owner";}
bool known(){std::ifstream in(device_file());S name;return std::getline(in,name)&&!name.empty()&&name==utf8(machine());}
void recognize(){const auto name=utf8(machine());if(name.empty())return;fs::create_directories(workspace::root);auto p=device_file();Lock guard(p);auto tmp=p;tmp+=".pending";{std::ofstream out(tmp);out<<name<<'\n';out.close();if(!out)fail("Could not record local recognition.");}if(!MoveFileExW(tmp.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))fail("Could not save local device recognition.");}
constexpr int canvasW=880,canvasH=622;
struct View {int x,y,w,h;};
View view(HWND h){RECT r{};GetClientRect(h,&r);const double z=std::min(r.right/double(canvasW),r.bottom/double(canvasH));const int width=std::max(1,int(canvasW*z)),height=std::max(1,int(canvasH*z));return {(r.right-width)/2,(r.bottom-height)/2,width,height};}
struct App {
 HWND h=nullptr;fs::path data;ULONGLONG start=0,last=0;bool boot=true,headline=false,recognized=false,full=false; WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT),0,0,{},{},{}}; LONG_PTR windowStyle=0;
 W title,body,error;size_t offset=0;std::vector<Button> buttons;std::vector<HWND> edits;std::vector<Field> fields;
 std::function<void(const std::vector<S>&)> submit;
 workspace::Session ws; persona::Character player{},draft{}; life::State finances{}; bool dressing=false; int playerTab=0; compliance::Scenario rules; bool dashboard=false; std::array<W,5> inventory{}; banking::Bal bankBalances{};
 static const wchar_t* hair_name(int i){static const wchar_t* names[]={L"Short",L"Quiff",L"Fringe",L"Long"};return names[i];}
 static const wchar_t* eye_name(int i){static const wchar_t* names[]={L"Brown",L"Blue",L"Green",L"Gray"};return names[i];}
 const wchar_t* job_name()const{static const wchar_t* names[]={L"Not specified",L"Employed",L"Self-employed",L"Not employed"};return names[finances.job];}cashflow::Scenario cf;std::vector<Row> rows;std::vector<Marks> marks;N cash=2500,weight=60;size_t at=0;bool chart=false,play=false;int scroll=0,symbol=0;
 std::future<S> task; W taskTitle;
 void update(){InvalidateRect(h,nullptr,FALSE);}
 void position_edits(){const auto v=view(h);for(size_t i=0;i<edits.size();++i)MoveWindow(edits[i],v.x+380*v.w/canvasW,v.y+(92+int(i)*32)*v.h/canvasH,std::max(1,425*v.w/canvasW),std::max(1,25*v.h/canvasH),TRUE);}
 void fullscreen(){
  if(!full){MONITORINFO m{};m.cbSize=sizeof m;if(!GetWindowPlacement(h,&placement)||!GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&m))return;
   windowStyle=GetWindowLongPtrW(h,GWL_STYLE);full=true;SetWindowLongPtrW(h,GWL_STYLE,(windowStyle&~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW))|WS_POPUP);const auto r=m.rcMonitor;SetWindowPos(h,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED|SWP_NOOWNERZORDER);
  }else{full=false;SetWindowLongPtrW(h,GWL_STYLE,windowStyle);SetWindowPlacement(h,&placement);SetWindowPos(h,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_NOOWNERZORDER);}
  position_edits();update();
 }
 void reset(W t,W b={}){for(auto e:edits)DestroyWindow(e);edits.clear();fields.clear();submit={};buttons.clear();offset=0;scroll=0;title=std::move(t);body=std::move(b);error.clear();chart=play=dashboard=dressing=false;}
 void button(W t,std::function<void()> f,COLORREF c=green){buttons.push_back({std::move(t),c,std::move(f)});}
 void show(W t,S b,std::function<void()> back){reset(std::move(t),w(b));button(L"Back",std::move(back),yellow);}
 N plot(size_t i)const{return symbol==1?100*rows[i].stock/rows.front().stock:symbol==2?100*rows[i].bond/rows.front().bond:marks[i].mix;}
 void action(size_t i){if(i>=buttons.size()||!buttons[i].run||task.valid())return;auto f=buttons[i].run;try{error.clear();f();}catch(const std::exception& e){error=w(e.what());}update();}
 void addform(W t,std::vector<Field> f,std::function<void(const std::vector<S>&)> done,std::function<void()> back){
  reset(std::move(t));fields=std::move(f);submit=std::move(done);
  for(size_t i=0;i<fields.size();++i){auto e=CreateWindowExW(0,L"EDIT",fields[i].value.c_str(),WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,380,92+static_cast<int>(i)*32,425,25,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(100+i)),GetModuleHandleW(nullptr),nullptr);if(!e)fail("Could not create form field.");SendMessageW(e,EM_SETLIMITTEXT,120,0);SendMessageW(e,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)),TRUE);edits.push_back(e);}
  button(L"Save / Apply",[this]{std::vector<S> v;for(auto e:edits){wchar_t buf[128]{};GetWindowTextW(e,buf,128);v.push_back(utf8(buf));}auto cb=submit;cb(v);});button(L"Back",std::move(back),yellow);position_edits();if(!edits.empty())SetFocus(edits[0]);
 }
 int base()const{return headline?315:dashboard?355:dressing?329:!fields.empty()?109+static_cast<int>(fields.size())*32:chart?460:body.empty()?113:355;}
 size_t page()const{if(dressing)return 16;return static_cast<size_t>(std::max(2,(573-base())/32));}
 void front(){reset(L"");headline=true;recognized=known()&&(!workspace::profiles().empty()||fs::exists("paper_fund.ledger"));
  button(recognized?L"Resume":L"Create Account",[this]{if(recognized)profiles();else create();});
  button(L"Sign In",[this]{sign_in();},yellow);button(L"Quit",[this]{DestroyWindow(h);},red);}
 void sign_in(){headline=false;addform(L"SIGN IN / LOCAL PLAYER ID",{{L"Player ID (not your nickname)",L""}},[this](const auto& v){
   const auto id=workspace::id(v[0]);const auto names=workspace::profiles();
   if(std::find(names.begin(),names.end(),id)!=names.end())ws.select(id);
   else if(id=="legacy"&&fs::is_regular_file("paper_fund.ledger"))ws.legacy();
   else fail("Player ID not found. Use the ID created during setup.");
   recognize();enter_player();
  },[this]{front();});button(L"Find my local ID",[this]{auto names=workspace::profiles();if(fs::is_regular_file("paper_fund.ledger"))names.push_back("legacy");show(L"LOCAL PLAYER IDS",names.empty()?"No local player IDs yet.":join(names),[this]{sign_in();});},yellow);}
 void profiles(){headline=false;reset(L"SIGN IN / LOCAL PAPER PROFILES",L"Select an existing profile stored on this PC.\nNo online account or password. This is not an access-control screen.");
  for(auto id:workspace::profiles())button(w(id),[this,id]{ws.select(id);recognize();enter_player();});
  if(fs::is_regular_file("paper_fund.ledger"))button(L"Legacy ledger",[this]{ws.legacy();recognize();enter_player();});
  button(L"Create Account",[this]{create();});button(L"Back to title",[this]{front();},yellow);}
 void create(){headline=false;reset(L"CREATE ACCOUNT",L"Choose a local simulation profile. All study tools remain available.");
  for(int i=1;i<=3;++i){S k=std::to_string(i);button(w(account_label(k)),[this,k]{new_profile(k);});}button(L"Back",[this]{front();},yellow);}
 void new_profile(S type){addform(L"NEW PAPER PROFILE",{{L"Profile ID (lowercase)",L"practice"},{L"Nickname",L"Learner"},{L"Track (yield or etf)",L"yield"},{L"Strategy notes",L"Learn with paper money"},{L"Goal horizon (months)",L"12"},{L"Starting paper dollars",L"10000"},{L"Simulated APY (%)",L"4.5"},{L"Stock allocation (%)",L"60"}},[this,type](const auto& v){
   auto id=workspace::id(v[0]);if(v[1].empty()||v[1].size()>30||v[3].empty()||v[3].size()>100)fail("Nickname: 1-30 bytes; strategy: 1-100 bytes.");
   Args row={"profile-init",v[5],v[6],encode(v[1]),v[2],v[4],v[7],encode(v[3]),type};Fund f;apply(f,row,true);if(join(row).size()>512)fail("Profile entry is too long.");
   auto dir=workspace::root/("profile-"+id);fs::create_directories(dir);auto p=dir/"main.ledger";{Lock guard(p);if(fs::exists(p))fail("That profile already exists.");save(p,{join(row)});}ws.select(id);recognize();enter_player();
  },[this]{create();});}
 fs::path character_file()const{return ws.home/"character.save";}
 void enter_player(){playerTab=0;finances=life::read(finance_file());rules={};cf={};at=0;symbol=0;const auto f=load(ws.primary).f;cash=f.kind=="etf"?f.initial:2500;weight=f.kind=="etf"?f.allocation:60;if(fs::is_regular_file(character_file())){player=persona::load_saved(character_file());hub();}else{draft={};character_setup();}}
 void character_setup(){reset(L"CREATE CHARACTER");dressing=true;
  button(L"Age / "+w(std::to_string(draft.age)),[this]{addform(L"CHARACTER AGE / 18 TO 90",{{L"Fictional age",w(std::to_string(draft.age))}},[this](const auto& v){try{draft.age=integer(v[0],18,90);}catch(...){fail("Enter a whole age from 18 to 90.");}character_setup();},[this]{character_setup();});});
  button(L"Gender / "+W(persona::genders[draft.gender]),[this]{draft.gender=(draft.gender+1)%int(std::size(persona::genders));character_setup();});
  button(L"First name / "+W(persona::firstNames[draft.first]),[this]{draft.first=(draft.first+1)%int(std::size(persona::firstNames));character_setup();});
  button(L"Last name / "+W(persona::lastNames[draft.last]),[this]{draft.last=(draft.last+1)%int(std::size(persona::lastNames));character_setup();});
  const wchar_t* item[]={L"Headwear",L"Chestwear",L"Legwear",L"Shoewear"};
  for(int g=0;g<4;++g)button(W(item[g])+L" / "+persona::outfits[g][draft.gear[g]],[this,g]{draft.gear[g]=(draft.gear[g]+1)%3;character_setup();});
  button(L"Skin tone / "+w(std::to_string(draft.skin+1))+L" of 6",[this]{draft.skin=(draft.skin+1)%6;character_setup();});
  button(L"Hairstyle / "+W(hair_name(draft.hair)),[this]{draft.hair=(draft.hair+1)%4;character_setup();});
  button(L"Eye color / "+W(eye_name(draft.eyes)),[this]{draft.eyes=(draft.eyes+1)%4;character_setup();});
  button(L"Heritage / "+W(persona::heritages[draft.heritage]),[this]{draft.heritage=(draft.heritage+1)%int(std::size(persona::heritages));character_setup();});
  button(L"Save character",[this]{persona::store(character_file(),draft);player=draft;hub();});button(L"Back to title",[this]{front();},yellow);
 }
 void hub(){reset(L"PLAYER STATUS / "+w(ws.label)+L" / "+w(ws.portfolio));dashboard=true;
  if(playerTab==3||playerTab==4)bankBalances=banking::read(bank_file(),finances).b;
  if(playerTab==4){const auto f=load(ws.active).f;inventory={w("Fictional bank cash $"+banking::usd(bankBalances.cash()).substr(1)),w("Paper ledger cash $"+fmt(f.cash)+" | holdings $"+fmt(f.shares*f.nav)),w("Fractional fund shares: "+fmt(f.shares,4)),W(L"Team: ")+life::teams[finances.team],W(L"Role: ")+life::roles[finances.role]};}
  if(playerTab==1){if(rows.empty()){rows=read_prices(data);at=0;symbol=0;}marks=simulate(rows,cash,weight/100);at=std::min(at,rows.size()-1);}
  button(L"PERSONAL",[this]{playerTab=0;hub();},playerTab==0?green:yellow);
  button(L"Markets and historical performance",[this]{playerTab=1;hub();},playerTab==1?green:yellow);
  button(L"Cash-flow decisions",[this]{playerTab=2;hub();},playerTab==2?green:yellow);
  button(L"STATS",[this]{playerTab=3;hub();},playerTab==3?green:yellow);
  button(L"INVENTORY",[this]{playerTab=4;hub();},playerTab==4?green:yellow);
  if(playerTab==0){button(L"Edit character appearance",[this]{draft=player;character_setup();});button(L"Study, compliance and profile tools",[this]{player_tools();});}
  if(playerTab==3){button(L"Banking / post transactions",[this]{banking_screen();});button(L"Employment / "+W(job_name()),[this]{auto next=finances;next.job=(next.job+1)%4;keep_finances(next);});button(L"Choose a fictional financial institution",[this]{bank_picker();});if(!fs::exists(bank_file()))button(L"Set opening balances before first transaction",[this]{financial_setup(finances.bank);});button(L"Investing history / active ledger",[this]{cmd({"history","100"},L"RECENT PAPER INVESTING HISTORY",[this]{hub();});});}
  if(playerTab==4){button(L"Portfolios, shares and paper ledger",[this]{portfolios();});button(L"Saved views",[this]{views();});button(L"Choose an advisory team",[this]{team_picker();});button(L"Choose a simulated role",[this]{role_picker();});button(L"Run team review",[this]{team_review();});}
  if(playerTab==1){button(L"Select portfolio / VTI / BND",[this]{symbol=(symbol+1)%3;hub();});button(L"Step one month",[this]{at=(at+1)%rows.size();hub();});button(L"Play / pause historical replay",[this]{if(!play&&at+1>=rows.size())at=0;play=!play;last=GetTickCount64();});button(L"Replay settings",[this]{addform(L"PLAYER MARKETS / SETTINGS",{{L"Opening dollars",w(fmt(cash))},{L"VTI percent",w(fmt(weight))}},[this](const auto& v){const auto amount=money(v[0]),pct=number(v[1],0,100);cash=amount;weight=pct;hub();},[this]{hub();});});button(L"Public rates and market coverage",[this]{markets();});}
  if(playerTab==2){button(L"Change fund type",[this]{cf=cashflow::example(cf.kind%3+1,4);hub();});button(L"Toggle settlement delay / stress",[this]{if(cf.kind==3){cf.call=cf.call==300?500:300;cf.cash=450;}else cf.lag=cf.lag==20?2:20;hub();});button(L"Customize this scenario",[this]{custom(false);});button(L"Favorable / stressed / severe presets",[this]{presets(cf.kind);});button(L"Practice the bill mission",[this]{mission();});}
 }
 fs::path bank_file()const{return ws.home/"fictional-bank.ledger";}
 void schedule_form(budget::Entry e){addform(e.kind=="paycheck"?L"RECURRING PAYCHECK":L"RECURRING BILL",{{L"Name",w(e.name)},{L"First day (1-28)",w(std::to_string(e.first))},{L"Second day (0 or 1-28)",w(std::to_string(e.second))},{L"Amount (0 removes schedule)",w(fmt(e.amount/100.0L))}},[this,e](const auto& a)mutable{e.name=a[0];e.first=integer(a[1],1,28);e.second=integer(a[2],0,28);e.amount=number(a[3],0,1e9L)==0?0:static_cast<long long>(std::llround(100*money(a[3])));if(!e.id&&!e.amount)fail("New schedules need a positive amount.");budget::edit(bank_file(),finances,e);calendar();},[this]{calendar();});}
 void calendar(){const auto b=banking::read(bank_file(),finances);const auto p=budget::plan(b);const auto preview=budget::preview(b);reset(L"BANKING / MONTHLY BUDGET",w(preview.report));
  button(L"Add named paycheck",[this]{schedule_form({0,"paycheck","Paycheck",15,0,0});});button(L"Add named bill",[this]{schedule_form({0,"bill","Rent",1,0,0});});
  if(!p.entries.empty()){button(L"Advance one fictional month",[this,b]{budget::advance(bank_file(),finances,b);calendar();},preview.missed?yellow:green);button(L"Edit or remove a schedule",[this,p]{reset(L"MANAGE MONTHLY SCHEDULES");button(L"Back",[this]{calendar();},yellow);for(const auto& e:p.entries)button(w(e.kind+" / "+e.name+" | "+banking::usd(e.amount)),[this,e]{schedule_form(e);});});}
  button(L"Back to banking",[this]{banking_screen();},yellow);
 }
 void banking_screen(){if(finances.bank<0){bank_picker();return;}
  reset(L"BANKING / LOCAL PRACTICE",w(banking::summary(banking::read(bank_file(),finances).b)));
  for(size_t i=0;i<banking::keys.size();++i)button(w(banking::labels[i]),[this,i]{addform(L"BANKING / "+w(banking::labels[i]),{{L"Fictional dollars",L"100.00"}},[this,i](const auto& v){auto r=banking::post(bank_file(),finances,banking::keys[i],v[0]);show(L"BANKING / TRANSACTION RECEIPT",banking::receipt(r.first,r.second),[this]{banking_screen();});},[this]{banking_screen();});});
  button(L"Transaction history",[this]{auto b=banking::read(bank_file(),finances);S out;if(b.rows.size()<2)out="No transactions yet.";else for(size_t i=b.rows.size()-1;i>=std::max<size_t>(1,b.rows.size()>101?b.rows.size()-100:1);--i){auto a=split(b.rows[i]);if(a[0]=="plan"||a[0]=="month"||a[0]=="schedule")continue;if(a[0]=="missed"){out+=std::to_string(i)+" | Missed scheduled bill"+(a.size()==3?" / "+decode(a[2]):"")+" | "+banking::usd(banking::cents(a[1]))+"\n";continue;}auto it=std::find(banking::keys.begin(),banking::keys.end(),a[0]);out+=std::to_string(i)+" | "+banking::labels[static_cast<size_t>(it-banking::keys.begin())]+(a.size()==3?" / "+decode(a[2]):"")+" | "+banking::usd(banking::cents(a[1]))+"\n";}show(L"BANKING / RECENT TRANSACTIONS",out,[this]{banking_screen();});});
  button(L"Monthly budget calendar",[this]{calendar();});
  button(L"Back to Stats",[this]{hub();},yellow);
 }
 fs::path finance_file()const{return ws.home/"fictional-finances.save";}
 void keep_finances(life::State next){life::write(finance_file(),next);finances=next;hub();}
 void bank_picker(){reset(L"STATS / 16 FICTIONAL INSTITUTIONS");button(L"Back",[this]{hub();},yellow);for(int i=0;i<16;++i)button(life::institutions[i],[this,i]{financial_setup(i);});}
 void financial_setup(int bank){if(bank<0){bank_picker();return;}if(fs::exists(bank_file())){auto next=finances;next.bank=bank;keep_finances(next);return;}
  addform(L"STATS / FICTIONAL OPENING BALANCES",{{L"Checking / debit ($0-10,000)",w(std::to_string(finances.checking))},{L"Savings ($0-50,000)",w(std::to_string(finances.savings))},{L"Credit limit ($0-20,000)",w(std::to_string(finances.limit))},{L"Credit balance owed ($)",w(std::to_string(finances.debt))},{L"Practice score (0 or 300-850)",w(std::to_string(finances.score))}},[this,bank](const auto& v){
    auto next=finances;next.bank=bank;next.checking=integer(v[0],0,10000);next.savings=integer(v[1],0,50000);next.limit=integer(v[2],0,20000);next.debt=integer(v[3],0,next.limit);next.score=integer(v[4],0,850);keep_finances(next);
   },[this]{hub();});}
 void team_picker(){reset(L"INVENTORY / RULE-BASED ADVISERS",L"Advisers read your scenario only. They cannot trade, transfer money or file anything.");for(int i=0;i<5;++i)button(life::teams[i],[this,i]{auto next=finances;next.team=i;keep_finances(next);});button(L"Back",[this]{hub();},yellow);}
 void role_picker(){reset(L"INVENTORY / FICTIONAL AFFILIATION",L"Role labels are for practice. They do not create an entity, change legal eligibility, or grant fund access.");for(int i=0;i<4;++i)button(life::roles[i],[this,i]{auto next=finances;next.role=i;keep_finances(next);});button(L"Back",[this]{hub();},yellow);}
 void team_review(){const auto f=load(ws.active).f;S report;const auto t=finances.team;
  if(t==0)report="No advisers selected. Choose a team from Inventory.";
  if(t==1||t==4)report+="TREASURY | Fictional checking $"+banking::usd(banking::read(bank_file(),finances).b.checking).substr(1)+"; savings $"+banking::usd(banking::read(bank_file(),finances).b.savings).substr(1)+". Compare settled cash to obligations. Credit is not cash.\n\n";
  if(t==2||t==4)report+="RISK | Active paper holdings $"+fmt(f.shares*f.nav)+"; ledger cash $"+fmt(f.cash)+". Model losses and settlement delays before committing cash.\n\n";
  if(t==3||t==4)report+="COMPLIANCE | Check mandate, offering route, and eligibility separately. A credit score does not establish accredited investor status. Use the Compliance Desk for fictional filings.";
  show(L"INVENTORY / TEAM REVIEW",report,[this]{hub();});}
 void player_tools(){reset(L"PLAYER TOOLS");button(L"Investor Atlas",[this]{investor_menu();});button(L"Fund lessons and helpers",[this]{helpers();});button(L"Compliance Desk",[this]{desk();});const auto a=load(ws.primary).f.account;if(a!="2"&&a!="3")button(L"Joint comparison / fictional investor",[this]{compare();});button(L"Profile details",[this]{show(L"PROFILE",capture([&]{show_profile(load(ws.primary).f);}),[this]{player_tools();});});button(L"Switch profile",[this]{profiles();},yellow);button(L"Return to title",[this]{front();},yellow);button(L"Back",[this]{hub();},yellow);}
 void desk(){reset(L"COMPLIANCE DESK / TRAINING ONLY",LR"(U.S. federal examples. No personal data or live legal checks.
Scenarios do not create legal entities or transmit filings.
Rules are mandatory inside a mission, not across unrelated paper trades.
Progress lasts for this play session.)");
  if(rules.track)button(L"Resume current mission",[this]{rule_board();});
  const wchar_t* paths[]={L"Private fund / Rule 506(b)",L"Private fund / Rule 506(c)",L"Registered open-end mutual fund",L"Registered open-end ETF / standard transparent example"};
  for(int i=1;i<=4;++i)button(paths[i-1],[this,i]{if(rules.track==i){rule_board();return;}if(rules.track){reset(L"REPLACE PRACTICE MISSION?",L"This only clears the current session's practice progress.");button(L"Start new mission",[this,i]{rules={};rules.track=i;rule_board();},red);button(L"Keep current mission",[this]{rule_board();},yellow);}else{rules.track=i;rule_board();}});
  button(L"Back",[this]{hub();},yellow);
 }
 void rule_board(){const bool priv=rules.private_fund();const auto check=[](bool x){return x?S("[DONE] "):S("[TODO] ");};
  const S route=rules.track==1?"506(b): no general solicitation; example uses only accredited investors.":rules.track==2?"506(c): all purchasers accredited; take reasonable verification steps.":"Registered open-end fund: Form N-1A practice and simulated effectiveness.";
  S summary="SIMULATION ONLY | Day "+std::to_string(rules.day)+" (day 0 = Monday)\n"+route+"\n"+check(rules.entity)+"Entity and governing documents\n"+check(rules.docs)+(priv?"Offering terms, risks and conflicts":"Practice Form N-1A and prospectus")+"\n"+check(rules.review)+(priv?"Exemption and purchaser review":"Disclosure and operations review")+"\n";
  if(!priv)summary+=check(rules.registrationNotice)+"Practice N-8A notification\n"+check(rules.effective)+"Simulated effectiveness (not SEC approval)\n";
  if(rules.track==4)summary+=check(rules.etfOperations)+"ETF listing, baskets and AP operations checked\n";
  if(rules.firstSale>=0)summary+="First fictional binding subscription: day "+std::to_string(rules.firstSale)+"\n";
  if(rules.due()>=0){summary+="Mock Form D due: day "+std::to_string(rules.due())+" | weekends only; holidays not modeled\n";summary+=rules.overdue()?"[LATE] Missed practice deadline":rules.notice>=0?"[ON TIME] Notice recorded":"[PENDING] Notice not yet recorded";}
  reset(L"COMPLIANCE MISSION",w(summary));
  if(!rules.entity)button(L"Record fictional entity setup",[this]{rules.entity=true;rule_board();});
  if(!priv&&rules.entity&&!rules.registrationNotice)button(L"Record mock N-8A notification",[this]{rules.registrationNotice=true;rule_board();});
  if(rules.entity&&(priv||rules.registrationNotice)&&!rules.docs)button(priv?L"Prepare mock offering disclosures":L"Prepare mock N-1A and prospectus",[this]{rules.docs=true;rule_board();});
  if(rules.docs&&!rules.review)button(priv?L"Review exemption and sample investors":L"Review disclosures and operations",[this]{rule_review();});
  if(!priv&&rules.review&&!rules.effective)button(L"Record simulated effectiveness",[this]{rules.effective=true;rule_board();});
  if(rules.track==4&&rules.review&&!rules.etfOperations)button(L"Review ETF listing, APs and creation/redemption baskets",[this]{show(L"ETF OPERATIONS CHECK", "A standard transparent ETF also needs listing, authorized participants, baskets, disclosures and records. These are separate from N-1A.",[this]{rules.etfOperations=true;rule_board();});});
  if(rules.firstSale<0)button(L"Attempt first paper sale",[this]{rules.launch();rule_board();},rules.can_launch()?green:red);
  if(priv&&rules.firstSale>=0&&rules.notice<0)button(L"Record mock Form D (not transmitted)",[this]{rules.file_notice();rule_board();});
  button(L"Advance simulation by 7 days",[this]{if(rules.day>=3650)fail("Practice clock limit reached.");rules.day+=7;rule_board();},yellow);
  button(L"Back",[this]{desk();},yellow);
 }
 void rule_review(){const auto route=rules.track;
  reset(L"COMPLIANCE CHECK",route==1?L"Your fictional 506(b) fund wants to advertise publicly. What do you do?":route==2?L"An interested buyer says they qualify. What does this fictional 506(c) fund do?":L"Your fictional fund submitted its registration statement. Can it sell immediately?");
  button(route==1?L"Skip public advertising; use the scenario's private offering":route==2?L"Take reasonable steps to verify accreditation":L"Wait for simulated effectiveness",[this]{rules.review=true;rule_board();});
  button(route==1?L"Advertise it to everyone":route==2?L"Rely only on the buyer's claim":L"Sell as soon as the form is submitted",[this]{fail("Blocked by the rules of this practice mission. Try again.");},red);button(L"Back",[this]{rule_board();},yellow);
 }
 void cmd(Args a,W t,std::function<void()> back){auto r=capture([&]{workspace::command(a,ws,data);});show(std::move(t),r,std::move(back));}
 void portfolios(){reset(L"PAPER PORTFOLIOS");
  button(L"Current portfolio / balance and actions",[this]{ledger();});button(L"New portfolio",[this]{addform(L"NEW PAPER PORTFOLIO",{{L"Portfolio ID",L"practice"},{L"Paper dollars",L"2500"},{L"Simulated APY (%)",L"4.5"}},[this](const auto& v){cmd({"portfolio","new",v[0],v[1],v[2]},L"PORTFOLIO CREATED",[this]{ledger();});},[this]{portfolios();});});
  button(L"Select main portfolio",[this]{capture([&]{workspace::command({"portfolio","use","main"},ws,data);});ledger();});
  for(auto name:workspace::list(ws.home/"portfolios",".ledger"))if(name.rfind("portfolio-",0)==0){name=name.substr(10);button(w(name),[this,name]{capture([&]{workspace::command({"portfolio","use",name},ws,data);});ledger();});}
  button(L"Back",[this]{hub();},yellow);
 }
 void ledger(){const auto f=load(ws.active).f;reset(L"LEDGER / "+w(ws.portfolio),w(capture([&]{status(f);})));const std::array<std::pair<S,W>,6> actions={{{"deposit",L"Deposit paper dollars"},{"withdraw",L"Withdraw idle paper dollars"},{"buy",L"Buy simulated fund shares (dollars)"},{"sell",L"Sell share quantity or all"},{"advance",L"Advance simulation days"},{"set-apy",L"Set hypothetical APY (%)"}}};
  for(auto entry:actions)button(entry.second,[this,entry]{addform(entry.second,{{L"Amount",entry.first=="sell"?L"all":L""}},[this,entry](const auto& v){cmd({entry.first,v[0]},L"PAPER TRANSACTION",[this]{ledger();});},[this]{ledger();});});
  button(L"Transaction history",[this]{cmd({"history","100"},L"TRANSACTION HISTORY",[this]{ledger();});});button(L"Back",[this]{portfolios();},yellow);
 }
 void views(){reset(L"SAVED VIEWS");button(L"Create a view",[this]{reset(L"VIEW TYPE");for(S k:{"sheet","tool","display","map","chart"})button(w(k),[this,k]{addform(L"SAVE "+w(k),{{L"View ID",L"example"},{L"Opening dollars",L"2500"},{L"Stock percent",L"60"}},[this,k](const auto& v){cmd({"save",k,v[0],v[1],v[2]},L"VIEW SAVED",[this]{views();});},[this]{views();});});button(L"Back",[this]{views();},yellow);});
  for(const auto& name:workspace::list(ws.home/"views",".view"))button(w(name),[this,name]{std::ifstream in(ws.home/"views"/(workspace::id(name)+".view"));S head,line;std::getline(in,head);std::getline(in,line);auto a=split(line);if(head=="PAPERFUND-1"&&a.size()==3&&a[0]=="chart"){cash=money(a[1]);weight=number(a[2],0,100);replay(false,true);}else cmd({"open",name},L"SAVED VIEW / "+w(name),[this]{views();});});button(L"Back",[this]{hub();},yellow);}
 void replay(bool defaults,bool fromViews=false){if(defaults){const auto f=load(ws.primary).f;cash=f.kind=="etf"?f.initial:2500;weight=f.kind=="etf"?f.allocation:60;}auto dataRows=read_prices(data);auto m=simulate(dataRows,cash,weight/100);reset(L"PLAYER MARKETS / HISTORICAL REPLAY");rows=std::move(dataRows);marks=std::move(m);at=0;symbol=0;chart=play=true;last=GetTickCount64();
  button(L"Play / Pause",[this]{if(!play&&at+1>=marks.size())at=0;play=!play;});button(L"Reset replay",[this]{at=0;play=false;},yellow);button(L"Change paper cash / stock mix",[this,fromViews]{addform(L"REPLAY SETTINGS",{{L"Starting dollars",w(fmt(cash))},{L"VTI stock percent",w(fmt(weight))}},[this,fromViews](const auto& v){auto c=money(v[0]),p=number(v[1],0,100);cash=c;weight=p;replay(false,fromViews);},[this,fromViews]{replay(false,fromViews);});});button(L"Backtest summary",[this,fromViews]{cmd({"backtest",fmt(cash),fmt(weight,8)},L"BACKTEST",[this,fromViews]{replay(false,fromViews);});});button(L"Back",[this,fromViews]{if(fromViews)views();else hub();},yellow);}
 void markets(){reset(L"MARKET WATCH",w(capture([]{market::watch();})));button(L"Treasury / saved daily curve",[this]{show(L"TREASURY RATES",capture([]{market::run({"rates"});}),[this]{markets();});});button(L"Treasury / refresh from source",[this]{background(L"TREASURY RATES",[]{market::run({"rates","refresh"});});});button(L"ECB / fetch reference FX",[this]{background(L"ECB REFERENCE RATES",[]{market::fx();});});button(L"Back",[this]{hub();},yellow);}
 void background(W t,std::function<void()> f){reset(L"FETCHING PUBLIC DATA",L"Please wait. No subscriptions or credentials are used.");taskTitle=std::move(t);task=std::async(std::launch::async,[f=std::move(f)]{return capture(f);});}
 void investor_menu(bool setup=false){reset(L"INVESTOR ATLAS",setup?L"Choose a learning module or continue to the workspace.":L"");
  button(setup?L"Continue to workspace":L"Back",[this]{hub();},yellow);
  for(int i=0;i<11;++i)button(w(investor::topics[i][0]),[this,i,setup]{auto& t=investor::topics[i];show(w(t[0]),S(t[1])+"\n\n"+t[2]+"\n\n"+t[3]+"\n\nEducational only; no real account or eligibility test.",[this,setup]{investor_menu(setup);});});
  button(L"Custom research question",[this,setup]{addform(L"RESEARCH NOTE",{{L"What would you like to learn?",L"What are the liquidity risks?"}},[this,setup](const auto& a){show(L"RESEARCH CHECKLIST",a[0]+"\n\nCheck access, cash flows, fees, valuation and liquidity separately.",[this,setup]{investor_menu(setup);});},[this,setup]{investor_menu(setup);});});}
 void helpers(){reset(L"FUND LESSONS AND OFFLINE HELPERS");button(L"Portfolio checkup",[this]{const auto f=load(ws.active).f;show(L"PORTFOLIO CHECKUP",capture([&]{status(f);})+(f.cash>0?"\nYou have idle paper cash.":"\nCaution: no idle paper cash."),[this]{helpers();});});
  button(L"Data freshness",[this]{try{auto c=market::offline();show(L"DATA FRESHNESS",market::age(c)+" | "+c.date+"\nTreasury yields are observations, not live quotes.",[this]{helpers();});}catch(...){show(L"DATA FRESHNESS","No usable snapshot.",[this]{helpers();});}});
  button(L"Cash-flow coach",[this]{cashmenu();});for(S topic:{"yield","risk","status"})button(L"Coach / "+w(topic),[this,topic]{show(L"PAPER FUND COACH",capture([&]{coach({"coach",topic},ws.active);}),[this]{helpers();});});button(L"External AI study prompt (display only)",[this]{show(L"STUDY PROMPT",capture([&]{coach({"coach","prompt"},ws.active);}),[this]{helpers();});});button(L"Back",[this]{hub();},yellow);
  for(const auto& l:lab::lessons){S name=l.name,info=l.info;button(w(name),[this,name,info]{show(w(name),info,[this]{helpers();});});}}
 void compare(){addform(L"JOINT PAPER COMPARISON",{{L"Equal starting cash",L"2500"},{L"Your VTI percent",L"60"},{L"Fictional peer VTI percent",L"40"}},[this](const auto& v){auto rr=read_prices(data);const auto c=money(v[0]);const auto a=simulate(rr,c,number(v[1],0,100)/100).back(),b=simulate(rr,c,number(v[2],0,100)/100).back();show(L"FICTIONAL INVESTOR COMPARISON",rr.front().date+" through "+rr.back().date+" (historical)\nYour ending value $"+fmt(a.mix)+" | drawdown "+fmt(a.worst)+"%\nPeer ending value $"+fmt(b.mix)+" | drawdown "+fmt(b.worst)+"%\nDifference $"+fmt(a.mix-b.mix)+"\nNo shared ownership, taxes, or fees.",[this]{hub();});},[this]{hub();});}
 void cashmenu(){reset(L"PLAYER CASH FLOW / CHOOSE A SCENARIO");button(L"Public fund distribution",[this]{presets(1);});button(L"Interval fund repurchase",[this]{presets(2);});button(L"Private fund capital call",[this]{presets(3);});button(L"Cash mission / pay a $300 bill",[this]{mission();});button(L"Back",[this]{hub();},yellow);}
 void mission(){reset(L"CASH MISSION",L"You have $250. A $300 bill is due on day 30.\nWhich settlement choice covers it?");
  button(L"$100 public payout settles day 17",[this]{cf={};cash_result([this]{mission();});});button(L"$100 public payout settles day 35",[this]{cf={};cf.lag=20;cash_result([this]{mission();});},yellow);button(L"Prorated interval request settles day 25",[this]{cf=cashflow::example(2,4);cash_result([this]{mission();});});button(L"Back",[this]{hub();},yellow);}
 void presets(int k){reset(L"CHOOSE A CASH FLOW SCENARIO");const wchar_t* names[]={L"Favorable",L"Stressed",L"Severe",L"Custom"};for(int i=1;i<=4;++i)button(names[i-1],[this,k,i]{cf=cashflow::example(k,i);if(i==4)custom(false);else hub();},i==3?red:i==2?yellow:green);button(L"Back",[this]{cashmenu();},yellow);}
 void custom(bool details){auto fld=[](const wchar_t* n,N x){return Field{n,w(fmt(x))};};std::vector<Field> f;
 if(!details)f={fld(L"Idle paper cash",cf.cash),fld(L"Opening estimated value",cf.value),fld(L"Bill amount",cf.bill),fld(L"Reserve target",cf.reserve),{L"Event day",w(std::to_string(cf.event))},{L"Bill due day",w(std::to_string(cf.due))},fld(L"Market shock (%)",cf.change),fld(L"Separate fee",cf.fee)};
 else if(cf.kind==3)f={fld(L"Uncalled commitment",cf.commit),fld(L"Capital call",cf.call)};
 else{f={{L"Settlement delay (days)",w(std::to_string(cf.lag))},fld(cf.kind==2?L"Your repurchase request":L"Gross cash distribution",cf.payout)};if(cf.kind==2){f.push_back(fld(L"Offer cap",cf.cap));f.push_back(fld(L"Other requests",cf.demand));}else f.push_back(fld(L"Illustrative withholding (%)",cf.tax));}
 addform(details?L"CUSTOM / FUND TERMS":L"CUSTOM / CASH AND DEADLINES",f,[this,details](const auto& v){auto n=[&](size_t i){return number(v[i],0,1e9L);};auto d=[&](size_t i){return integer(v[i],0,3650);};auto s=cf;
  if(!details){s.cash=n(0);s.value=n(1);s.bill=n(2);s.reserve=n(3);s.event=d(4);s.due=d(5);s.change=number(v[6],-100,1000);s.fee=n(7);cf=s;custom(true);return;}
  if(s.kind==3){s.commit=n(0);s.call=number(v[1],0,s.commit);}else{s.lag=d(0);s.payout=n(1);if(s.kind==2){s.cap=n(2);s.demand=n(3);}else s.tax=number(v[2],0,100);}cf=s;cash_result([this]{custom(true);});
 },[this,details]{if(details)custom(false);else hub();});}
 void cash_result(std::function<void()> back){const auto r=cashflow::calculate(cf);const bool met=r.billPaid+.005L>=cf.bill&&r.after+.005L>=cf.reserve&&r.unpaid<.005L&&r.available+.005L>=r.fee;
 show(met?L"GOAL MET":L"GOAL MISSED","Settled cash: $"+fmt(r.available)+"\nPending: $"+fmt(r.pending)+"\nEstimated value: $"+fmt(r.marked)+"\nUncalled: $"+fmt(r.uncalled)+" | Overdue: $"+fmt(r.unpaid)+"\nBill paid: $"+fmt(r.billPaid)+" | Gap: $"+fmt(cf.bill-r.billPaid)+"\nCash after bill: $"+fmt(r.after)+" | Modeled fee: $"+fmt(r.fee)+"\nA valuation or pending payment cannot cover today's bill.",std::move(back));}
};
void label(HDC d,int x,int y,const W& t,COLORREF c){SetTextColor(d,c);TextOutW(d,x,y,t.c_str(),static_cast<int>(t.size()));}
void display_header(HDC d,int x,int y,const W& text){
 static const unsigned code[]={0x2bed,0x6bae,0x3927,0x6b6e,0x79a7,0x79a4,0x396b,0x5bed,0x7497,0x124e,0x5bad,0x4927,0x5fed,0x5fed,0x2b6a,0x6ba4,0x2b7b,0x6bad,0x388e,0x7492,0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7};
 for(auto ch:text){if(ch>=L'A'&&ch<=L'Z'){const auto bits=code[ch-L'A'];for(int k=0;k<15;++k)if(bits&(1u<<(14-k)))oracle::fill(d,x+(k%3)*3,y+(k/3)*3,3,3,pink);x+=13;}else if(ch==L' ')x+=8;}
}
void block(HDC d,RECT r,W t,COLORREF c){SetTextColor(d,c);DrawTextW(d,t.data(),static_cast<int>(t.size()),&r,DT_NOPREFIX|DT_WORDBREAK|DT_EDITCONTROL);}
void center(HDC d,int y,const W& t,COLORREF c){SIZE z{};GetTextExtentPoint32W(d,t.data(),static_cast<int>(t.size()),&z);label(d,(880-z.cx)/2,y,t,c);}
void paint(HDC d,const App& a){
 oracle::fill(d,0,0,880,622,black);SetBkMode(d,TRANSPARENT);
 auto font=CreateFontW(18,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,FIXED_PITCH,L"Consolas");auto prev=SelectObject(d,font);
 const auto elapsed=GetTickCount64()-a.start;
 if(a.boot){
  const wchar_t* spinner[]={L"[|]",L"[/]",L"[-]",L"[\\]"};const auto spin=spinner[(elapsed/135)%4];
  label(d,20,16,L"recognizing hardware",white);label(d,232,16,elapsed<3000?spin:L"[\u2713]",elapsed<3000?yellow:green);
  if(elapsed>=3000){label(d,20,40,L"setting up",white);label(d,232,40,elapsed<6000?spin:L"[\u2713]",elapsed<6000?yellow:green);}
  if(elapsed>=6000)label(d,20,64,L"ENJOY!",pink);
 }else if(a.headline){
  // Reveal block glyphs in a deterministic scattered order, then leave them in place.
  const unsigned progress=static_cast<unsigned>(std::min<ULONGLONG>(100,(elapsed-9000)/10));
  const char* glyph[7][5]={{"1110","1001","1110","1000","1000"},{"1110","1001","1110","1010","1001"},{"0110","1001","1001","1001","0110"},{"1000","1000","1000","1000","1111"},{"1111","1000","1110","1000","1111"},{"0111","1000","1011","1001","0111"},{"0110","1001","1001","1001","0110"}};
  constexpr int left=282,top=174,pixel=9;
  for(unsigned g=0;g<7;++g)for(unsigned y=0;y<5;++y)for(unsigned x=0;x<4;++x){const unsigned k=g*5+x;if(glyph[g][y][x]=='1'&&((k*31+y*67)%100)<progress)oracle::fill(d,left+int(k)*pixel,top+int(y)*pixel,8,8,white);}
  if(progress>=62)oracle::fill(d,left+35*pixel,top+4*pixel,8,8,pink);
  if(progress>=85){oracle::fill(d,left+22*pixel,top-11,8,8,white);oracle::fill(d,left+23*pixel,top-20,8,8,white);}
  if(progress==100)center(d,245,L"VIRGIL.",pink);
 }else{
  label(d,32,23,L"PROL\u00c9GO. / VIRGIL.",pink);label(d,32,54,a.title,pink);
  if(a.dashboard||a.dressing){
   const auto& c=a.dressing?a.draft:a.player;
   auto frame=[&](int x,int y,int w,int h){oracle::fill(d,x,y,w,2,pink);oracle::fill(d,x,y+h-2,w,2,pink);oracle::fill(d,x,y,2,h,pink);oracle::fill(d,x+w-2,y,2,h,pink);};
   frame(34,90,218,230);frame(265,90,579,230);persona::reference(d,c,56,101,174,157);label(d,49,267,persona::name(c),white);label(d,49,291,L"AGE "+w(std::to_string(c.age))+L" / FICTIONAL",yellow);
   if(a.dressing||a.playerTab==0){
    display_header(d,280,103,a.dressing?L"CHARACTER PREVIEW":L"PERSONAL");label(d,280,131,W(L"Gender: ")+persona::genders[c.gender],white);
    const wchar_t* items[]={L"Headwear",L"Chestwear",L"Legwear",L"Shoewear"};for(int i=0;i<4;++i)label(d,280+(i/2)*275,166+(i%2)*32,W(items[i])+L": "+persona::outfits[i][c.gear[i]],white);
    label(d,280,224,L"Skin "+w(std::to_string(c.skin+1))+L"  /  "+App::hair_name(c.hair)+L" hair  /  "+App::eye_name(c.eyes)+L" eyes",white);
    label(d,280,247,W(L"Heritage: ")+persona::heritages[c.heritage],white);
    label(d,280,269,a.dressing?L"Choose a name and outfit. Changes are cosmetic.":L"See Stats for fictional banking and credit.",yellow);
    label(d,280,292,a.dressing?L"Use the controls below to change each choice.":L"See Inventory for paper assets and your team.",white);
   }else if(a.playerTab==1&&!a.marks.empty()){
    const wchar_t* names[]={L"PAPER PORTFOLIO",L"VTI / BASE 100",L"BND / BASE 100"};label(d,280,103,names[a.symbol],pink);
    label(d,280,131,w(a.rows[a.at].date+" | "+(a.symbol?"INDEX ":"$")+fmt(a.plot(a.at))+" | HISTORICAL"),white);
    N lo=a.plot(0),hi=lo;for(size_t i=0;i<a.marks.size();++i){lo=std::min(lo,a.plot(i));hi=std::max(hi,a.plot(i));}hi=std::max(lo+1,hi);
    auto q=[&](size_t i){return POINT{290+static_cast<LONG>(525*i/(a.marks.size()-1)),287-static_cast<LONG>(121*(a.plot(i)-lo)/(hi-lo))};};
    oracle::fill(d,290,290,525,1,white);for(size_t i=1;i<=a.at;++i){auto u=q(i-1),v=q(i);auto pen=CreatePen(PS_SOLID,2,a.plot(i)>=a.plot(i-1)?green:red);auto old=SelectObject(d,pen);MoveToEx(d,u.x,u.y,nullptr);LineTo(d,v.x,v.y);SelectObject(d,old);DeleteObject(pen);}auto u=q(a.at);oracle::fill(d,u.x-2,u.y-2,5,5,pink);
   }else if(a.playerTab==3){
    const auto& f=a.finances;display_header(d,280,103,L"STATS");label(d,280,131,L"Simulated ID: SIM-SSN-"+w(a.ws.label),yellow);
    label(d,280,157,f.bank<0?L"Institution: not selected":W(L"Institution: ")+life::institutions[f.bank],white);
    label(d,280,183,w("Checking / debit $"+banking::usd(a.bankBalances.checking).substr(1)+" | Savings "+banking::usd(a.bankBalances.savings)),white);
    label(d,280,209,w("Credit owed $"+banking::usd(a.bankBalances.debt).substr(1)+" / limit $"+std::to_string(f.limit)),white);
    label(d,280,235,f.score?w("Practice credit score: "+std::to_string(f.score)):L"Practice credit score: unscored",white);
    label(d,280,260,W(L"Employment: ")+a.job_name(),white);label(d,280,289,L"A credit score does not establish investor eligibility.",yellow);
   }else if(a.playerTab==4){
    display_header(d,280,103,L"INVENTORY");
    for(size_t i=0;i<a.inventory.size();++i)label(d,280,132+static_cast<int>(i)*30,a.inventory[i],i==0?yellow:white);
   }else{const auto r=cashflow::calculate(a.cf);const N gap=a.cf.bill-r.billPaid;const wchar_t* k[]={L"PUBLIC FUND",L"INTERVAL FUND",L"PRIVATE FUND"};label(d,280,103,W(k[a.cf.kind-1])+L" / PAPER SCENARIO",pink);
    label(d,280,140,w("Settled cash $"+fmt(r.available)+" | Pending $"+fmt(r.pending)),white);label(d,280,172,w("Estimated value $"+fmt(r.marked)+" | Uncalled $"+fmt(r.uncalled)),white);
    label(d,280,204,w("Bill due day "+std::to_string(a.cf.due)+" | Bill gap $"+fmt(gap)),gap>.005L?red:green);label(d,280,236,w("Cash after bill $"+fmt(r.after)+" | Overdue call $"+fmt(r.unpaid)),white);
   }
  }else if(a.chart&&!a.marks.empty()){
   const N base=a.plot(0),current=a.plot(a.at),pct=100*(current/base-1);const wchar_t* sym[]={L"PORTFOLIO",L"VTI",L"BND"};
   label(d,42,92,W(sym[a.symbol])+L"  /  "+w(a.rows[a.at].date+"  /  "+(a.symbol?"INDEX ":"$")+fmt(current)+"  /  "+fmt(pct)+"%"),current>=base?green:red);
   label(d,42,118,w("Historical adjusted closes | VTI "+fmt(a.weight,0)+"% / BND "+fmt(100-a.weight,0)+"%"),white);
   const int left=58,top=163,width=594,height=223;N lo=base,hi=base;for(size_t i=0;i<a.marks.size();++i){lo=std::min(lo,a.plot(i));hi=std::max(hi,a.plot(i));}hi=std::max(lo+1,hi);
   for(int i=0;i<=4;++i){const int yy=top+i*height/4;for(int x=left;x<left+width;x+=16)oracle::fill(d,x,yy,5,1,white);label(d,left+4,yy+1,w(fmt(hi-(hi-lo)*i/4,a.symbol?1:0)),white);}
   oracle::fill(d,left,top,1,height,white);oracle::fill(d,left,top+height,width,1,white);
   auto pt=[&](size_t i){return POINT{left+static_cast<LONG>(width*i/(a.marks.size()-1)),top+height-static_cast<LONG>(height*(a.plot(i)-lo)/(hi-lo))};};
   for(size_t i=1;i<=a.at;++i){auto p=pt(i-1),q=pt(i);auto pen=CreatePen(PS_SOLID,3,a.plot(i)>=a.plot(i-1)?green:red);auto old=SelectObject(d,pen);MoveToEx(d,p.x,p.y,nullptr);LineTo(d,q.x,q.y);SelectObject(d,old);DeleteObject(pen);}auto p=pt(a.at);oracle::fill(d,p.x-3,p.y-3,7,7,pink);
   label(d,681,150,L"REPLAY ROSTER",pink);
   for(int i=0;i<3;++i){const int y=185+i*40;oracle::fill(d,680,y,151,1,i==a.symbol?green:white);oracle::fill(d,680,y+31,151,1,i==a.symbol?green:white);label(d,692,y+7,sym[i],i==a.symbol?green:white);}
   label(d,681,315,L"VTI/BND: BASE 100",white);
   label(d,42,407,w("Portfolio max drawdown  "+fmt(a.marks[a.at].worst)+"%"),yellow);
   oracle::fill(d,680,396,151,1,yellow);oracle::fill(d,680,427,151,1,yellow);label(d,692,403,L"Step +1 month",yellow);
  }else if(!a.fields.empty()){
   for(size_t i=0;i<a.fields.size();++i)label(d,32,94+static_cast<int>(i)*32,a.fields[i].label,white);
  }else if(!a.body.empty()){
   auto saved=SaveDC(d);IntersectClipRect(d,32,89,846,332);
   block(d,{34,92-a.scroll,842,20000},a.body,white);RestoreDC(d,saved);
   label(d,34,332,L"Mouse wheel scrolls the report",yellow);
  }
 }
 if(!a.boot&&(!a.headline||elapsed>=10000)){
  const auto end=std::min(a.buttons.size(),a.offset+a.page());for(size_t i=a.offset;i<end;++i){const int n=static_cast<int>(i-a.offset),y=a.base()+32*(a.dressing?n/2:n);const int x=a.headline?300:a.dressing?34+410*(n%2):34;const int width=a.headline?280:a.dressing?400:810;auto color=a.buttons[i].color;
   oracle::fill(d,x,y,width,1,color);oracle::fill(d,x,y+28,width,1,color);oracle::fill(d,x,y,1,28,color);oracle::fill(d,x+width-1,y,1,28,color);
   if(a.headline)center(d,y+5,a.buttons[i].name,color);else label(d,x+11,y+5,a.buttons[i].name,color);
  }
  if(a.buttons.size()>a.page()){label(d,36,578,L"[ previous ]   [ next ]    PageUp / PageDown",yellow);}
 }
 if(!a.boot){oracle::fill(d,711,12,139,1,yellow);oracle::fill(d,711,39,139,1,yellow);label(d,718,17,a.full?L"Window / F11":L"Fullscreen F11",yellow);}
 if(!a.error.empty())block(d,a.fields.empty()?RECT{34,595,850,622}:RECT{34,74,850,92},a.error,red);
 SelectObject(d,prev);DeleteObject(font);
}
LRESULT CALLBACK window(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_NCCREATE){auto c=reinterpret_cast<CREATESTRUCTW*>(lp);auto a=static_cast<App*>(c->lpCreateParams);a->h=h;SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(a));}
 auto a=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(!a)return DefWindowProcW(h,msg,wp,lp);
 switch(msg){
 case WM_SIZE:a->position_edits();a->update();return 0;
 case WM_GETMINMAXINFO:{auto m=reinterpret_cast<MINMAXINFO*>(lp);m->ptMinTrackSize={580,450};return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;auto d=BeginPaint(h,&ps);auto mem=CreateCompatibleDC(d);auto img=CreateCompatibleBitmap(d,880,622);if(mem&&img){auto old=SelectObject(mem,img);paint(mem,*a);RECT client{};GetClientRect(h,&client);FillRect(d,&client,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));const auto v=view(h);SetStretchBltMode(d,COLORONCOLOR);StretchBlt(d,v.x,v.y,v.w,v.h,mem,0,0,canvasW,canvasH,SRCCOPY);SelectObject(mem,old);}else paint(d,*a);if(img)DeleteObject(img);if(mem)DeleteDC(mem);EndPaint(h,&ps);return 0;}
 case WM_TIMER:{auto now=GetTickCount64();if(a->boot&&now-a->start>=9000){try{a->front();a->boot=false;}catch(const std::exception& e){a->boot=false;a->error=w(e.what());}}
  if((a->chart||(a->dashboard&&a->playerTab==1))&&a->play&&now-a->last>=230){a->last=now;if(a->at+1<a->marks.size())++a->at;else a->play=false;}
  if(a->task.valid()&&a->task.wait_for(std::chrono::seconds(0))==std::future_status::ready){try{a->show(a->taskTitle,a->task.get(),[a]{a->markets();});a->update();}catch(const std::exception& e){a->show(L"DATA UNAVAILABLE",e.what(),[a]{a->markets();});a->update();}}
  if(a->boot||(a->headline&&now-a->start<10200)||a->chart||(a->dashboard&&a->playerTab==1&&a->play))a->update();return 0;}
 case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:{auto dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,white);SetBkColor(dc,black);return reinterpret_cast<LRESULT>(GetStockObject(BLACK_BRUSH));}
 case WM_MOUSEWHEEL:if(!a->body.empty()){a->scroll=std::clamp(a->scroll-(static_cast<short>(HIWORD(wp))>0?60:-60),0,std::max(0,static_cast<int>(a->body.size())*2-180));a->update();}return 0;
 case WM_KEYDOWN:
 case WM_LBUTTONDOWN:{if(a->boot||a->task.valid()||(a->headline&&GetTickCount64()-a->start<10000))return 0;
  auto flip=[&](bool next){if(next){if(a->offset+a->page()<a->buttons.size())a->offset+=a->page();}else{a->offset=a->offset>=a->page()?a->offset-a->page():0;}a->update();};
  if(msg==WM_KEYDOWN){if(wp==VK_F11){a->fullscreen();return 0;}if(wp==VK_NEXT||wp==VK_PRIOR){flip(wp==VK_NEXT);return 0;}if(wp>=L'1'&&wp<=L'9'&&a->fields.empty()){a->action(a->offset+wp-L'1');return 0;}return 0;}
  const auto v=view(h);const int px=static_cast<short>(LOWORD(lp)),py=static_cast<short>(HIWORD(lp));if(px<v.x||py<v.y||px>=v.x+v.w||py>=v.y+v.h)return 0;
  const int x=(px-v.x)*canvasW/v.w,y=(py-v.y)*canvasH/v.h;
  if(x>=711&&y>=11&&y<=40){a->fullscreen();return 0;}
  if(a->dashboard&&a->playerTab==1&&!a->marks.empty()&&x>=290&&x<=815&&y>=163&&y<=290){a->at=static_cast<size_t>(std::llround((x-290)*static_cast<double>(a->marks.size()-1)/525.0));a->play=false;a->update();return 0;}
  if(a->chart){
   if(x>=680&&x<=831&&y>=185&&y<305&&(y-185)%40<=31){a->symbol=(y-185)/40;a->update();return 0;}
   if(x>=680&&x<=831&&y>=396&&y<=427){a->play=false;if(a->at+1<a->marks.size())++a->at;a->update();return 0;}
   if(y>=163&&y<=386&&x>=58&&x<=652){a->at=static_cast<size_t>(std::llround((x-58)*static_cast<double>(a->marks.size()-1)/594.0));a->play=false;a->update();return 0;}
  }
  if(y>=576&&y<=598&&x<270&&a->buttons.size()>a->page()){flip(x>=164);return 0;}
  const int rel=y-a->base();if(a->dressing){if(rel>=0&&rel/32<8&&rel%32<29&&x>=34&&x<844&&(x-34)%410<400)a->action(static_cast<size_t>(2*(rel/32)+(x-34)/410));return 0;}if(x>=(a->headline?300:34)&&x<(a->headline?580:844)&&rel>=0&&rel%32<29&&static_cast<size_t>(rel/32)<a->page())a->action(a->offset+static_cast<size_t>(rel/32));return 0;}
 case WM_CLOSE:if(a->task.valid())return 0;DestroyWindow(h);return 0;
 case WM_DESTROY:KillTimer(h,1);PostQuitMessage(0);return 0;
 }return DefWindowProcW(h,msg,wp,lp);
}
int run(){
 const auto instance=GetModuleHandleW(nullptr);App a;
 std::array<wchar_t,32768> buf{};auto n=GetModuleFileNameW(nullptr,buf.data(),static_cast<DWORD>(buf.size()));if(!n||n>=buf.size())fail("Could not locate PROLÉGO files.");
 auto home=fs::path(buf.data()).parent_path();if(home.parent_path().filename()==L"bin")home=home.parent_path().parent_path();fs::current_path(home);a.data=home/"real_fund_data.csv";
 WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=window;cls.lpszClassName=L"ProlegoGraphic";cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));if(!RegisterClassW(&cls))fail("Could not register game window.");
 constexpr DWORD flags=WS_OVERLAPPEDWINDOW;RECT r{0,0,880,622};AdjustWindowRect(&r,flags,FALSE);a.start=GetTickCount64();
 const auto h=CreateWindowExW(0,cls.lpszClassName,L"PROL\u00c9GO.",flags,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,&a);if(!h)fail("Could not open game window.");if(!SetTimer(h,1,80,nullptr))fail("Could not start boot timer.");ShowWindow(h,SW_SHOW);
 MSG m;BOOL ok;while((ok=GetMessageW(&m,nullptr,0,0))>0){if((m.hwnd==h||IsChild(h,m.hwnd))&&(m.message==WM_KEYDOWN&&m.wParam==VK_F11||m.message==WM_SYSKEYDOWN&&m.wParam==VK_RETURN&&(m.lParam&(1LL<<29)))){a.fullscreen();continue;}if(m.message==WM_KEYDOWN&&m.wParam==VK_RETURN&&IsChild(h,m.hwnd)&&!a.edits.empty()){a.action(0);continue;}TranslateMessage(&m);DispatchMessageW(&m);}return ok<0?1:0;
}
#endif
}
