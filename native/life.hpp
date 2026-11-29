namespace life {
const wchar_t* institutions[]={L"Pixel Harbor Bank",L"Virgil Community Bank",L"Pink Lantern Savings",L"Copper Bridge Bank",L"North Arcade Bank",L"Paper Valley Savings",L"Mint Circuit Bank",L"Sundial Community Bank",L"Byte Grove Credit Union",L"Clover Crew Credit Union",L"Lantern League Credit Union",L"Pioneer Pixel Credit Union",L"Starboard Mutual Bank",L"Maple Circuit Mutual",L"Arcade Cooperative",L"Paper Harbor Cooperative"};
const wchar_t* teams[]={L"Solo",L"Treasury coach",L"Risk reviewer",L"Compliance guide",L"Treasury + Risk + Compliance"};
const wchar_t* roles[]={L"Independent",L"Organization (practice)",L"Joint brokerage (fictional)",L"Public fund role (practice)"};
struct State{int bank=-1,checking=0,savings=0,limit=0,debt=0,score=0,team=0,role=0,job=0;};
State parse(const S& row){auto a=split(row);count(a,8,9);State c;c.bank=a[0]=="-1"?-1:integer(a[0],0,15);c.checking=integer(a[1],0,10000);c.savings=integer(a[2],0,50000);c.limit=integer(a[3],0,20000);c.debt=integer(a[4],0,c.limit);c.score=integer(a[5],0,850);if(c.score&&c.score<300)fail("Practice score must be 300–850 or 0 for unscored.");c.team=integer(a[6],0,4);c.role=integer(a[7],0,3);if(a.size()==9)c.job=integer(a[8],0,3);return c;}
State read(const fs::path& p){if(!fs::exists(p))return {};std::ifstream f(p);S h,r;if(!std::getline(f,h)||h!="PAPERFUND-1"||!std::getline(f,r))fail("Could not read the fictional finance save.");return parse(r);}
void write(const fs::path& p,const State& c){S s=join({std::to_string(c.bank),std::to_string(c.checking),std::to_string(c.savings),std::to_string(c.limit),std::to_string(c.debt),std::to_string(c.score),std::to_string(c.team),std::to_string(c.role),std::to_string(c.job)});parse(s);fs::create_directories(p.parent_path());Lock lock(p);save(p,{s});}
}
