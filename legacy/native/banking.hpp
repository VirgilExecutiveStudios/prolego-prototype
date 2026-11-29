// Local fictional bank journal; opening balances and operations replay in integer cents.
namespace banking {
using C=long long;
constexpr C cap=100000000000LL;
struct Bal { C checking=0,savings=0,debt=0; C cash()const{return checking+savings;} };
struct Book{Bal b;std::vector<S> rows;};
S usd(C v){return "$"+fmt(static_cast<N>(v)/100);}
C cents(const S& v){return static_cast<C>(std::llround(number(v,0,static_cast<N>(cap))));}
const std::array<S,4> keys={"paycheck","bill","save","credit"};
const std::array<S,4> labels={"Paycheck","Pay bill","Checking to savings","Pay credit balance"};
void apply(Bal& b,const S& op,C n){if(n<=0||n>cap)fail("Enter a positive transaction amount within the practice limit.");
 Bal next=b;
 if(op=="paycheck"){if(next.cash()>cap-n)fail("Practice balance limit reached.");next.checking+=n;}
 else if(op=="bill"||op=="save"||op=="credit"){
  if(n>next.checking)fail("Not enough fictional checking cash. No transaction was saved.");
  if(op=="credit"&&n>next.debt)fail("Payment exceeds the fictional credit balance.");
  next.checking-=n;if(op=="save")next.savings+=n;if(op=="credit")next.debt-=n;
 }else fail("Unknown bank operation.");b=next;
}
Book read(const fs::path& path,const life::State& seed){Book b; if(!fs::exists(path)){b.b={100LL*seed.checking,100LL*seed.savings,100LL*seed.debt};return b;}
 std::ifstream in(path);S header,r;if(!std::getline(in,header)||header!="PAPERFUND-1"||!std::getline(in,r))fail("Fictional bank journal is unreadable.");
 auto a=split(r);count(a,4,4);if(a[0]!="bank-v1")fail("Unrecognized bank journal version.");
 auto exact=[](const S& x){if(x.find_first_not_of("0123456789")!=S::npos)fail("Invalid bank cents.");return cents(x);};
 b.b={exact(a[1]),exact(a[2]),exact(a[3])};if(b.b.cash()>cap)fail("Invalid opening bank balances.");b.rows.push_back(r);
 while(std::getline(in,r)){if(b.rows.size()>=10001||r.size()>100)fail("Fictional bank journal limit reached.");a=split(r);if(a.empty())fail("Empty journal row.");if(a[0]=="schedule"){count(a,7,7);integer(a[1],1,10001);if(a[2]!="bill"&&a[2]!="paycheck")fail("Invalid schedule kind.");auto day=integer(a[3],1,28);if(day==integer(a[4],0,28))fail("Duplicate schedule day.");exact(a[5]);if(decode(a[6]).empty())fail("Missing schedule name.");}else if(a[0]=="plan"){count(a,5,5);integer(a[1],1,28);integer(a[2],1,28);exact(a[3]);exact(a[4]);}else{count(a,2,3);if(a.size()==3){if(a[0]!="paycheck"&&a[0]!="bill"&&a[0]!="missed")fail("Unexpected named transaction.");(void)decode(a[2]);}if(a[0]=="month")integer(a[1],1,1200);else if(a[0]=="missed")exact(a[1]);else apply(b.b,a[0],exact(a[1]));}b.rows.push_back(r);}
 if(!in.eof())fail("Could not read fictional bank journal.");return b;
}
std::pair<Bal,Bal> post(const fs::path& path,const life::State& seed,const S& op,const S& amount){
 if(seed.bank<0)fail("Choose a fictional institution in Stats first.");const auto n=static_cast<C>(std::llround(100*money(amount)));
 fs::create_directories(path.parent_path());Lock guard(path);auto b=read(path,seed);const auto before=b.b;
 apply(b.b,op,n);if(b.rows.size()>=10001)fail("Fictional bank journal limit reached.");
 if(b.rows.empty())b.rows.push_back("bank-v1 "+std::to_string(before.checking)+" "+std::to_string(before.savings)+" "+std::to_string(before.debt));
 b.rows.push_back(op+" "+std::to_string(n));save(path,b.rows);return {before,b.b};
}
S summary(const Bal& b){return "Available in checking: "+usd(b.checking)+"\nSavings: "+usd(b.savings)+"\nTotal bank cash: "+usd(b.cash())+"\nCredit owed: "+usd(b.debt);}
S receipt(const Bal& a,const Bal& b){return "BALANCE                          BEFORE -> AFTER\n\nAvailable checking: "+usd(a.checking)+" -> "+usd(b.checking)+"\nSavings: "+usd(a.savings)+" -> "+usd(b.savings)+"\nTotal bank cash: "+usd(a.cash())+" -> "+usd(b.cash())+"\nCredit owed: "+usd(a.debt)+" -> "+usd(b.debt)+"\n\nFictional only. Paper brokerage is unchanged.";}
}
