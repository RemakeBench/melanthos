"""Budget guard for the polis project. Terminates every RunPod pod whose name starts with 'polis-' when:
  - account balance falls below FLOOR (start balance 29.98 minus the $20 budget, with $0.50 reserve), or
  - ops/STOP exists, or
  - no render has been requested for IDLE_MIN minutes (ops/last_use mtime).
Logs to ops/guard.log. Run detached; it never exits on its own while pods exist."""
import sys, time, os
D = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, D)
import rp
FLOOR, IDLE_MIN, TAG = 10.48, 120, 'polis-'
log = lambda m: open(os.path.join(D, 'guard.log'), 'a').write(time.strftime('%m-%d %H:%M:%S ') + m + '\n')
log(f'armed floor={FLOOR} idle={IDLE_MIN}min')
while True:
    try:
        me = rp.pods(); bal = me['clientBalance']
        mine = [p for p in me['pods'] if p['name'].startswith(TAG)]
        lu = os.path.join(D, 'last_use')
        idle = (time.time() - os.path.getmtime(lu)) / 60 if os.path.exists(lu) else 0
        why = 'budget floor' if bal < FLOOR else 'STOP file' if os.path.exists(os.path.join(D, 'STOP')) else f'idle {idle:.0f} min' if idle > IDLE_MIN else ''
        open(os.path.join(D, 'balance'), 'w').write(f'{bal:.2f} spent_of_20={29.98 - bal:.2f} pods={len(mine)}\n')
        if why:
            for p in mine:
                log(f"terminating {p['id']} {p['name']} ({why}, balance {bal:.2f})"); rp.terminate(p['id'])
    except Exception as e:
        log('error ' + repr(e)[:200])
    time.sleep(60)
