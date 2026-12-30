# golden_biner.py POHON BINER : golden + galat dijalankan dengan biner paket, paralel
import sys,os,subprocess,glob
from concurrent.futures import ThreadPoolExecutor
P,B=os.path.abspath(sys.argv[1]),os.path.abspath(sys.argv[2]);os.chdir(P)
sumber={}
for d,_,fs in os.walk('examples'):
    for f in fs:
        if f.endswith('.idk'):sumber.setdefault(f[:-4],os.path.join(d,f).replace(os.sep,'/'))
def lf(b):return b.replace(b'\r\n',b'\n')
def jalan(a):
    n,s,galat,h=a
    try:r=subprocess.run([B,s],stdin=subprocess.DEVNULL,capture_output=True,timeout=300)
    except subprocess.TimeoutExpired:return n+' timeout'
    h=lf(open(h,'rb').read())
    if galat:ok=r.returncode!=0 and lf(r.stderr)==h
    else:ok=r.returncode==0 and not r.stderr and lf(r.stdout)==h
    return None if ok else f'{n} kode={r.returncode} {lf(r.stderr)[:160]!r}'
t=[(n,sumber[n],0,p) for p in glob.glob('tests/expected/*.out') for n in [os.path.basename(p)[:-4]]]
t+=[('galat/'+os.path.basename(p)[:-4],p[:-4].replace(os.sep,'/')+'.idk',1,p) for p in glob.glob('tests/galat/*.err')]
with ThreadPoolExecutor(3) as e:h=list(e.map(jalan,t))
g=[x for x in h if x];print(f'{len(t)-len(g)}/{len(t)} lulus');[print('GAGAL',x) for x in g];sys.exit(bool(g))
