// Workspace UI. Included after the ledger and backtest engine in main.cpp.
namespace workspace {
const fs::path root="prolego_profiles";
S id(S value){
  if(value.empty()||value.size()>40||value.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-_")!=S::npos)
    fail("Use 1-40 lowercase letters, digits, hyphens or underscores for an ID.");
  return value;
}
std::vector<S> list(const fs::path& folder,const S& ext){
  std::vector<S> names;if(!fs::exists(folder))return names;
  for(const auto& e:fs::directory_iterator(folder))
    if(e.is_regular_file()&&e.path().extension()==ext)names.push_back(e.path().stem().string());
  std::sort(names.begin(),names.end());return names;
}
void listing(const S& title,const std::vector<S>& names){
  std::cout<<"\n+-- "<<title<<" ["<<names.size()<<"] --+\n";
  if(names.empty())std::cout<<"  (none yet)\n";
  for(std::size_t i=0;i<names.size();++i)std::cout<<"  "<<std::setw(3)<<i+1<<"  "<<names[i]<<'\n';
}
struct Session {
  fs::path home,primary,active;
  S label,portfolio="main";
  void select(const S& name){
    const auto p=root/("profile-"+id(name));
    const auto ledger=p/"main.ledger"; (void)load(ledger);
    home=p;primary=active=ledger;label=name;portfolio="main";
  }
  void legacy(){(void)load("paper_fund.ledger");home=root/"legacy-workspace";primary=active="paper_fund.ledger";label="legacy";portfolio="main";}
};
std::vector<S> profiles(){
  std::vector<S> out;if(!fs::exists(root))return out;
  for(const auto& e:fs::directory_iterator(root)){
    const S n=e.path().filename().string();
    if(n.rfind("profile-",0)==0&&e.is_directory()&&fs::is_regular_file(e.path()/"main.ledger"))out.push_back(n.substr(8));
  }
  std::sort(out.begin(),out.end());return out;
}
bool choose(Session& s){
  while(true){
    auto names=profiles();const bool old=fs::is_regular_file("paper_fund.ledger");
    if(old)names.push_back("legacy (previous version)");
    listing("SELECT PROFILE",names);
    std::cout<<"  N    Create profile\n  Q    Exit\n\nSelect [number / N / Q]: "<<std::flush;
    S line;if(!std::getline(std::cin,line)||line=="q"||line=="Q")return false;
    try{
      if(line=="n"||line=="N"){
        std::cout<<"New profile ID (for example: practice): "<<std::flush;
        if(!std::getline(std::cin,line)||line==":cancel")continue;
        const auto name=id(line);const auto folder=root/("profile-"+name);
        if(fs::exists(folder/"main.ledger"))fail("Profile already exists. Select it from the list.");
        fs::create_directories(folder);setup(folder/"main.ledger",true);s.select(name);
        cue("\x1b[94m","Choose a learning module now, or 0 to skip. Reopen any time with investor.");
        try{investor::menu();}catch(const std::exception&){std::cout<<"Returning to workspace.\n";}return true;
      }
      if(names.empty())fail("Choose N to create a profile, or Q to exit.");
      const auto index=static_cast<std::size_t>(integer(line,1,static_cast<int>(names.size()))-1);
      if(old&&index==names.size()-1)s.legacy();else s.select(names[index]);return true;
    }catch(const std::exception& e){std::cout<<"! "<<e.what()<<'\n';if(!std::cin)return false;}
  }
}
const char* menu=R"(
+-- WORKSPACE COMMANDS ----------------------------------------+
  fx                                 Fetch ECB daily euro reference rates
  investor                           Browse investment learning modules
  joint                              Compare with a fictional investor
  helpers                            Open the read-only assistant menu
  rates [refresh]                    View or refresh Treasury yields
  watch                              Show market coverage and feed status
  oracle                             Open the animated Windows dashboard
  cashflow                           Open the paper Cash Flow Lab
  windows                            Open the retro panel selector
  atlas                              List fund lessons
  agent                              Open the offline lesson chat
  profiles                           Switch or create a profile
  portfolio list                     List portfolios in this profile
  portfolio new ID [CASH [APY]]      Create and select a paper ledger
  portfolio use ID                   Select a ledger (main or saved ID)
  profile                            Show profile preferences
  assets                             List saved views
  save KIND ID [CASH [STOCK_PCT]]    Save a view (no ledger changes)
  open ID                            Render a saved view
  KIND: sheet | tool | display | map | chart
  status | help | exit               Inspect, get help or leave
)";
bool command(const Args& a,Session& s,const fs::path& data){
  if(a.empty())return true;
  if(a==Args{"exit"}||a==Args{"quit"})return false;
  if(a==Args{"profiles"})return choose(s);
  if(a==Args{"investor"}){investor::menu();return true;}
  if(a==Args{"joint"}){if(const auto k=load(s.primary).f.account;k=="2"||k=="3")fail("Joint comparison is for an Individual or legacy paper profile.");investor::joint(data);return true;}
  if(a==Args{"helpers"}){
    cue("\x1b[94m","[GUIDE] Choose a local helper. No language model, background trades or ledger edits.");
    std::cout<<"1. Portfolio checkup\n2. Data freshness check\n3. Cash-flow coach\n0. Back\n";
    const auto pick=answer("Helper","0",1);
    if(pick=="1"){
      const auto f=load(s.active).f;
      status(f);
      cue(f.cash>0?"\x1b[92m":"\x1b[93m",f.cash>0?"[READY] You have idle paper cash. Use history to see how the balance changed.":"[CAUTION] No idle paper cash. Fund value is not the same as cash available today.");
    }else if(pick=="2"){
      try{const auto c=market::offline();const auto freshness=market::age(c);cue(freshness=="STALE"?"\x1b[93m":"\x1b[92m","["+freshness+"] Treasury observation: "+c.date+". Use rates refresh to check for updates.");}
      catch(const std::exception&){cue("\x1b[91m","[STOP] No usable local Treasury observation. Try rates refresh when online.");}
      cue("\x1b[94m","[CONCEPT] Published daily yields are not live bond or ETF prices.");
    }else if(pick=="3"){
      cue("\x1b[93m","[CAUTION] A payout settling after a bill is due cannot cover that bill. Compare the interval fund presets.");cashflow::run();
    }else if(pick!="0")fail("Choose 0, 1, 2 or 3.");
    return true;
  }
  if(a[0]=="rates"){market::run(a);return true;}
  if(a==Args{"fx"}){market::fx();return true;}
  if(a==Args{"watch"}){market::watch();return true;}
  if(a==Args{"oracle"}){const auto f=load(s.primary).f;oracle::run(data,f.kind=="etf"?f.initial:2500,f.kind=="etf"?f.allocation:60);return true;}
  if(a==Args{"cashflow"}){cashflow::run();return true;}
  if(a==Args{"atlas"}){lab::atlas();return true;}
  if(a==Args{"agent"}){lab::agent();return true;}
  if(a==Args{"windows"}){
    std::cout<<"\n+-- TERMINAL PANELS --+\n1) Chart / historical replay\n2) Display / current portfolio\n3) Agent chat / fund lessons\n4) Saved views\n5) Custom chart\n6) Cash Flow Lab\n7) Oracle Dashboard\n0) Back\n";
    auto pick=answer("Panel","0",1);
    if(pick=="1")return command({"replay"},s,data);
    if(pick=="2")return command({"status"},s,data);
    if(pick=="3")return command({"agent"},s,data);
    if(pick=="4")return command({"assets"},s,data);
    if(pick=="7")return command({"oracle"},s,data);
    if(pick=="6")return command({"cashflow"},s,data);
    if(pick=="5"){
      auto cash=preset("Paper dollars","2500",{"1000","2500","10000"},[](const S& x){money(x);});
      auto wt=preset("VTI percent","60",{"20","60","80"},[](const S& x){number(x,0,100);});
      return command({"replay",cash,wt},s,data);
    }
    if(pick!="0")fail("Choose a panel from 0 to 7.");
    return true;
  }
  const auto wallets=s.home/"portfolios", views=s.home/"views";
  if(a[0]=="portfolio"){
    count(a,2,5);
    if(a[1]=="list"){count(a,2,2);auto names=list(wallets,".ledger");for(auto& n:names)if(n.rfind("portfolio-",0)==0)n=n.substr(10);names.insert(names.begin(),"main");listing("PAPER PORTFOLIOS",names);std::cout<<"Active: "<<s.portfolio<<'\n';return true;}
    if(a[1]!="new"&&a[1]!="use")fail("Use portfolio list, new or use.");
    count(a,3,a[1]=="new"?5:3);const auto name=id(a[2]);const auto path=name=="main"?s.primary:wallets/("portfolio-"+name+".ledger");
    if(a[1]=="new"){
      if(name=="main")fail("main is the original ledger.");
      fs::create_directories(wallets);Args init{"init"};init.insert(init.end(),a.begin()+3,a.end());dispatch(init,path,data);
    }else (void)load(path);
    s.active=path;s.portfolio=name;std::cout<<"Active portfolio: "<<name<<'\n';return true;
  }
  if(a[0]=="assets"){count(a,1,1);listing("SAVED VIEWS",list(views,".view"));return true;}
  if(a[0]=="save"){
    count(a,3,5);const auto kind=a[1];const auto name=id(a[2]);
    if(kind!="sheet"&&kind!="tool"&&kind!="display"&&kind!="map"&&kind!="chart")fail("Unknown view type. See help.");
    const auto settings=load(s.primary).f;
    const N initial=a.size()>3?money(a[3]):(settings.kind=="etf"?settings.initial:2500);
    const N wt=a.size()>4?number(a[4],0,100):(settings.kind=="etf"?settings.allocation:60);
    fs::create_directories(views);const auto path=views/(name+".view");Lock lock(path);
    if(fs::exists(path))fail("View already exists; choose a new ID.");
    save(path,{kind+" "+fmt(initial)+" "+fmt(wt,10)});
    std::cout<<"Saved "<<kind<<": "<<name<<'\n';return true;
  }
  if(a[0]=="open"){
    count(a,2,2);const auto name=id(a[1]);std::ifstream in(views/(name+".view"));S header,line;
    if(!std::getline(in,header)||header!="PAPERFUND-1"||!std::getline(in,line))fail("No readable saved view: "+name);
    const auto spec=split(line);count(spec,3,3);const auto kind=spec[0];
    std::cout<<"\n+-- "<<kind<<": "<<name<<" --+\n";
    if(kind=="chart"||kind=="tool")backtest({kind=="chart"?"replay":"backtest",spec[1],spec[2]},data);
    else if(kind=="display"){std::cout<<"Active portfolio: "<<s.portfolio<<'\n';status(load(s.active).f);}
    else if(kind=="map"){
      const auto w=number(spec[2],0,100);const auto bars=static_cast<std::size_t>(std::round(w/5));
      std::cout<<"Allocation ["<<S(bars,'S')<<S(20-bars,'B')<<"]\nS: VTI "<<fmt(w)<<"% | B: BND "<<fmt(100-w)<<"%\n";
    }else if(kind=="sheet"){
      const auto rows=read_prices(data);const auto series=simulate(rows,money(spec[1]),number(spec[2],0,100)/100);
      std::cout<<"Date        Rebalanced    Buy & hold    Drawdown\n";
      for(std::size_t i=0;i<rows.size();++i)std::cout<<rows[i].date<<' '<<std::setw(12)<<fmt(series[i].mix)<<' '<<std::setw(13)<<fmt(series[i].drift)<<' '<<std::setw(10)<<fmt(series[i].drawdown)<<"%\n";
    }else fail("Unrecognized saved view type.");return true;
  }
  if(a==Args{"profile"})dispatch(a,s.primary,data);
  else if(a.size()==1&&(a[0]=="backtest"||a[0]=="replay"))dispatch(a,s.primary,data);
  else dispatch(a,s.active,data);
  if(a==Args{"help"})std::cout<<menu;
  return true;
}
void run(const fs::path& data){
  banner();Session session;if(!choose(session))return;cue("\x1b[92m","[READY] Welcome. Type helpers for a guided check or help for commands.");std::cout<<menu;
  S line;while(std::cout<<"prolego["<<session.label<<'/'<<session.portfolio<<"]> "&&std::getline(std::cin,line)){
    try{if(!command(split(line),session,data))break;}catch(const std::exception& e){std::cerr<<style("\x1b[91m")<<"[STOP] "<<style("\x1b[0m")<<e.what()<<'\n';}
  }
}
} // namespace workspace
