from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont
from pathlib import Path
root=Path(__file__).parent
bits=[int(x,16) for x in '2bed 6bae 3927 6b6e 79a7 79a4 396b 5bed 7497 124e 5bad 4927 5fed 5f6d 2b6a 6ba4 2b7b 6bad 388e 7492 5b6f 5b6a 5bfd 5aad 5a92 72a7'.split()]
chars='ABCDEFGHIJKLMNOPQRSTUVWXYZ'; cmap={ord(v):v for v in chars};cmap.update({32:'space',46:'period',201:'Eacute'})
points={v:[(k%3,4-k//3) for k in range(15) if bits[i]&(1<<(14-k))] for i,v in enumerate(chars)};points.update({'.notdef':[], 'space':[], 'period':[(1,0)], 'Eacute':points['E']+[(1,6),(2,7)]})
font=FontBuilder(1000,isTTF=True);font.setupGlyphOrder(list(points));font.setupGlyphOrder(['.notdef']+[v for v in points if v!='.notdef']);font.setupCharacterMap(cmap)
g={}
for name, ps in points.items():
 pen=TTGlyphPen(None)
 for x,y in ps:
  a,b=x*100,y*100;pen.moveTo((a,b));pen.lineTo((a,b+99));pen.lineTo((a+99,b+99));pen.lineTo((a+99,b));pen.closePath()
 g[name]=pen.glyph()
font.setupGlyf(g);font.setupHorizontalMetrics({k:(410,0 if not ps else min(x for x,y in ps)*100) for k,ps in points.items()});font.setupHorizontalHeader(ascent=850,descent=-150)
font.setupNameTable({'familyName':'Virgil Display','styleName':'Regular','fullName':'Virgil Display Regular','psName':'VirgilDisplay-Regular','uniqueFontIdentifier':'VirgilDisplay-Regular-1.0','copyright':'Copyright 2026 Virgil Executive Studios','version':'Version 1.0'});font.setupOS2(sTypoAscender=850,sTypoDescender=-150,usWinAscent=850,usWinDescent=150);font.setupPost();font.save(root/'VirgilDisplay.ttf')
with TTFont(root/'VirgilDisplay.ttf') as v:
 assert set(v.getBestCmap())==set(cmap)
 assert v['name'].getDebugName(1)=='Virgil Display'
 print(f'PASS: TrueType reopened, {len(cmap)} codepoints')
