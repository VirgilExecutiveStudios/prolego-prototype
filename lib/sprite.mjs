export const options={skin:['Light','Medium','Tan','Deep'],hair:['Short','Sweep','Long','Bun'],hairColor:['Black','Brown','Gold','Silver'],eyes:['Brown','Blue','Green','Gray'],gender:['Not specified','Woman','Man','Nonbinary'],heritage:['Not specified','Black','East Asian','South Asian','Indigenous','Latino','Middle Eastern / North African','White','Multiracial','Another identity'],head:['None','Cap','Hood'],chest:['Shirt','Jacket','Coat'],legs:['Jeans','Slacks','Cargo'],shoes:['Sneakers','Boots','Loafers']};

export function drawSprite(canvas, look={}){
 const c=canvas.getContext('2d');const val=k=>Number.isInteger(look[k])&&look[k]>=0&&look[k]<options[k].length?look[k]:0;
 const skin=['#f5d3ac','#d0a478','#ad7351','#785044'][val('skin')],hair=['#2b2738','#734833','#d6aa69','#d7d7e5'][val('hairColor')],iris=['#674637','#507aab','#557c64','#858894'][val('eyes')],ink='#282633';
 const rect=(x,y,w,h,col)=>{c.fillStyle=col;c.fillRect(x,y,w,h);};
 const shape=(rows,x,y,p)=>rows.forEach((row,j)=>[...row].forEach((k,i)=>{if(p[k])rect(x+i,y+j,1,1,p[k]);}));
 rect(0,0,64,64,'#808080');rect(16,57,32,2,'#63636a');
 // Original courier: hands behind back, asymmetric boots, swept forelock and high collar.
 rect(20,13,26,22,ink);rect(23,10,20,4,ink);rect(23,15,20,18,skin);rect(42,23,6,5,ink);rect(42,24,4,3,skin);
 rect(21,14,24,5,hair);rect(22,18,5,[5,8,17,5][val('hair')],hair);if(val('hair')===1)rect(35,18,8,4,hair);if(val('hair')===3)rect(19,8,8,7,hair);
 if(val('head')===1){rect(22,10,21,5,'#4a695f');rect(32,15,17,2,'#d0ac65');}if(val('head')===2){rect(21,10,23,4,'#695081');rect(19,14,5,16,'#695081');}
 rect(30,22,5,3,'#fff8ec');rect(39,22,4,3,'#fff8ec');rect(33,22,2,3,iris);rect(41,22,2,3,iris);rect(38,29,4,1,'#9e605a');
 const coat=['#75a6aa','#b86b7c','#bd945b'][val('chest')];rect(24,34,19,14,ink);rect(26,36,15,11,coat);rect(24,35,18,3,coat);rect(30,34,10,2,'#e5c887');rect(23,39,3,7,ink);rect(24,43,2,3,skin);if(val('chest'))rect(34,38,1,9,ink);
 const trouser=['#424e68','#626266','#67704b'][val('legs')];rect(25,47,16,8,ink);rect(26,47,14,4,trouser);rect(26,51,5,4,trouser);rect(36,51,4,4,trouser);if(val('legs')===2)rect(24,50,4,3,'#829063');
 const shoe=['#d9ddd8','#604635','#786083'][val('shoes')];shape(['.####......','########...','###########','###########'],22,54,{'#':ink});rect(25,55,6,2,shoe);rect(35,54,10,4,ink);rect(36,55,8,2,shoe);rect(22,57,11,1,'#dfd1a9');rect(35,57,10,1,'#dfd1a9');
}
