import sys, os, time, argparse; sys.path.insert(0, '.'); import rp
ap = argparse.ArgumentParser(); ap.add_argument('--name', default='dev'); ap.add_argument('--gpu'); ap.add_argument('--cloud', default='COMMUNITY', choices=['COMMUNITY', 'SECURE', 'ALL'])
ap.add_argument('--count', type=int, default=1); ap.add_argument('--disk', type=int, default=80); a = ap.parse_args()
tag = open('tag').read().strip(); pname = tag + a.name
A = 'ssh_addr' if a.name == 'dev' else 'ssh_addr.' + a.name; P = 'pod_id' if a.name == 'dev' else 'pod_id.' + a.name
spent = float(open('ledger').read()) if os.path.exists('ledger') else 0.0
if spent >= 19.4: sys.exit('pod_up: your $20 GPU budget is used up (spent %.2f); not creating a pod' % spent)
def wait_ssh(pid, secs):
    for _ in range(secs // 10):
        for p in rp.pods()['pods']:
            if p['id'] == pid and p.get('runtime'):
                for q in p['runtime']['ports'] or []:
                    if q['privatePort'] == 22 and q['isIpPublic']:
                        open(A, 'w').write(f"{q['ip']} {q['publicPort']}\n"); return True
        time.sleep(10)
    return False
mine = [p for p in rp.pods()['pods'] if p['name'] == pname]
if mine:
    pid = mine[0]['id']; open(P, 'w').write(pid)
    if wait_ssh(pid, 420): print('reusing', pname, pid, mine[0].get('costPerHr'), '$/hr'); sys.exit(0)
    print('existing pod', pid, 'not reachable; terminating it'); rp.terminate(pid)
pub = open(os.path.expanduser('~/.ssh/runpod_models_ed25519.pub')).read().strip()
AMPERE = ('3090', '3080', 'A4000', 'A4500', 'A5000', 'A6000', 'A40', 'A100')
def image(g):
    if any(k in g for k in AMPERE) and 'Ada' not in g: return 'runpod/pytorch:2.4.0-py3.11-cuda12.4.1-devel-ubuntu22.04', None
    return 'runpod/pytorch:2.8.0-py3.11-cuda12.8.1-cudnn-devel-ubuntu22.04', None
tries = [a.gpu] * 3 if a.gpu else ['NVIDIA GeForce RTX 3090', 'NVIDIA RTX A4500', 'NVIDIA GeForce RTX 4090', 'NVIDIA RTX A5000', 'NVIDIA GeForce RTX 3090', 'NVIDIA GeForce RTX 4090']
for g in tries:  # a host that has not exposed ssh within 6 min is dropped and the next one tried
    img, cuda = image(g)
    try:
        r = rp.create(pname, g, img, pub, cloud=a.cloud, disk=a.disk, cuda=cuda, count=a.count)
    except Exception as e:
        print(g, 'unavailable:', str(e)[:160]); time.sleep(5); continue
    pid = r['id']; open(P, 'w').write(pid); print('created', pname, g, 'x%d' % a.count, pid, r.get('costPerHr'), '$/hr', flush=True)
    if wait_ssh(pid, 360): sys.exit(0)
    print('  no ssh after 6 min; terminating', pid, flush=True); rp.terminate(pid)
sys.exit('pod_up: no working host found' + (' for ' + a.gpu + ' (try --cloud SECURE or ALL, or another GPU)' if a.gpu else ''))
