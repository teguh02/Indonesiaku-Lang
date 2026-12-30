# katalog.py DOKUMEN BINER : jalankan kasus bagian 4 docs/TESTING di folder kosong
import re,sys,os,subprocess,tempfile,shlex
from concurrent.futures import ThreadPoolExecutor
sys.stdout.reconfigure(encoding='utf-8')
D,B=sys.argv[1],os.path.abspath(sys.argv[2])
t=open(D,encoding='utf-8').read().replace('\r\n','\n')
i=[x.start() for x in re.finditer(r'^<!-- BERSAMA:|^#### ',t,re.M)]
t=t[i[0]:t.rindex('BERSAMA:AKHIR')]
def satu(k):
    id=k.split(' ',1)[0]
    m=re.search(r'^Jalankan `indk ([^`]+)`.*?\*\*Kode keluar: `(\d+)`',k,re.M|re.S)
    berkas=re.findall(r'^Berkas (?:pendukung )?`([^`]+)`[^\n]*:\n+```\w*\n(.*?)\n```',k,re.M|re.S)
    if m and not berkas:
        x=re.search(r'```indonesiaku\n(.*?)\n```',k,re.S)
        if x and x.start()<m.start():berkas=[(shlex.split(m[1])[0],x[1])]
    for x in re.finditer(r'^`([^`]+\.html)`(?: dan `([^`]+)`)?[^\n]*:\n+```\w*\n(.*?\n)```(?:\n+```\w*\n(.*?\n)```)?',k,re.M|re.S):
        berkas.append((x[1],x[3].rstrip('\n')))
        if x[2]:berkas.append((x[2],x[4].rstrip('\n')))
    if not m or not berkas:return id,'LEWAT',''
    def blok(n):
        x=re.search(n+r'[^`]*?:\n+```\w*\n(.*?)\n?```',k,re.S);return x and x[1]
    out,err=blok('stdout yang\\s+diharapkan'),blok('stderr\\s+yang\\s+diharapkan')
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as d:
        for n,i in berkas:
            p=os.path.join(d,n);os.makedirs(os.path.dirname(p),exist_ok=True)
            open(p,'w',encoding='utf-8',newline='\n').write(i+'\n')
        try:r=subprocess.run([B]+shlex.split(m[1]),cwd=d,stdin=subprocess.DEVNULL,capture_output=True,timeout=120)
        except subprocess.TimeoutExpired:return id,'GAGAL','timeout'
    f=lambda b:b.decode('utf-8','replace').replace('\r\n','\n').rstrip('\n')
    o,e=f(r.stdout),f(r.stderr);s=[]
    if r.returncode!=int(m[2]):s.append(f'kode {r.returncode}')
    if out is not None and o!=out.rstrip('\n'):s.append(f'stdout {o[-200:]!r}')
    if err is not None and e!=err.rstrip('\n'):s.append(f'stderr {e[-200:]!r}')
    if err is None and 'stderr kosong' in k and e:s.append(f'stderr {e[-200:]!r}')
    return id,'GAGAL' if s else 'LULUS','; '.join(s)
with ThreadPoolExecutor(3) as x:h=list(x.map(satu,re.split(r'^#### ',t,flags=re.M)[1:]))
n=lambda s:[a for a,b,_ in h if b==s]
print(f"katalog: {len(n('LULUS'))} lulus, {len(n('GAGAL'))} gagal, {len(n('LEWAT'))} lewat: {' '.join(n('LEWAT'))}")
for a,b,c in h:
    if b=='GAGAL':print('GAGAL',a,c)
sys.exit(bool(n('GAGAL')))
