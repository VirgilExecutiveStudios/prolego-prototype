// Fictional paper scenarios. Pure calculation plus read-only terminal UI.
namespace cashflow {
struct Scenario {
 int kind=1, event=15, lag=2, due=30;
 N cash=250, value=1000, bill=300, change=-10, fee=0, tax=0, payout=100;
 N cap=50, demand=50, commit=1000, call=300, reserve=0;
};
struct Result { N available, marked, uncalled, unpaid, pending, received, billPaid, after, fee, tax; };
Result calculate(const Scenario& s){
 Result r{};
 const bool happened=s.event<=s.due;
 r.available=s.cash; r.marked=s.value; r.uncalled=s.kind==3?s.commit:0;
 if(happened){
   r.marked=s.value*(1+s.change/100);
   r.fee=s.fee; // Explicit hypothetical bill, not embedded expenses.
   N gross=0;
   if(s.kind==3){
     const N requested=std::min(s.commit,s.call);
     const N paid=std::min(r.available,requested);
     r.available-=paid;r.uncalled-=requested;r.unpaid=requested-paid;r.marked+=paid*(1+s.change/100);
   }else if(s.kind==2){
     // Payout is requested dollars at the event NAV; cap and total demand use the same dollar basis.
     const N request=std::min(s.payout,r.marked);
     gross=request*std::min<N>(1,(request+s.demand)>0?s.cap/(request+s.demand):0);
   }else gross=std::min(s.payout,r.marked);
   r.marked-=gross;
   r.tax=s.kind==1?gross*s.tax/100:0; // Toy withholding, not tax owed.
   if(s.event+s.lag<=s.due){r.received=gross-r.tax;r.available+=r.received;}
   else r.pending=gross-r.tax;
 }
 const N free=std::max<N>(0,r.available-r.fee-r.unpaid);
 r.billPaid=std::min(s.bill,free);r.after=std::max<N>(0,free-r.billPaid);
 return r;
}
Scenario example(int kind,int mode){Scenario s;s.kind=kind;
 if(kind==2){s.payout=300;s.cap=200;s.demand=500;s.lag=10;}
 if(kind==3){s.cash=650;s.value=0;s.payout=0;}
 if(mode==1){s.change=8;s.cap=800;s.demand=100;s.lag=2;s.tax=10;}
 if(mode==2){s.change=-35;s.fee=15;s.lag=20;if(kind==3){s.cash=450;s.call=500;}}
 if(mode==3){s.change=-100;s.cash=kind==3?200:250;s.fee=10;if(kind==3)s.call=500;}
 return s;
}
void bar(const S& label,N amount,N scale,const char* color){
 const auto n=static_cast<std::size_t>(std::round(32*amount/scale));
 std::cout<<std::left<<std::setw(22)<<label<<" ["<<style(color)<<S(n,'#')<<style("\x1b[0m")<<S(32-n,'.')<<"] $"<<fmt(amount)<<'\n'<<std::right;
}
void show(const Scenario& s){
 const auto r=calculate(s);
 std::cout<<"\n+-- CASH FLOW LAB / PAPER ONLY --------------------------+\n"
          <<"Event day "<<s.event<<" | Settlement day "<<s.event+s.lag<<" | Bill due day "<<s.due<<"\n"
          <<"Starting cash $"<<fmt(s.cash)<<" | Opening mark $"<<fmt(s.value)<<" | Shock "<<fmt(s.change)<<"%\n"
          <<"Bill $"<<fmt(s.bill)<<" | Reserve goal $"<<fmt(s.reserve)<<" | Event fee $"<<fmt(r.fee)<<'\n';
 if(s.kind==2)std::cout<<"Repurchase request $"<<fmt(s.payout)<<" | Offer cap $"<<fmt(s.cap)<<" | Other requests $"<<fmt(s.demand)<<'\n';
 if(s.kind==3)std::cout<<"Commitment $"<<fmt(s.commit)<<" | Call $"<<fmt(s.call)<<'\n';
 const N scale=std::max({1.L,r.available,r.marked,r.uncalled,r.pending,r.unpaid,r.after,r.received});
 bar("Cash before bill",r.available,scale,"\x1b[96m");bar("Cash received",r.received,scale,"\x1b[92m");
 bar("Pending settlement",r.pending,scale,"\x1b[93m");bar("Estimated fund value",r.marked,scale,"\x1b[95m");
 bar("Uncalled commitment",r.uncalled,scale,"\x1b[93m");bar("Overdue capital call",r.unpaid,scale,"\x1b[91m");
 bar("Cash after bill",r.after,scale,"\x1b[96m");
 const N feeShort=std::max<N>(0,r.fee-r.available);
 bool met=s.bill-r.billPaid<.005L && s.reserve-r.after<.005L && r.unpaid<.005L && feeShort<.005L;
 std::cout<<"Bill paid $"<<fmt(r.billPaid)<<" | Bill gap $"<<fmt(s.bill-r.billPaid)<<" | Unpaid fee $"<<fmt(feeShort)<<" | Toy withholding $"<<fmt(r.tax)<<'\n'
          <<(met?"[GOAL MET]":"[GOAL MISSED]")<<"  A valuation or pending payment cannot cover a bill today.\n";
}
N input(const S& label,N current,N lo,N hi){return number(checked(label,fmt(current),[&](const S& v){number(v,lo,hi);}),lo,hi);}
void custom(Scenario& s){
 s.cash=input("Starting idle cash",s.cash,0,1e9L);s.value=input("Opening estimated fund value",s.value,0,1e9L);
 s.bill=input("Bill amount",s.bill,0,1e9L);s.reserve=input("Minimum cash left after bill",s.reserve,0,1e9L);
 auto day=[](const S& label,int v){return integer(checked(label,std::to_string(v),[](const S& x){integer(x,0,3650);}),0,3650);};
 s.event=day("Event day",s.event);s.due=day("Bill due day",s.due);
 s.change=input("Market shock percent",s.change,-100,1000);s.fee=input("Separate event fee dollars",s.fee,0,1e9L);
 if(s.kind!=3){s.lag=day("Settlement delay in days",s.lag);s.payout=input(s.kind==2?"Your repurchase request":"Gross cash distribution",s.payout,0,1e9L);}
 if(s.kind==1)s.tax=input("Illustrative withholding percent",s.tax,0,100);
 if(s.kind==2){s.cap=input("Total offer capacity",s.cap,0,1e9L);s.demand=input("Other investors' requests",s.demand,0,1e9L);}
 if(s.kind==3){s.commit=input("Uncalled commitment at start",s.commit,0,1e9L);s.call=input("Capital call due on event day",s.call,0,s.commit);}
}
void run(){
 for(;;){
  std::cout<<"\n+-- CASH FLOW LAB ---------------------------------------+\n  1  Public fund distribution\n  2  Interval fund repurchase\n  3  Private fund capital call\n  0  Back\n";
  auto k=answer("Fund scenario","0",1); if(k=="0")return;
  if(k!="1"&&k!="2"&&k!="3"){std::cout<<"Choose 0-3.\n";continue;}
  for(;;){
   std::cout<<"\n  1  Favorable    2  Stressed    3  Severe    4  Custom    0  Back\n";
   auto m=answer("Scenario","0",1);if(m=="0")break;
   if(m!="1"&&m!="2"&&m!="3"&&m!="4"){std::cout<<"Choose 0-4.\n";continue;}
   auto s=example(k[0]-'0',m[0]-'0');if(m=="4")custom(s);show(s);
  }
 }
}
void test(){
 auto s=Scenario{};auto r=calculate(s);
 auto eq=[](N a,N b){if(std::abs(a-b)>1e-7L)fail("Cash-flow reference check failed.");};
 eq(r.marked,800);eq(r.received,100);eq(r.billPaid,300);eq(r.after,50);
 s.lag=20;r=calculate(s);eq(r.pending,100);eq(r.billPaid,250);
 s.event=31;r=calculate(s);eq(r.marked,1000);eq(r.pending,0);
 s=example(2,4);r=calculate(s);eq(r.received,75);eq(r.marked,825);
 s=example(3,3);r=calculate(s);eq(r.uncalled,500);eq(r.unpaid,300);eq(r.marked,0);eq(r.billPaid,0);
 s=Scenario{};s.change=-100;r=calculate(s);eq(r.marked,0);eq(r.received,0);
 s=Scenario{};s.tax=20;r=calculate(s);eq(r.received,80);eq(r.marked,800);eq(r.tax,20);
 std::cout<<"PASS: 19 cash-flow reference assertions.\n";
}
}
