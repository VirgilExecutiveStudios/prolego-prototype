#include "finance-core.hpp"
#include "life.hpp"
#include "banking.hpp"
#include "budget.hpp"
// argv is UTF-16 on Windows; all protocol strings and stdout are UTF-8.
#ifdef _WIN32
S utf8(const std::wstring& s){if(s.empty())return {};int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),(int)s.size(),nullptr,0,nullptr,nullptr);if(!n)fail("Invalid Unicode argument.");S out(n,0);WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),(int)s.size(),out.data(),n,nullptr,nullptr);return out;}
#endif
bool validUtf8(const S& s){for(std::size_t i=0;i<s.size();){auto a=(unsigned char)s[i++];if(a<0x80)continue;unsigned n=0,code=0,min=0;if(a>=0xc2&&a<=0xdf){n=1;code=a&31;min=0x80;}else if(a>=0xe0&&a<=0xef){n=2;code=a&15;min=0x800;}else if(a>=0xf0&&a<=0xf4){n=3;code=a&7;min=0x10000;}else return false;if(i+n>s.size())return false;while(n--){auto b=(unsigned char)s[i++];if((b&0xc0)!=0x80)return false;code=(code<<6)|(b&63);}if(code<min||code>0x10ffff||(code>=0xd800&&code<=0xdfff))return false;}return true;}
S q(const S& x){bool valid=validUtf8(x);S s="\"";const char* h="0123456789abcdef";for(unsigned char c:x){if(c=='"'||c=='\\'){s+='\\';s+=c;}else if(c<32||(!valid&&c>=128)){s+="\\u00";s+=h[c>>4];s+=h[c&15];}else s+=c;}return s+'"';}
banking::C zeroCents(const S& x){if(x.empty()||x.find_first_not_of("0123456789.")!=S::npos)fail("Use a nonnegative dollar amount.");auto dot=x.find('.');if(dot!=S::npos&&x.size()-dot-1>2)fail("Use at most two decimal places.");return (banking::C)std::llround(number(x,0,(N)banking::cap/100)*100);}
S bal(const banking::Bal& b){return "{\"checkingCents\":"+std::to_string(b.checking)+",\"savingsCents\":"+std::to_string(b.savings)+",\"debtCents\":"+std::to_string(b.debt)+",\"cashCents\":"+std::to_string(b.cash())+"}";}
S fund(const Fund& f){auto equity=f.cash+f.shares*f.nav;return "{\"cash\":"+fmt(f.cash,9)+",\"shares\":"+fmt(f.shares,12)+",\"nav\":"+fmt(f.nav,12)+",\"apy\":"+fmt(f.apy,9)+",\"day\":"+std::to_string(f.day)+",\"equity\":"+fmt(equity,9)+",\"flows\":"+fmt(f.flows,9)+",\"pnl\":"+fmt(equity-f.flows,9)+"}";}
S schedules(const budget::Plan& p){S out="[";for(const auto& e:p.entries){if(out.size()>1)out+=',';out+="{\"id\":"+std::to_string(e.id)+",\"kind\":"+q(e.kind)+",\"name\":"+q(e.name)+",\"first\":"+std::to_string(e.first)+",\"second\":"+std::to_string(e.second)+",\"amountCents\":"+std::to_string(e.amount)+"}";}return out+"]";}
S preview_json(const budget::Preview& p){S es="[";for(const auto& e:p.events){if(es.size()>1)es+=',';es+=q(e);}return "{\"end\":"+bal(p.end)+",\"report\":"+q(p.report)+",\"missed\":"+(p.missed?"true":"false")+",\"events\":"+es+"]}";}
bool linked(const fs::path& p){
#ifdef _WIN32
 auto a=GetFileAttributesW(p.c_str());return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_REPARSE_POINT);
#else
 return fs::is_symlink(fs::symlink_status(p));
