#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#ifndef _WIN32
#include <unistd.h>
#endif
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <functional>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
namespace fs=std::filesystem;
using S=std::string;
using Args=std::vector<S>;
using N=long double;
constexpr N MAX=1e12L;
struct Row { S date; N stock,bond; };
struct Fund { N cash=0, shares=0, nav=100, apy=4.5L, flows=0; int day=0; S name, strategy, kind, account; int horizon=0; N allocation=60, initial=0; };
[[noreturn]] void fail(const S& s){throw std::runtime_error(s);}
S fmt(N a,int decimals=2){std::ostringstream o;o<<std::fixed<<std::setprecision(decimals)<<a;return o.str();}
N number(const S& s,N lo,N hi){std::size_t i=0; N x=0;
  if(s.empty() || s.find_first_not_of("0123456789.-+eE")!=S::npos)fail("Invalid number: "+s);
  try{x=std::stold(s,&i);}catch(...){fail("Invalid number: "+s);}
  if(i!=s.size() || !std::isfinite(x) || x<lo || x>hi)fail("Number out of range: "+s);
  return x;
}
int integer(const S& s,int lo,int hi){if(s.empty()||s.find_first_not_of("0123456789")!=S::npos)fail("Expected a whole number: "+s);return static_cast<int>(number(s,lo,hi));}
N money(const S& s){if(s.find_first_not_of("0123456789.")!=S::npos)fail("Use a positive dollar amount with up to two decimal places.");const auto pos=s.find('.');if(pos!=S::npos && s.size()-pos-1>2)fail("Use at most two decimal places.");return std::round(number(s,.01L,MAX)*100)/100;}
Args split(const S& line){std::istringstream in(line);Args a;S s;while(in>>s)a.push_back(s);return a;}
S join(const Args& a){S s;for(const auto& x:a){if(!s.empty())s+=' ';s+=x;}return s;}
void count(const Args& a,std::size_t min,std::size_t max){if(a.size()<min||a.size()>max)fail("Wrong number of arguments; see help.");}
struct Lock { fs::path path; explicit Lock(const fs::path& ledger):path(ledger){path+=".lock";if(!fs::create_directory(path))fail("Ledger is locked. Close other sessions; see README for stale locks.");} ~Lock(){std::error_code e;fs::remove(path,e);} Lock(const Lock&)=delete; Lock& operator=(const Lock&)=delete; };
void save(const fs::path& file,const std::vector<S>& journal){auto temp=file;temp+=".pending";if(fs::exists(temp))fail("Pending file already exists; see README for recovery.");
  {std::ofstream out(temp);out<<(journal.front().rfind("profile-init ",0)==0?"PROLEGO-2\n":"PAPERFUND-1\n");for(const auto& line:journal)out<<line<<'\n';out.close();if(!out)fail("Could not write pending ledger; ledger not replaced.");}
#ifdef _WIN32
  if(!MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))fail("Could not replace ledger; original and pending file retained.");
#else
  fs::rename(temp,file);
