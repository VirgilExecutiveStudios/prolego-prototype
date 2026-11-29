// Extracted unchanged from Desktop main.cpp through Ledger load; no GUI or user data.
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
