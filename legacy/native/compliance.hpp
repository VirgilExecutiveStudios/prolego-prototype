// Fixed, educational US scenario rules. No legal determinations or filing transmission.
namespace compliance {
struct Scenario {
 int track=0, day=0, firstSale=-1, notice=-1;
 bool entity=false, docs=false, review=false, effective=false, registrationNotice=false, etfOperations=false;
 bool private_fund()const{return track==1||track==2;}
 bool can_launch()const{return entity&&docs&&review&&(private_fund()||(registrationNotice&&effective&&(track!=4||etfOperations)))&&firstSale<0;}
 int due()const{if(firstSale<0||!private_fund())return -1;int d=firstSale+15;while(d%7>=5)++d;return d;}
 bool overdue()const{return due()>=0&&(notice<0?day:notice)>due();}
 void launch(){if(!can_launch())fail("Scenario blocked: complete every prerequisite first.");firstSale=day;}
 void file_notice(){if(!private_fund()||firstSale<0||notice>=0)fail("Practice notice requires a first sale and can be recorded once.");notice=day;}
};
void test(){Scenario s;s.track=2;if(s.can_launch())fail("Ungated first sale");s.entity=s.docs=s.review=true;s.day=4;s.launch();if(s.due()!=21)fail("Weekend deadline handling failed");s.day=22;s.file_notice();if(!s.overdue())fail("Late notice should stay late");Scenario p;p.track=3;p.entity=p.docs=p.review=true;if(p.can_launch())fail("Public gate did not require effectiveness");p.effective=true;if(p.can_launch())fail("N-8A milestone missing");p.registrationNotice=true;p.launch();if(p.due()!=-1)fail("Private notice applied to public fund");Scenario e;e.track=4;e.entity=e.docs=e.review=e.registrationNotice=e.effective=true;if(e.can_launch())fail("ETF operations gate missing");e.etfOperations=true;e.launch();}
}