#endif
}
S encode(const S& text){ S out; const S digits="0123456789abcdef"; for(unsigned char c:text){out+=digits[c>>4];out+=digits[c&15];} return out; }
S decode(const S& text){ S out; const S digits="0123456789abcdef"; if(text.size()%2)fail("Invalid profile text."); for(std::size_t i=0;i<text.size();i+=2){auto a=digits.find(text[i]),b=digits.find(text[i+1]);if(a==S::npos||b==S::npos||a*16+b<32||a*16+b==127)fail("Invalid profile text.");out+=static_cast<char>(a*16+b);}return out; }
void apply(Fund& f,const Args& a,bool first){if(a.empty())fail("Empty transaction");const S& c=a[0];
  if(first && c=="profile-init"){
    count(a,8,9); if(a.size()==9){f.account=a[8];if(f.account!="1"&&f.account!="2"&&f.account!="3")fail("Invalid account type.");} f.initial=f.cash=f.flows=money(a[1]); f.apy=number(a[2],0,25);
    f.name=decode(a[3]);f.kind=a[4];f.horizon=integer(a[5],1,600);f.allocation=number(a[6],0,100);f.strategy=decode(a[7]);
    if(f.name.empty()||(f.kind!="yield"&&f.kind!="etf"))fail("Invalid profile.");
  }
  else if(first){if(c!="init")fail("Ledger must start with init.");count(a,1,3);f.cash=a.size()>=2?money(a[1]):10000; f.flows=f.cash;f.apy=a.size()==3?number(a[2],0,25):4.5L;}
  else if(c=="deposit"||c=="withdraw"||c=="buy"){count(a,2,2);N x=money(a[1]);
    if(c!="deposit" && x>f.cash+.00000001L)fail("Insufficient idle paper cash.");
    if(c=="buy"){f.shares+=x/f.nav; f.cash-=x;}else{if(c=="withdraw")x=-x;f.cash+=x;f.flows+=x;}}
  else if(c=="sell"){count(a,2,2);N x=a[1]=="all"?f.shares:number(a[1],.000000001L,MAX);if(x<=0||x>f.shares)fail("Insufficient paper shares (use sell all for the exact balance).");f.shares-=x;f.cash+=x*f.nav;}
  else if(c=="advance"){count(a,2,2);const int days=integer(a[1],1,36500);if(f.day>365000-days)fail("Simulation day limit exceeded.");f.nav*=std::pow(1+f.apy/100,static_cast<N>(days)/365);f.day+=days;}
  else if(c=="set-apy"){count(a,2,2);f.apy=number(a[1],0,25);}
  else fail("Not a ledger command: "+c);
  const N equity=f.cash+f.shares*f.nav;if(!std::isfinite(equity)||equity>MAX||f.nav>MAX||std::abs(f.flows)>MAX)fail("Simulation balance limit exceeded.");if(f.cash<0)f.cash=0;
}
struct Ledger { Fund f; std::vector<S> journal; };
Ledger load(const fs::path& path){std::ifstream in(path);S s;if(!std::getline(in,s)||(s!="PAPERFUND-1"&&s!="PROLEGO-2"))fail("No valid ledger at "+path.string()+"; use init only for a new ledger.");Ledger l;
  while(std::getline(in,s)){if(l.journal.size()>=100000||s.size()>512)fail("Ledger exceeds size limit.");apply(l.f,split(s),l.journal.empty());l.journal.push_back(s);}
  if(!in.eof()||l.journal.empty())fail("Ledger is incomplete or unreadable.");return l;
}
void status(const Fund& f){const N equity=f.cash+f.shares*f.nav;
  std::cout<<"Simulation day "<<f.day<<" | "<<fmt(f.apy)<<"% simulated APY\nCash $"<<fmt(f.cash)<<" | "<<fmt(f.shares,9)<<" shares @ $"<<fmt(f.nav,6)<<" NAV\nFund value $"<<fmt(f.shares*f.nav)<<" | Equity $"<<fmt(equity)<<" | Net contributions $"<<fmt(f.flows)<<" | Paper P/L $"<<fmt(equity-f.flows)<<'\n';
}
std::vector<Row> read_prices(const fs::path& path){std::ifstream in(path);S s;auto strip=[](S& x){if(!x.empty()&&x.back()=='\r')x.pop_back();};
  if(!std::getline(in,s))fail("Cannot open ETF CSV: "+path.string());strip(s);if(s!="Date,VTIAdjClose,BNDAdjClose")fail("Expected CSV header Date,VTIAdjClose,BNDAdjClose.");
  std::vector<Row> rows;int previous=-1;
  while(std::getline(in,s)){strip(s); const auto a=s.find(','),b=s.find(',',a==S::npos?0:a+1);if(a!=10||b==S::npos)fail("Malformed ETF row.");const S d=s.substr(0,10);if(d[4]!='-'||d[7]!='-')fail("Expected YYYY-MM-DD.");const int y=integer(d.substr(0,4),1900,2200),m=integer(d.substr(5,2),1,12);
    const int caps[]={31,28,31,30,31,30,31,31,30,31,30,31};const bool leap=(y%4==0&&(y%100!=0||y%400==0));integer(d.substr(8,2),1,caps[m-1]+(m==2&&leap));
    const int month=12*y+m;if(previous!=-1&&month!=previous+1)fail("CSV must have one observation per consecutive month, in order.");previous=month;
    rows.push_back({d,number(s.substr(a+1,b-a-1),.000001L,MAX),number(s.substr(b+1),.000001L,MAX)});
  } if(!in.eof()||rows.size()<2)fail("Need at least two complete observations.");return rows;
}
struct Marks { N mix, drift, drawdown, worst; };
std::vector<Marks> simulate(const std::vector<Row>& rows,N initial,N wt){N mix=initial,peak=initial,worst=0;std::vector<Marks> v{{initial,initial,0,0}};
  for(std::size_t i=1;i<rows.size();++i){mix*=wt*rows[i].stock/rows[i-1].stock+(1-wt)*rows[i].bond/rows[i-1].bond;const N drift=initial*(wt*rows[i].stock/rows[0].stock+(1-wt)*rows[i].bond/rows[0].bond);
    if(!std::isfinite(mix)||!std::isfinite(drift)||mix<=0||drift<=0)fail("Backtest outside numerical limits.");peak=std::max(peak,mix);const N d=100*(1-mix/peak);worst=std::max(worst,d);v.push_back({mix,drift,d,worst});}return v;
}
void backtest(const Args& a,const fs::path& data){count(a,1,3);const N initial=a.size()>1?money(a[1]):2500, w=a.size()>2?number(a[2],0,100)/100:.6L;
  const auto rows=read_prices(data);const auto v=simulate(rows,initial,w);const auto end=v.back();
  std::cout<<"Historical simulation: "<<rows.front().date<<" to "<<rows.back().date<<" | VTI "<<fmt(100*w)<<"% / BND "<<fmt(100*(1-w))<<"%\n";
  if(a[0]=="replay"){N top=0;for(const auto& x:v)top=std::max(top,x.mix);for(std::size_t i=0;i<v.size();++i){const auto q=v[i];const auto bars=static_cast<std::size_t>(std::round(30*q.mix/top));std::cout<<rows[i].date<<"  "<<std::setw(12)<<fmt(q.mix)<<"  DD "<<std::setw(6)<<fmt(q.drawdown)<<"%  "<<S(bars,'#')<<'\n';}}
  std::cout<<"Monthly rebalanced $"<<fmt(end.mix)<<" | Paper P/L $"<<fmt(end.mix-initial)<<" | Max month-end drawdown "<<fmt(end.worst)<<"%\n"<<"Buy and hold $"<<fmt(end.drift)<<" | No fees, taxes or cash flows; adjusted closes, fractional holdings.\n";
}
struct Terminal {
  bool color=false;
#ifdef _WIN32
  HANDLE out=GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD mode=0; UINT cp=0;
  bool console=false;
  Terminal(){console=GetConsoleMode(out,&mode)!=0;
    if(console){cp=GetConsoleOutputCP();SetConsoleOutputCP(CP_UTF8);}
    color=console&&GetEnvironmentVariableW(L"NO_COLOR",nullptr,0)==0&&SetConsoleMode(out,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING)!=0;
  }
  ~Terminal(){if(console){std::cout.flush();SetConsoleMode(out,mode);if(cp)SetConsoleOutputCP(cp);}}
#else
  Terminal(){const char* term=std::getenv("TERM");color=isatty(STDOUT_FILENO)&&term&&S(term)!="dumb"&&std::getenv("NO_COLOR")==nullptr;}
#endif
};
Terminal* display=nullptr;
const char* style(const char* ansi){return display&&display->color?ansi:"";}
void banner(){
  const auto white=style("\x1b[97m"), pink=style("\x1b[38;2;255;105;180m"), normal=style("\x1b[0m");
  std::cout<<white<<R"(
                             /
 ###   ###    ###   #      #####   ###    ###
 #  #  #  #  #   #  #      #      #      #   #
 ###   ###   #   #  #      ####   # ###  #   #
 #     # #   #   #  #      #      #   #  #   #
 #     #  #   ###   #####  #####   ###    ### )"<<pink<<"."<<normal<<'\n';
  std::cout<<white<<u8" PROLÉGO"<<pink<<"."<<normal<<"  |  Owned and published by "<<white<<"VIRGIL"<<pink<<"."<<normal<<'\n'
    <<" +----------------------------------------------------------+\n"
    <<" |  PAPER FUND SIMULATOR  /  HISTORICAL ETF REPLAY           |\n"
    <<" |  Offline. No real money, live quotes, or orders.          |\n"
    <<" +----------------------------------------------------------+\n";
}
const char* HELP=R"(
Launch: prolego                     Choose or create a workspace profile
Usage:  prolego [--ledger PATH] [--data PATH] COMMAND

  GET STARTED
    help                            Show this command library
    init [CASH [APY_PERCENT]]        Create a custom ledger (10000 at 4.5%)
    shell                           Open without automatically creating a ledger
    selftest                        Check calculation reference values

  PAPER FUND
    profile                         View saved paper-investing preferences
    status                          View NAV, cash, shares, equity and P/L
    deposit DOLLARS                 Add paper cash
    withdraw DOLLARS                Remove idle paper cash only
    buy DOLLARS                     Buy simulated shares
    sell SHARES|all                 Redeem simulated shares
    advance DAYS                    Advance the simulated clock
    set-apy APY_PERCENT             Set APY (0 to 25) for future days
    history [COUNT]                 View recent transactions (default 15)

  HISTORICAL ETF LAB & COACH
    backtest [CASH [STOCK_PCT]]      Compare monthly rebalance vs buy-and-hold
    replay [CASH [STOCK_PCT]]        Chart monthly portfolio values and drawdown
    coach [start|yield|risk|status]   Read-only, rule-based explanations
    coach prompt                    Print a tutoring prompt for an external AI
    exit / quit                     Leave the interactive terminal

