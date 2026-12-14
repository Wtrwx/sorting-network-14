"""Rebuild the two 19-comparator arm exclusion or replay its last step."""
from ast import literal_eval
from pathlib import Path
import subprocess
import sys
from arms import allarms, name

HERE = Path(__file__).resolve().parent
B = HERE.parent / 'build' / 'six-pairs'


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def run(tool, *args, data=''):
    process = subprocess.run([B/tool, *map(str,args)], input=data, text=True,
                             capture_output=True, check=True)
    (B/(tool+'.log')).write_text(process.stderr)
    return process.stdout, process.stderr


def signature(line):
    g = literal_eval(line)
    require(len(g)==43 and g[:6]==[(i,13-i) for i in range(6)], 'invalid skeleton')
    body = g[6:]
    dual = [(13-b,13-a) for a,b in body]
    return min(name(body,14), name(dual,14))


def replay(front):
    base, _ = run('minimal')
    require(len(base.splitlines())==112, 'unexpected number of minimum cores')
    arms = allarms(base.splitlines())
    require(len(arms)==372 and all(g.count((6,7))==1 for g in arms), 'arm classification')
    filename = B/'arms'
    filename.write_text(''.join(str(g)+'\n' for g in arms))
    print('minimum cores 112, distinguished arms 372, shared gates 1', flush=True)
    raw, detail = run('boxes',filename,filename,0,372,1,50000)
    summary = [x for x in detail.splitlines() if x.startswith('pairs ')][-1].split()
    numbers = dict(zip(summary[::2],summary[1::2]))
    require((numbers['pairs'],numbers['trials'],numbers['ordered'])==
            ('63050','1850148','1023840'), 'interleaving count')
    rows = raw.splitlines()
    require(len(rows)==int(numbers['survive']), 'incomplete first filter')
    data, tail = run('cover',data=raw)
    require(int(tail.splitlines()[-1].split()[1])==len(rows), 'incomplete second filter')
    keep = [int(x.split()[0]) for x in data.splitlines()]
    require(len(keep)==len(set(keep)) and all(1<=i<=len(rows) for i in keep), 'index')
    actual = {signature(rows[i-1]) for i in keep}
    require(actual=={signature(s) for s in front.splitlines()}, 'frontier mismatch')
    print('ordered', numbers['ordered'], 'rectangle survivors', len(rows),
          'cover survivors', len(keep), 'up to duality', len(actual), flush=True)


def truth(line):
    v = literal_eval(line)
    require(len(v)==51, 'control length')
    b = [sum(1<<x for x in range(16384) if (x>>j)&1) for j in range(14)]
    for i,j in v:
        require(0<=i<j<14, 'control syntax')
        b[i],b[j] = b[i]&b[j], b[i]|b[j]
    require(all(not(x&~y) for x,y in zip(b,b[1:])), 'failed control')


def terminal(method,front):
    output,_ = run(method,50,0,data=front)
    tests = 0
    info = []
    for idx,line in enumerate(output.splitlines()):
        row = line.split()
        require(int(row[0])==idx, 'non-contiguous cases')
        fields = {s:int(n) for s,n in zip(row[1::2],row[2::2])}
        require(fields['result']==0 and fields['t']==7, 'witness or incomplete run')
        require(fields['loose']==fields['fallback']==0, 'unexpected slack')
        info.append(fields)
    require(len(info)==30,'incomplete replay')
    counts = tuple(sum(a[k] for a in info) for k in ('bundles','dag','checks'))
    require(counts==((6416,230,6168) if method=='ordered' else (6416,91400,2551680)),
            'terminal count mismatch')
    print(method, 'candidate sets', counts[0], 'orders', counts[1], 'full tests', counts[2],
          'solutions 0', flush=True)
    control,_ = run(method,51,0,data=(HERE/'controls.txt').read_text())
    require(len(control.splitlines())==2, 'missing controls')
    for line in control.splitlines():
        require(line.split()[4]=='1', 'lost known solution')
        truth(line.split()[-1])
    print(method, 'positive controls 2, each verified on 16384 inputs', flush=True)


if __name__=='__main__':
    require(__debug__, 'Python assertions must be enabled')
    front = (HERE/'final-30.txt').read_text()
    require(len({signature(x) for x in front.splitlines()})==30, 'terminal set')
    if '--terminal' in sys.argv:
        terminal('lift',front)
    else:
        replay(front)
    terminal('ordered',front)
