// Fictional character identity. No real names or dates of birth are collected.
namespace persona {
struct Character{int age=18,gender=0,first=0,last=0,skin=0,hair=0,eyes=0,heritage=0;std::array<int,4> gear{};};
const wchar_t* firstNames[]={L"Avery",L"Elena",L"Gabriel",L"Jordan",L"Maya",L"Noah",L"Riley",L"Sofia",L"Theo",L"Zara"};
const wchar_t* lastNames[]={L"Bennett",L"Chen",L"Garcia",L"Hayes",L"Kim",L"Okafor",L"Patel",L"Rivera",L"Silva",L"Wilson"};
const wchar_t* heritages[]={L"Not specified",L"Black",L"East Asian",L"South Asian",L"Indigenous",L"Latino",L"Middle Eastern / North African",L"White",L"Multiracial",L"Another identity"};
const wchar_t* genders[]={L"Not specified",L"Woman",L"Man",L"Nonbinary",L"Another identity"};
const wchar_t* outfits[4][3]={{L"None",L"Cap",L"Hood"},{L"Shirt",L"Jacket",L"Coat"},{L"Jeans",L"Slacks",L"Cargo pants"},{L"Sneakers",L"Boots",L"Loafers"}};
W name(const Character& c){return W(firstNames[c.first])+L" "+lastNames[c.last];}
S line(const Character& c){S out=std::to_string(c.age)+" "+std::to_string(c.gender)+" "+std::to_string(c.first)+" "+std::to_string(c.last);for(auto g:c.gear)out+=" "+std::to_string(g);return out+" "+std::to_string(c.skin)+" "+std::to_string(c.hair)+" "+std::to_string(c.eyes)+" "+std::to_string(c.heritage);}
Character parse(const S& s){auto a=split(s);count(a,8,12);Character c;c.age=integer(a[0],18,90);c.gender=integer(a[1],0,int(std::size(genders))-1);c.first=integer(a[2],0,int(std::size(firstNames))-1);c.last=integer(a[3],0,int(std::size(lastNames))-1);for(int i=0;i<4;++i)c.gear[i]=integer(a[i+4],0,2);if(a.size()>=9)c.skin=integer(a[8],0,5);if(a.size()>=10)c.hair=integer(a[9],0,3);if(a.size()>=11)c.eyes=integer(a[10],0,3);if(a.size()==12)c.heritage=integer(a[11],0,int(std::size(heritages))-1);return c;}
Character load_saved(const fs::path& path){std::ifstream in(path);S h,r;if(!std::getline(in,h)||h!="PAPERFUND-1"||!std::getline(in,r))fail("Character save is unreadable.");return parse(r);}
void store(const fs::path& path,const Character& c){auto r=line(c);(void)parse(r);fs::create_directories(path.parent_path());Lock guard(path);save(path,{r});}
void pixel(HDC d,const Character& c,int x,int y,int z){
 auto rect=[&](int a,int b,int width,int height,COLORREF col){oracle::fill(d,x+a*z,y+b*z,width*z,height*z,col);};
 const COLORREF skin[]={RGB(252,221,185),RGB(221,177,132),RGB(188,132,91),RGB(150,92,59),RGB(105,62,43),RGB(70,42,32)};const auto tone=skin[c.skin];
 const auto ink=RGB(30,23,37),shadow=RGB(206,64,117),denim=RGB(67,101,147);const COLORREF eye[]={RGB(106,64,49),RGB(69,134,189),RGB(88,145,96),RGB(122,123,135)};
 // Oversized head, small torso, three-quarter stance and planted shoes.
 rect(6,1,11,1,ink);rect(4,2,15,2,ink);rect(3,4,17,7,ink);rect(4,11,16,3,ink);rect(6,14,13,2,ink);
 rect(5,4,13,8,tone);rect(8,5,11,8,tone);rect(9,13,9,2,tone);rect(4,8,3,4,tone);rect(5,9,1,2,shadow);
 const auto hair=c.hair==0?ink:c.hair==1?RGB(100,54,40):c.hair==2?yellow:RGB(131,126,129);
 rect(5,3,13,3,hair);rect(5,6,4,c.hair==3?7:3,hair);if(c.hair==1)rect(8,2,8,2,hair);if(c.hair==2)rect(9,5,7,2,hair);if(c.hair==3)rect(4,11,3,4,hair);
 if(c.gear[0]==1){rect(5,2,12,1,red);rect(4,3,15,3,red);rect(3,6,16,2,red);rect(1,8,7,2,ink);rect(2,8,5,1,shadow);rect(13,4,4,2,white);}
 if(c.gear[0]==2){rect(5,2,13,2,pink);rect(3,4,3,8,pink);rect(17,4,3,3,pink);}
 rect(10,8,4,2,white);rect(16,8,3,2,white);rect(12,8,2,2,eye[c.eyes]);rect(17,8,2,2,eye[c.eyes]);rect(13,9,1,1,ink);rect(18,9,1,1,ink);rect(15,12,3,1,shadow);
 const auto shirt=c.gear[1]==0?white:c.gear[1]==1?pink:yellow;
 rect(9,16,7,2,ink);rect(7,18,12,7,ink);rect(8,18,9,6,shirt);rect(8,18,2,4,RGB(187,174,191));rect(6,20,3,4,ink);rect(7,20,2,3,tone);rect(8,22,3,2,tone);if(c.gear[1])rect(12,18,1,6,shadow);
 const auto pants=c.gear[2]==0?denim:c.gear[2]==1?RGB(134,134,146):yellow;
 rect(8,24,10,5,ink);rect(9,24,8,2,pants);rect(9,26,3,3,pants);rect(14,26,3,3,pants);if(c.gear[2]==2)rect(9,26,2,2,shadow);
 const auto kicks=c.gear[3]==0?red:c.gear[3]==1?ink:pink;rect(7,28,6,3,ink);rect(14,28,6,3,ink);rect(8,28,4,2,kicks);rect(15,28,4,2,kicks);rect(8,30,4,1,white);rect(15,30,4,1,white);
}
void reference(HDC d,const Character& c,int x,int y,int width,int height){
 static HBITMAP src=static_cast<HBITMAP>(LoadImageW(nullptr,L"portrait.bmp",IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION));
 DIBSECTION ds{};if(!src||GetObjectW(src,sizeof ds,&ds)!=sizeof ds||ds.dsBm.bmBitsPixel!=24){oracle::fill(d,x,y,width,height,RGB(128,128,128));pixel(d,c,x+22,y,5);return;}
 const int w=ds.dsBm.bmWidth,h=ds.dsBm.bmHeight,stride=ds.dsBm.bmWidthBytes;
 static std::vector<unsigned char> pixels;static S previous;
 const auto key=line(c);if(key!=previous){const auto* raw=static_cast<unsigned char*>(ds.dsBm.bmBits);pixels.assign(raw,raw+stride*h);
  for(int yy=0;yy<h;++yy)for(int xx=0;xx<w;++xx){auto* p=&pixels[(h-1-yy)*stride+xx*3];const int b=p[0],g=p[1],r=p[2];auto rgb=[&](int rr,int gg,int bb){p[2]=static_cast<unsigned char>(std::clamp(rr,0,255));p[1]=static_cast<unsigned char>(std::clamp(gg,0,255));p[0]=static_cast<unsigned char>(std::clamp(bb,0,255));};
   if(c.skin&&xx>=166&&xx<=297&&yy>=178&&yy<=301&&r>145&&g>86&&r>g+18&&g>b+10&&r<g+115){const int n=c.skin;rgb(r-n*21,g-n*20,b-n*16);}
   if(c.gear[0]&&yy<151&&xx>150&&xx<302&&r>163&&g<126&&r>g+72){if(c.gear[0]==1)rgb(r,g+34,b+53);else rgb(g+36,b+7,r-65);}
   if(c.gear[1]&&yy>=222&&yy<292&&xx>=181&&xx<=274&&b>160&&r>145&&g>150){if(c.gear[1]==1)rgb(r,g-65,b-28);else rgb(r,g-12,b-95);}
   if(c.gear[2]&&yy>=283&&yy<331&&xx>=190&&xx<=279&&b>g+12&&g>r+8){if(c.gear[2]==1)rgb(g+22,g+19,g+25);else rgb(g+23,g+19,r+17);}
   if(c.gear[3]&&yy>=326&&yy<=349&&xx>=190&&xx<=288&&r>g+40){if(c.gear[3]==1)rgb(r/3,g/2,b/2);else rgb(r,g+35,b+55);}
  }
  // The reference wears sunglasses. Only an explicit eye customization removes them.
  auto patch=[&](int xx,int yy,int ww,int hh,COLORREF col){for(int v=yy;v<yy+hh;++v)for(int u=xx;u<xx+ww;++u){auto* q=&pixels[(h-1-v)*stride+u*3];q[0]=GetBValue(col);q[1]=GetGValue(col);q[2]=GetRValue(col);}};
  if(c.hair){const COLORREF hair[]={0,RGB(98,53,41),RGB(198,131,51),RGB(45,31,30)};patch(194,158,15+c.hair*3,6,hair[c.hair]);patch(190,163,9,11+c.hair*3,hair[c.hair]);if(c.hair==3)patch(181,165,10,30,hair[c.hair]);if(c.hair==2)patch(207,148,24,11,hair[c.hair]);}
  if(c.gear[0]==2){patch(154,105,8,39,RGB(49,39,64));patch(162,94,98,11,RGB(49,39,64));patch(251,105,18,29,RGB(49,39,64));}
  if(c.gear[3]==1){patch(197,319,31,12,RGB(64,46,48));patch(253,319,27,12,RGB(64,46,48));}
  if(c.eyes){const COLORREF tone[]={RGB(249,203,161),RGB(228,183,145),RGB(207,163,129),RGB(186,143,113),RGB(165,123,97),RGB(144,103,81)};const COLORREF iris[]={0,RGB(39,92,166),RGB(43,109,66),RGB(101,101,114)};patch(209,152,99,9,RGB(128,128,128));patch(209,158,87,25,tone[c.skin]);for(auto eye:{220,271}){patch(eye,163,18,10,RGB(255,249,237));patch(eye+9,163,6,10,iris[c.eyes]);patch(eye+12,166,3,6,RGB(31,25,30));}}
  previous=key;
 }
 BITMAPINFO inf{};inf.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);inf.bmiHeader.biWidth=w;inf.bmiHeader.biHeight=h;inf.bmiHeader.biPlanes=1;inf.bmiHeader.biBitCount=24;inf.bmiHeader.biCompression=BI_RGB;
 const int dw=height*w/h;oracle::fill(d,x,y,width,height,RGB(128,128,128));SetStretchBltMode(d,COLORONCOLOR);StretchDIBits(d,x+(width-dw)/2,y,dw,height,0,0,w,h,pixels.data(),&inf,DIB_RGB_COLORS,SRCCOPY);
}

}