Default ledger: paper_fund.ledger in the working folder.
Default ETF CSV: real_fund_data.csv beside the executable.
)";
void coach(const Args& a,const fs::path& file){count(a,1,2);const S topic=a.size()==1?"start":a[1];
  if(topic=="start")std::cout<<"Try init 10000 4.5, buy 5000, advance 30, then status. Compare with backtest 2500 60. These are separate simulations.\n";
  else if(topic=="yield")std::cout<<"APY is the effective annual rate. NAV multiplies by (1 + APY/100)^(days/365) even with no shares; idle cash earns nothing. A fixed simulated APY is not a forecast.\n";
  else if(topic=="risk")std::cout<<"A drawdown compares a balance with its previous high. Monthly rebalancing resets weights before the next month, while buy-and-hold lets them drift. Month-end data cannot see intramonth losses.\n";
  else if(topic=="status"){const auto f=load(file).f;status(f);std::cout<<(f.shares==0?"No fund shares: advancing time changes NAV, not equity.\n":"Only fund shares earn the simulated yield. Deposits and withdrawals are excluded from paper P/L.\n");}
  else if(topic=="prompt")std::cout<<"Act as an educational paper-fund tutor. Explain effective APY, NAV and 60/40 monthly rebalancing step by step. Use a clearly labeled hypothetical example and quiz me on a hand calculation. Do not recommend real trades or request credentials.\n";
  else fail("Coach topics: start, yield, risk, status, prompt.");
}
void selftest(){Fund f;apply(f,{"init"},true);apply(f,{"buy","5000"},false);apply(f,{"advance","365"},false);if(std::abs(f.nav-104.5L)>1e-10L)fail("APY test failed");apply(f,{"sell","all"},false);if(std::abs(f.cash-10225)>1e-8L)fail("Cash test failed");
  const auto v=simulate({{"a",100,100},{"b",110,100},{"c",99,105},{"d",118.8L,105}},100,.6L);
  if(std::abs(v[2].mix-101.76L)>1e-8L||std::abs(v.back().mix-113.9712L)>1e-8L||std::abs(v.back().worst-4)>1e-8L||std::abs(v.back().drift-113.28L)>1e-8L)fail("Backtest test failed");std::cout<<"PASS: effective APY, closing cash, March balance, ending balance, drawdown, buy-and-hold.\n";
}
const char* account_label(const S& k){return k=="1"?"Individual Brokerage":k=="2"?"Small Organizational Brokerage":k=="3"?"Large Organizational Account":"Legacy paper profile";}
void cue(const char* color,const S& msg){std::cout<<style(color)<<msg<<style("\x1b[0m")<<'\n';}
void show_profile(const Fund& f){
  if(f.name.empty()){std::cout<<"This ledger has no onboarding profile. Launch with --ledger NEW_PATH to create one.\n";return;}
  std::cout<<"Local paper profile: "<<f.name<<" | Account: "<<account_label(f.account)<<" | Track: "<<f.kind<<" | Goal horizon: "<<f.horizon<<" months\n"
    <<"Starting paper cash $"<<fmt(f.initial)<<" | ETF stock allocation "<<fmt(f.allocation)<<"%\n"
    <<"Strategy notes: "<<f.strategy<<"\nHorizon is a planning note, not a payout or forecast.\n";
}
S answer(const S& prompt,const S& fallback,std::size_t max){
  for(;;){std::cout<<prompt<<" ["<<fallback<<"]: "<<std::flush;S line;if(!std::getline(std::cin,line)||line==":cancel")fail("Setup canceled; no ledger created.");
    if(line.empty())return fallback;
    if(line.size()<=max&&std::none_of(line.begin(),line.end(),[](unsigned char c){return c<32||c==127;}))return line;
    std::cout<<"Please enter a shorter answer without control characters.\n";
  }
}
template<class F> S checked(const S& prompt,const S& fallback,F validate){for(;;){auto v=answer(prompt,fallback,25);try{validate(v);return v;}catch(const std::exception& e){std::cout<<e.what()<<'\n';}}}
template<class F> S preset(const S& prompt,const S& fallback,Args options,F validate){
  for(;;){std::cout<<"\n+-- "<<prompt<<" --+\n";for(std::size_t i=0;i<options.size();++i)std::cout<<"  "<<i+1<<") "<<options[i]<<'\n';
    const auto custom=std::to_string(options.size()+1);std::cout<<"  "<<custom<<") Custom\n";
    S value=answer("Select preset or type a value (prefix = to force a literal)",fallback,25);
    try{if(value==custom)value=answer("Custom value",fallback,25);else if(value[0]=='=')value.erase(0,1);else for(std::size_t i=0;i<options.size();++i)if(value==std::to_string(i+1)){value=options[i];break;}
      validate(value);return value;}catch(const std::exception& e){std::cout<<e.what()<<'\n';}
  }
}
void setup(const fs::path& path,bool chooseAccount=false){
  std::cout<<"First-run setup: a local paper profile only. Use a nickname, no personal or bank details.\nPress Enter for defaults, or type :cancel to leave without saving.\n";
  S account; if(chooseAccount){cue("\x1b[94m","[ACCOUNT TYPE] Local simulation only; every type can use all tools.");
    std::cout<<"1. Individual Brokerage Account\n2. Small Organizational Brokerage Account\n3. Large Organizational Account\n";
    account=checked("Choose account type","1",[](const S& x){if(x!="1"&&x!="2"&&x!="3")fail("Choose 1, 2 or 3.");});}
  const auto name=answer("Nickname","Learner",30);
  const auto choice=checked("Fund: 1) simulated yield, 2) historical VTI/BND","1",[](const S& x){if(x!="1"&&x!="2")fail("Enter 1 or 2.");});
  std::cout<<"Strategy: 1) Learn the basics  2) Compare allocations  3) Study compounding  4) Custom\n";
  auto notes=answer("Strategy choice or your own notes", "Learn with paper money",100);
  if(notes=="1")notes="Learn the basics";else if(notes=="2")notes="Compare allocations";else if(notes=="3")notes="Study compounding";else if(notes=="4")notes=answer("Custom notes","Learn with paper money",100);
  const auto months=preset("Goal horizon (months)","12",{"6","12","60"},[](const S& x){integer(x,1,600);});
  const auto cash=preset("Starting paper dollars","10000",{"1000","10000","100000"},[](const S& x){money(x);});
  const auto apy=choice=="1"?preset("Simulated APY percent, not a quote","4.5",{"0","3","4.5"},[](const S& x){number(x,0,25);}):"4.5";
  const auto wt=choice=="2"?preset("Stock allocation percent (rest is bonds)","60",{"20","60","80"},[](const S& x){number(x,0,100);}):"60";
  std::cout<<"Review: "<<name<<", "<<(choice=="1"?"simulated yield":"historical VTI/BND")<<", $"<<cash<<", "<<months<<" months\n";
  if(answer("Save this paper profile? (yes/no)","yes",3)!="yes")fail("Setup canceled; no ledger created.");
  Args args={"profile-init",cash,apy,encode(name),choice=="1"?"yield":"etf",months,wt,encode(notes)};
  if(!account.empty())args.push_back(account);
  Fund f;apply(f,args,true);Lock lock(path);if(fs::exists(path))fail("Ledger appeared during setup; no changes made.");save(path,{join(args)});
  cue("\x1b[92m","[READY] Local profile created. No paper shares purchased.");
}
void dispatch(Args a,const fs::path& ledger,const fs::path& data){if(a.empty())return;const S& c=a[0];
  if(c=="help"||c=="--help"||c=="-h"){count(a,1,1);banner();std::cout<<HELP;return;}
  if(c=="coach"){coach(a,ledger);return;}
  if(c=="profile"){count(a,1,1);show_profile(load(ledger).f);return;}
  if(c=="backtest"||c=="replay"){
    if(a.size()==1&&fs::exists(ledger)){const auto f=load(ledger).f;if(f.kind=="etf"){a.push_back(fmt(f.initial));a.push_back(fmt(f.allocation,10));}}
    backtest(a,data);return;
  }
  if(c=="selftest"){count(a,1,1);selftest();return;}
  if(c=="status"){count(a,1,1);status(load(ledger).f);return;}
  if(c=="history"){count(a,1,2);const auto limit=static_cast<std::size_t>(a.size()==2?integer(a[1],1,100000):15);const auto l=load(ledger);const auto n=l.journal.size();for(auto i=n-std::min(limit,n);i<n;++i)std::cout<<i+1<<" | "<<(l.journal[i].rfind("profile-init ",0)==0?"created local paper profile":l.journal[i])<<'\n';return;}
  if(c!="init"&&c!="buy"&&c!="sell"&&c!="deposit"&&c!="withdraw"&&c!="advance"&&c!="set-apy")fail("Unknown command; run help.");
  Lock lock(ledger);Ledger l;
  if(c=="init"){if(fs::exists(ledger))fail("Ledger already exists. Use --ledger NEW_PATH for a separate fund.");}else l=load(ledger);
  if(l.journal.size()>=100000||join(a).size()>250)fail("Ledger or transaction exceeds size limit.");
  apply(l.f,a,c=="init");l.journal.push_back(join(a));save(ledger,l.journal);status(l.f);
}
#include "lab.hpp"
#include "cashflow.hpp"
#include "market.hpp"
#include "oracle.hpp"
#include "investor.hpp"
#include "workspace.hpp"
#if defined(PROLEGO_GUI)
#include "graphic.hpp"
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){try{return graphic::run();}catch(const std::exception& e){MessageBoxW(nullptr,graphic::w(e.what()).c_str(),L"PROLÉGO. / STOP",MB_OK|MB_ICONERROR);return 1;}}
#else
#include "game.hpp"
int main(int argc,char** argv){try{
  fs::path ledger="paper_fund.ledger",exe=fs::absolute(argv[0]);
#ifdef _WIN32
  std::array<wchar_t,32768> image{};const auto len=GetModuleFileNameW(nullptr,image.data(),static_cast<DWORD>(image.size()));if(len&&len<image.size())exe=fs::path(image.data());
#endif
  fs::path data=exe.parent_path()/"real_fund_data.csv";int i=1;bool explicitLedger=false;
  while(i<argc&&(S(argv[i])=="--ledger"||S(argv[i])=="--data")){const S option=argv[i++];if(i==argc)fail("Missing path after "+option);if(option=="--ledger"){explicitLedger=true;ledger=argv[i++];}else data=argv[i++];}
  Terminal term;display=&term;
  Args a;while(i<argc)a.emplace_back(argv[i++]);const bool launch=a.empty(); if((launch&&!explicitLedger)||a==Args{"game"}||a==Args{"terminal"}){if(a==Args{"game"}||(launch&&game::interactive()))game::run(data);else workspace::run(data);return 0;}
  if(launch||a[0]=="shell"){if(!launch)count(a,1,1);banner();
    if(launch){
      if(!fs::exists(ledger))setup(ledger);
      status(load(ledger).f);
    }
    std::cout<<"\n QUICK START: profile | status | backtest | replay | coach | help | exit\n\n";
    S line;while(std::cout<<"prolego> "&&std::getline(std::cin,line)){auto words=split(line);if(words==Args{"exit"}||words==Args{"quit"})break;try{dispatch(words,ledger,data);}catch(const std::exception& x){std::cerr<<"Error: "<<x.what()<<'\n';}}}
  else if(a==Args{"rates-test"})market::test();else if(a==Args{"fx"})market::fx();else if(a==Args{"watch"})market::watch();else if(!a.empty()&&a[0]=="rates")market::run(a);else if(a==Args{"oracle"})oracle::run(data);else if(a==Args{"cashflow"})cashflow::run();else if(a==Args{"cashflow-test"})cashflow::test();else dispatch(a,ledger,data);return 0;
}catch(const std::exception& x){std::cerr<<"Error: "<<x.what()<<'\n';return 1;}}

#endif
