"""Runs only against unique disposable roots under native-tests; never Desktop saves."""
from pathlib import Path
import subprocess,json,hashlib,tempfile,unittest
HERE=Path(__file__).resolve().parent
EXE=HERE.parent/'native'/'bin'/'prolego-engine.exe'
class BridgeTest(unittest.TestCase):
 def setUp(self):
  self.tmp=tempfile.TemporaryDirectory(prefix='fixture-',dir=HERE);self.root=Path(self.tmp.name)/'player space'
 def tearDown(self):self.tmp.cleanup()
 def call(self,*args,root=None,ok=True):
  p=subprocess.run([str(EXE),'--root',str(root or self.root),*map(str,args)],capture_output=True,encoding='utf-8')
  self.assertEqual(p.stderr,'');self.assertEqual(len(p.stdout.splitlines()),1,p.stdout)
  d=json.loads(p.stdout);self.assertEqual(d['ok'],ok,d);self.assertEqual(p.returncode,0 if ok else 1,d);return d
 def files(self):
  return {str(p.relative_to(self.root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in self.root.rglob('*') if p.is_file()} if self.root.exists() else {}
 def reject(self,*args):
  before=self.files();r=self.call(*args,ok=False);self.assertEqual(self.files(),before);return r
 def init(self):return self.call('bank-init',100,50,25)
 def test_empty_is_read_only(self):
  self.assertEqual(self.call('state'),{'ok':True,'bank':None,'month':0,'schedules':[],'portfolio':None});self.assertFalse(self.root.exists())
  self.reject('bank-post','bill','1');self.reject('bank-init','1','2','-1');self.assertFalse(self.root.exists())
 def test_bank_and_rejected_transactions(self):
  self.assertEqual(self.init()['bank'],dict(checkingCents=10000,savingsCents=5000,debtCents=2500,cashCents=15000))
  self.call('bank-post','paycheck','10.01');self.call('bank-post','save','20');d=self.call('bank-post','credit','5')['bank'];self.assertEqual(d,dict(checkingCents=8501,savingsCents=7000,debtCents=2000,cashCents=15501))
  for args in [('bank-post','bill','999'),('bank-post','credit','21'),('bank-post','save','0'),('bank-post','save','1.001'),('bank-post','whatever','1'),('bank-post','paycheck','1e3'),('bank-init','1','2','3'),('bank-post','bill','nan')]:self.reject(*args)
 def test_schedule_preview_advance_persistence(self):
  self.init();self.call('schedule-set',0,'bill',1,0,'125','Rent "home" \\ utility');self.call('schedule-set',0,'paycheck',1,15,'50','Pay é日');s=self.call('state');self.assertEqual(len(s['schedules']),2)
  before=self.files();p=self.call('budget-preview')['preview'];self.assertEqual(self.files(),before);self.assertFalse(p['missed']);self.assertEqual(p['end']['checkingCents'],7500)
  d=self.call('budget-advance');self.assertEqual(d['month'],1);self.assertEqual(d['bank']['checkingCents'],7500);self.assertEqual(self.call('state')['month'],1)
  ident=s['schedules'][0]['id'];self.call('schedule-set',ident,'bill',2,0,0,'Deleted');self.assertEqual(len(self.call('state')['schedules']),1)
 def test_missed_bill_is_not_subtracted(self):
  self.init();self.call('schedule-set',0,'bill',1,0,200,'Too much');p=self.call('budget-preview')['preview'];self.assertTrue(p['missed']);self.assertEqual(p['end']['checkingCents'],10000);self.call('budget-advance');self.assertEqual(self.call('state')['bank']['checkingCents'],10000)
 def test_invalid_schedules_unchanged(self):
  self.init()
  for args in [(0,'bad',1,0,1,'A'),(0,'bill',0,0,1,'A'),(0,'bill',1,1,1,'A'),(0,'bill',29,0,1,'A'),(0,'bill',1,0,-1,'A'),(0,'bill',1,0,1,''),(999,'bill',1,0,1,'A'),(0,'bill',1,0,0,'A'),(0,'bill',1,0,1,'A\nB'),(0,'bill',1,0,1,'a'*33)]:self.reject('schedule-set',*args)
  self.reject('budget-advance')
 def test_portfolio_reference_and_bank_separation(self):
  self.init();bank=(self.root/'bank.ledger').read_bytes();self.call('portfolio-init',10000,'4.5');self.call('portfolio-buy',5000);self.call('portfolio-advance',365);d=self.call('portfolio-sell','all')['portfolio'];self.assertAlmostEqual(d['cash'],10225,places=6);self.assertAlmostEqual(d['pnl'],225,places=6);self.assertEqual((self.root/'bank.ledger').read_bytes(),bank)
  for a in [('portfolio-init',1,2),('portfolio-buy',999999),('portfolio-sell','all'),('portfolio-advance',0),('portfolio-advance',36501),('portfolio-set-apy',26)]:self.reject(*a)
 def test_independent_portfolio_roots(self):
  a=self.root/'portfolios'/'a';b=self.root/'portfolios'/'b';self.call('portfolio-init',200,0,root=a);self.call('portfolio-init',900,5,root=b);self.call('portfolio-buy',100,root=a);self.assertEqual(self.call('portfolio-status',root=b)['portfolio']['cash'],900);self.assertIsNone(self.call('state',root=a)['bank'])
 def test_bad_protocol_and_corrupt_data(self):
  self.reject('unknown');self.reject('state','extra');self.call('state',root=Path('relative'),ok=False)
  self.init();(self.root/'portfolio.ledger').write_text('BAD\n');self.reject('bank-post','paycheck',1)
 def test_pending_and_lock_prevent_write(self):
  self.init();(self.root/'bank.ledger.pending').write_text('recover me');self.reject('bank-post','bill',1);(self.root/'bank.ledger.pending').unlink();(self.root/'bank.ledger.lock').mkdir();self.reject('bank-post','bill',1)
if __name__=='__main__':unittest.main(verbosity=2)
