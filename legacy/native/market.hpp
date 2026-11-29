// Public daily Treasury observations. No account, key, orders, or broker.
#include <ctime>
#include <future>
#ifdef _WIN32
#include <winhttp.h>
#endif
namespace market {
struct Curve { S date; std::array<N,13> yields{}; };
const std::array<const char*,13> keys={"1MONTH","1_5MONTH","2MONTH","3MONTH","4MONTH","6MONTH","1YEAR","2YEAR","3YEAR","5YEAR","7YEAR","10YEAR","30YEAR"};
const std::array<const char*,13> labels={"1M","1.5M","2M","3M","4M","6M","1Y","2Y","3Y","5Y","7Y","10Y","30Y"};
const fs::path cache="treasury-daily.cache";
S today(){std::time_t t=std::time(nullptr);std::tm out{};
#ifdef _WIN32
 gmtime_s(&out,&t);
#else
 gmtime_r(&t,&out);
#endif
 char b[12]{};std::strftime(b,sizeof b,"%Y-%m-%d",&out);return b;}
void validate(const S& d){if(d.size()!=10||d[4]!='-'||d[7]!='-')fail("Invalid Treasury date");int y=integer(d.substr(0,4),1990,2200),m=integer(d.substr(5,2),1,12);const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};integer(d.substr(8),1,days[m-1]+(m==2&&y%4==0&&(y%100!=0||y%400==0)));if(d>today())fail("Future Treasury observation");}
S tag(const S& row,const S& name){const auto a=row.find("<d:"+name+" ");if(a==S::npos)fail("Missing Treasury field");const auto b=row.find('>',a);const auto c=row.find("</d:"+name+">",b);if(b==S::npos||c==S::npos)fail("Incomplete Treasury field");return row.substr(b+1,c-b-1);}
Curve parse(const S& xml){Curve best;std::size_t pos=0;while((pos=xml.find("<m:properties>",pos))!=S::npos){const auto end=xml.find("</m:properties>",pos);if(end==S::npos)break;const auto row=xml.substr(pos,end-pos);pos=end+15;try{Curve c;c.date=tag(row,"NEW_DATE").substr(0,10);validate(c.date);for(std::size_t i=0;i<keys.size();++i)c.yields[i]=number(tag(row,S("BC_")+keys[i]),-20,100);if(c.date>best.date)best=c;}catch(const std::exception&){}}if(best.date.empty())fail("No complete daily curve returned");return best;}
Curve read(const fs::path& path){std::ifstream f(path);Curve c;if(!(f>>c.date))fail("No cached Treasury curve");validate(c.date);for(auto& y:c.yields){S v;if(!(f>>v))fail("Incomplete Treasury curve cache");y=number(v,-20,100);}return c;}
Curve offline(){try{return read(cache);}catch(const std::exception&){return read("treasury-snapshot.txt");}}
#ifdef _WIN32
struct Handle{HINTERNET h;~Handle(){if(h)WinHttpCloseHandle(h);}};
S download(const wchar_t* host,const std::wstring& w){Handle a{WinHttpOpen(L"Prolego/1",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};if(!a.h)fail("Cannot open HTTPS session");WinHttpSetTimeouts(a.h,2500,2500,2500,2500);Handle b{WinHttpConnect(a.h,host,443,0)};if(!b.h)fail("Cannot connect to Treasury");Handle q{WinHttpOpenRequest(b.h,L"GET",w.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};if(!q.h)fail("Cannot create Treasury request");DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;WinHttpSetOption(q.h,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy);if(!WinHttpSendRequest(q.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(q.h,nullptr))fail("Treasury connection unavailable");DWORD code=0,n=sizeof code;if(!WinHttpQueryHeaders(q.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&n,nullptr)||code!=200)fail("Treasury HTTP status "+std::to_string(code));S result;char buf[8192]; auto began=GetTickCount64();while(true){DWORD got=0;if(GetTickCount64()-began>8000||!WinHttpReadData(q.h,buf,sizeof buf,&got))fail("Treasury download interrupted");if(!got)break;if(result.size()+got>2000000)fail("Treasury response too large");result.append(buf,got);}return result;}
#endif
#ifdef _WIN32
S fetch(const S& year){const S p="/resource-center/data-chart-center/interest-rates/pages/xml?data=daily_treasury_yield_curve&field_tdr_date_value="+year;return download(L"home.treasury.gov",std::wstring(p.begin(),p.end()));}
#endif
S age(const Curve& c);
void fx(){
#ifdef _WIN32
 const S x=download(L"www.ecb.europa.eu",L"/stats/eurofxref/eurofxref-daily.xml");
 auto attr=[&](std::size_t start,const S& name){auto end=x.find('>',start),a=x.find(name+"=",start);if(a==S::npos||end==S::npos||a>=end)fail("Missing ECB field");a+=name.size()+1;const char q=x[a++];if(q!='\''&&q!='"')fail("Invalid ECB attribute");auto b=x.find(q,a);if(b==S::npos||b>end)fail("Invalid ECB attribute");return x.substr(a,b-a);};
 auto date=attr(x.find("<Cube time="),"time");validate(date);
 std::ostringstream rows;
 for(const S code:{"USD","GBP","JPY","CHF","CAD"}){auto i=x.find("<Cube currency='"+code+"'");if(i==S::npos)i=x.find("<Cube currency=\""+code+"\"");rows<<"EUR/"<<code<<"  "<<fmt(number(attr(i,"rate"),.000001L,1e9L),4)<<'\n';}
 Curve c;c.date=date;std::cout<<"ECB EUR REFERENCE RATES | "<<age(c)<<" | "<<date<<" | NOT LIVE QUOTES\n"<<rows.str();
#else
 fail("ECB refresh is available on Windows only.");
#endif
}
Curve refresh(){
#ifdef _WIN32
 const auto year=today().substr(0,4);Curve c;try{c=parse(fetch(year));}catch(const std::exception&){if(today().substr(5,2)!="01")throw;c=parse(fetch(std::to_string(std::stoi(year)-1)));}
 Curve old;try{old=offline();}catch(const std::exception&){}if(c.date<old.date)fail("Latest response is older than the local curve");
 Lock lock(cache);auto tmp=cache;tmp+=".pending";{std::ofstream f(tmp);f<<c.date;for(auto y:c.yields)f<<' '<<fmt(y,6);f<<'\n';f.close();if(!f)fail("Cannot write Treasury cache");}if(!MoveFileExW(tmp.c_str(),cache.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))fail("Cannot replace Treasury cache");return c;
#else
 fail("Online Treasury refresh is Windows-only; use the bundled snapshot.");
#endif
}
S age(const Curve& c){auto days=[](const S& d){std::tm v{};v.tm_year=std::stoi(d.substr(0,4))-1900;v.tm_mon=std::stoi(d.substr(5,2))-1;v.tm_mday=std::stoi(d.substr(8));v.tm_hour=12;v.tm_isdst=-1;return std::mktime(&v);};return std::difftime(days(today()),days(c.date))>4*86400+3600?"STALE":"DAILY";}
void run(const Args& a){count(a,1,2);Curve c;S origin="LOCAL SNAPSHOT / CACHE";if(a.size()==2){if(a[1]!="refresh")fail("Use rates or rates refresh");try{c=refresh();origin="OFFICIAL HTTPS";}catch(const std::exception& e){std::cout<<"Refresh failed: "<<e.what()<<"; using offline data.\n";c=offline();}}else c=offline();std::cout<<"U.S. Treasury par yields (%) | "<<age(c)<<" | "<<c.date<<" | "<<origin<<'\n';for(std::size_t i=0;i<labels.size();++i)std::cout<<labels[i]<<"  "<<fmt(c.yields[i])<<"%\n";}
void watch(){std::cout<<"MARKET WATCH / PAPER ONLY\nUS ETFs: VTI / ITOT | BND / AGG (VTI/BND historical replay only)\nRates: Treasury par curve (daily) | Individual bonds: no feed\nFX: ECB daily euro reference rates (fx) | Global equity: ACWI | Digital assets: BTC/USD\nIndices: S&P 500 | Futures: E-mini S&P 500 | Options: SPY chain\nOther quoted-market categories are watchlist examples, not connected feeds.\nMutual funds: published NAV | Private funds: reported valuations; educational only\nLicensed ETF streaming: NOT CONNECTED. No prices shown as live.\nCommands: rates, rates refresh, replay, oracle\n";}
void test(){S f="<m:properties><d:NEW_DATE m:type=\"x\">2025-01-02T00:00:00</d:NEW_DATE>";for(auto k:keys)f+="<d:BC_"+S(k)+" m:type=\"x\">4.21</d:BC_"+k+">";f+="</m:properties>";auto newer=f;newer.replace(newer.find("2025-01-02"),10,"2025-01-03");if(parse(newer+f).date!="2025-01-03"||std::abs(parse(f).yields.back()-4.21L)>.000001L||age(parse(f))!="STALE")fail("Treasury parser test failed");bool bad=false;try{parse("<m:properties>junk</m:properties>");}catch(const std::exception&){bad=true;}if(!bad)fail("Malformed response was not rejected");std::cout<<"PASS: Treasury ordering, values, stale and malformed response checks\n";}
}
