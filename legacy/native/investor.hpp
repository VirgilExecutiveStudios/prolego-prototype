// Educational modules only; never authorize access to an investment.
namespace investor {
const char* topics[][4]={
 {"Public equities","Common/preferred stocks, index ETFs, mutual funds","Brokerage, retirement and custodial are account arrangements, not securities; plan rules differ.","Total return = (ending value + distributions - initial value) / initial value, before external costs."},
 {"Fixed income and deposits","Treasury bills/bonds, CDs, HYSAs, corporate bonds","Eligible bank deposits are different from bonds and fund shares. CDs can have withdrawal costs.","A zero-coupon security's value is face value/(1+y)^t; yields and market prices move in opposite directions, other things equal."},
 {"Real and personal assets","Residential real estate, physical precious metals, crypto assets","Selling speed, custody, taxes and local law vary; costs can include storage and maintenance.","Net cash yield = (cash income - cash expenses)/invested cost; price changes are separate."},
 {"Alternative/private assets","Private placements, angel investing, venture capital, private credit","Eligibility depends on offering and jurisdiction. U.S. accreditation is not only an income/net-worth test, nor a universal access rule.","Track commitments, calls, cash returned and residual marked NAV separately."},
 {"Short-term cash and treasury","Commercial paper, ABCP, repos, money market funds","Unsecured paper, asset-backed paper, collateralized funding and fund shares are not interchangeable.","For a simple fictional repo: interest = principal * annual rate * days / day-count basis."},
 {"Corporate capital","Corporate bonds, syndicated loans, secondary offerings","An existing holder's sale does not itself raise capital for the issuer. Debt terms and covenants matter.","Discount coupons and principal at scenario yields; stress default and recovery separately."},
 {"Strategic equity","M&A, strategic venture capital, direct private equity","Mandates, approvals, conflicts and deal terms vary. A corporate policy is not a substitute for law.","NPV = sum of discounted net cash flows less upfront cost; stress integration and exit assumptions."},
 {"Real assets and derivatives","Commercial property, commodities, OTC interest-rate swaps, listed FX futures","Exchange-traded futures are not OTC swaps. Collateral, margin and counterparty rules depend on product.","Separate notional from exposure; stress margin cash and adverse moves."},
 {"Sovereign wealth","Global equity indexes, foreign sovereign debt, unlisted equity, renewables, toll roads, ports, property","Invests public assets under a mandate. An individual is not buying units in the state's fund.","Separate investment gains, transfers into the fund and withdrawals for the budget."},
 {"Central bank reserves","Foreign currencies, monetary gold, eligible foreign government securities","Reserve management is a public institution function with liquidity and policy goals.","Track currency translation separately from local asset returns and liquidity."},
 {"Public pensions and investment","Municipal/government bonds, infrastructure grants, state-owned enterprise capital","A pension owes benefits; grants are spending, not necessarily investments that return cash.","Compare assets with discounted obligations; test future benefit or budget cash needs."}
};
void menu(int suggested=-1){
 for(;;){cue("\x1b[94m","[INVESTOR ATLAS] Pick a paper learning module. No real account or eligibility test.");
 for(int i=0;i<11;++i)std::cout<<i+1<<") "<<topics[i][0]<<" / "<<(i<4?"Individual":i<8?"Organization":"Government")<<'\n';
 std::cout<<"12) Custom research question (not saved)\n0) Back\n";
 auto s=answer("Module",suggested<0?"0":std::to_string(suggested),2);suggested=-1;
 try{const int n=integer(s,0,12);if(n==0)return;if(n==12){auto q=answer("Your research question","What are the liquidity risks?",120);std::cout<<"Research note: "<<q<<"\nCheck access, cash flows, fees, valuation and liquidity separately.\n";continue;}
 auto& t=topics[n-1];cue("\x1b[94m",t[0]);std::cout<<t[1]<<'\n'<<t[2]<<'\n'<<t[3]<<"\nLearning notes only. See INVESTOR-GUIDE.md.\n";}catch(const std::exception& e){std::cout<<e.what()<<'\n';}}
}
void joint(const fs::path& data){
 cue("\x1b[93m","[PAPER JOINT COMPARISON] Fictional investor only; no shared ownership or legal account.");
 auto cash=preset("Equal starting paper cash","2500",{"1000","2500","10000"},[](const S& v){money(v);});
 auto w=preset("Your VTI stock percent","60",{"20","60","80"},[](const S& v){number(v,0,100);});
 auto peer=preset("Fictional investor's VTI percent","40",{"20","40","80"},[](const S& v){number(v,0,100);});
 const auto rows=read_prices(data);const auto a=simulate(rows,money(cash),number(w,0,100)/100).back(),b=simulate(rows,money(cash),number(peer,0,100)/100).back();
 std::cout<<rows.front().date<<" through "<<rows.back().date<<" | Monthly rebalanced, adjusted closes, no taxes/fees\n";
 std::cout<<"Your mix ("<<w<<"% VTI): $"<<fmt(a.mix)<<" | max month-end drawdown "<<fmt(a.worst)<<"%\n";
 std::cout<<"Fictional mix ("<<peer<<"% VTI): $"<<fmt(b.mix)<<" | max month-end drawdown "<<fmt(b.worst)<<"%\n";
 std::cout<<"Ending difference: $"<<fmt(a.mix-b.mix)<<". A higher ending balance does not predict future results.\n";
}
}
