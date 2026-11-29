// Offline education panels; no model, network or order execution.
namespace lab {
struct Lesson { const char* name; const char* info; };
const Lesson lessons[]={
 {"Stock index funds", "Broad stock exposure through shares of a fund. Gains/losses come from price changes and distributions, less costs. Index tracking is a strategy, not a fund structure. Our VTI history is one example."},
 {"Bond funds", "A basket of debt securities. Interest and price changes both matter. Rates and credit losses can cut returns; an ordinary bond fund is not a promise to return principal on a fixed date. Our BND history is one example."},
 {"Money market funds", "Funds holding short-term instruments. Income changes with market rates. They are not FDIC-insured bank deposits. The fixed-APY paper ledger illustrates compounding only."},
 {"Mutual funds and ETFs", "Public fund access can be through a broker or plan, depending on the product. Mutual funds generally trade at the next calculated NAV; ETFs trade intraday and can trade away from NAV. Fees and trading costs matter."},
 {"Balanced and target-date funds", "Balanced funds mix assets. Target-date strategies typically change their mix over time and do not guarantee retirement income. Our constant-weight 60/40 is not a target-date fund."},
 {"Closed-end funds and REITs", "Listed closed-end funds may trade above or below NAV. REITs provide real estate exposure, but a REIT is not necessarily a fund. Distributions, leverage, price moves and liquidity matter."},
 {"Hedge funds", "Private pooled strategies can use shorting, derivatives or leverage. Access depends on law and offering rules, not just wealth. Fees, lockups and losses can be substantial. Lesson only."},
 {"Private equity and venture capital", "Eligible investors may commit capital that is called over time. Exits may return capital and gains; failed investments, fees and carry can reduce returns. Illiquid valuations are not cash. Lesson only."},
 {"Public pensions", "Members typically earn benefits under plan rules, not personal shares in the investment pool. A public pension invests to help fund benefits. CalPERS invests across public and private assets. Lesson only."},
 {"Sovereign wealth funds", "A government invests public assets under a mandate. Norway's fund invests oil wealth abroad for long-term public benefit. Officials do not personally own the returns. Mandates differ. Lesson only."}
};
void atlas(){
 for(std::size_t i=0;i<sizeof(lessons)/sizeof(*lessons);++i)std::cout<<i+1<<"  "<<lessons[i].name<<'\n';
}
void agent(){
 std::cout<<"+-- AGENT CHAT / OFFLINE LESSON GUIDE --+\nRule-based, read-only. Enter a topic number or back.\n";atlas();
 S line;while(std::cout<<"agent> "<<std::flush&&std::getline(std::cin,line)&&line!="back"&&line!="exit"){
  try{const auto i=integer(line,1,static_cast<int>(sizeof(lessons)/sizeof(*lessons)))-1;std::cout<<lessons[i].name<<": "<<lessons[i].info<<'\n';}
  catch(const std::exception&){std::cout<<"Choose a topic number or type back.\n";}
 }
}
}