#endif
}
void rootcheck(const fs::path& root){if(!root.is_absolute())fail("--root must be an absolute per-player data directory.");for(auto p=root;!p.empty();p=p.parent_path()){if(linked(p))fail("Data root cannot traverse a junction or symbolic link.");if(p==p.parent_path())break;}if(fs::exists(root)&&!fs::is_directory(root))fail("Data root is not a directory.");}
void targetcheck(const fs::path& p){if(linked(p)||(fs::exists(p)&&!fs::is_regular_file(p)))fail("Data file must be a regular non-linked file.");}
S run(const fs::path& root,const Args& a){rootcheck(root);count(a,1,8);const auto bank=root/L"bank.ledger",broker=root/L"portfolio.ledger";targetcheck(bank);targetcheck(broker);life::State seed;seed.bank=0;
 // Validate all existing state before any mutation, including a corrupt unrelated ledger.
 if(fs::exists(bank))(void)banking::read(bank,seed);if(fs::exists(broker))(void)load(broker);
 const S cmd=a[0];S extra;
 if(cmd=="state"){count(a,1,1);}
 else if(cmd=="bank-init"){count(a,4,4);if(fs::exists(bank))fail("Bank is already initialized.");auto amount=zeroCents;banking::Bal b{amount(a[1]),amount(a[2]),amount(a[3])};if(b.checking>banking::cap||b.savings>banking::cap||b.debt>banking::cap||b.cash()>banking::cap)fail("Practice balance limit exceeded.");fs::create_directories(root);Lock l(bank);if(fs::exists(bank))fail("Bank was initialized by another process.");save(bank,{"bank-v1 "+std::to_string(b.checking)+" "+std::to_string(b.savings)+" "+std::to_string(b.debt)});}
 else if(cmd=="bank-post"){count(a,3,3);if(!fs::exists(bank))fail("Initialize a fictional bank first.");banking::post(bank,seed,a[1],a[2]);}
 else if(cmd=="schedule-set"){count(a,7,7);if(!fs::exists(bank))fail("Initialize a fictional bank first.");budget::Entry e;e.id=integer(a[1],0,10001);e.kind=a[2];if(e.kind!="paycheck"&&e.kind!="bill")fail("Schedule kind must be paycheck or bill.");e.first=integer(a[3],1,28);e.second=integer(a[4],0,28);e.amount=zeroCents(a[5]);if(e.amount>banking::cap)fail("Schedule amount exceeds practice limit.");e.name=a[6];if(!e.id&&!e.amount)fail("Cannot create a zero-amount schedule.");budget::edit(bank,seed,e);}
 else if(cmd=="budget-preview"||cmd=="budget-advance"){count(a,1,1);if(!fs::exists(bank))fail("Initialize a fictional bank first.");auto b=banking::read(bank,seed);auto p=budget::preview(b);extra=",\"preview\":"+preview_json(p);if(cmd=="budget-advance")budget::advance(bank,seed,b);}
 else if(cmd.rfind("portfolio-",0)==0){const auto op=cmd.substr(10);if(op=="status"){count(a,1,1);if(!fs::exists(broker))fail("Initialize a paper portfolio first.");}else{Args tx;if(op=="init"){count(a,3,3);if(fs::exists(broker))fail("Portfolio is already initialized.");tx={"init",a[1],a[2]};Fund f;apply(f,tx,true);fs::create_directories(root);Lock l(broker);if(fs::exists(broker))fail("Portfolio was initialized by another process.");save(broker,{join(tx)});}else{if(op!="buy"&&op!="sell"&&op!="advance"&&op!="deposit"&&op!="withdraw"&&op!="set-apy")fail("Unknown paper portfolio command.");count(a,2,2);if(!fs::exists(broker))fail("Initialize a paper portfolio first.");Lock l(broker);auto b=load(broker);tx={op,a[1]};apply(b.f,tx,false);if(b.journal.size()>=100000)fail("Portfolio journal limit reached.");b.journal.push_back(join(tx));save(broker,b.journal);}}}
 else fail("Unknown command.");
 auto b=banking::read(bank,seed);auto p=budget::plan(b);return "{\"ok\":true,\"bank\":"+(fs::exists(bank)?bal(b.b):"null")+",\"month\":"+std::to_string(p.month)+",\"schedules\":"+schedules(p)+",\"portfolio\":"+(fs::exists(broker)?fund(load(broker).f):"null")+extra+"}";
}
#ifdef _WIN32
int wmain(int argc,wchar_t** argv){try{if(argc<4||std::wstring(argv[1])!=L"--root")fail("Usage: prolego-engine --root ABSOLUTE_DATA_DIRECTORY COMMAND [ARGS]");Args args;for(int i=3;i<argc;++i){auto s=utf8(argv[i]);if(s.size()>1024)fail("Argument too long.");args.push_back(s);}const auto output=run(fs::path(argv[2]).lexically_normal(),args);std::cout<<output<<'\n';return 0;}catch(const std::exception& e){std::cout<<"{\"ok\":false,\"error\":"<<q(e.what())<<"}\n";return 1;}}

#else
int main(int argc,char** argv){try{if(argc<4||S(argv[1])!="--root")fail("Usage: prolego-engine --root ABSOLUTE_DATA_DIRECTORY COMMAND [ARGS]");Args args;for(int i=3;i<argc;++i){S x=argv[i];if(x.size()>1024||!validUtf8(x))fail("Invalid or overlong UTF-8 argument.");args.push_back(x);}if(!validUtf8(argv[2]))fail("Invalid UTF-8 path.");std::cout<<run(fs::path(argv[2]).lexically_normal(),args)<<'\n';return 0;}catch(const std::exception& e){std::cout<<"{\"ok\":false,\"error\":"<<q(e.what())<<"}\n";return 1;}}
#endif
