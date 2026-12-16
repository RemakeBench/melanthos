"""Minimal RunPod GraphQL client (REST host does not resolve from this Mac).
Key is read from the macOS keychain inside the process; never printed or put in argv."""
import json, os, subprocess, sys, urllib.request

EP = "https://api.runpod.io/graphql"
UA = "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/128.0 Safari/537.36"


def key():
    k = os.environ.get("RUNPOD_API_KEY", "").strip()
    return k or subprocess.check_output(["security", "find-generic-password", "-a", "runpod-models", "-s",
                                         "com.remakebench.runpod.api", "-w"], stderr=subprocess.DEVNULL).decode().strip()


def gql(q, v=None):
    req = urllib.request.Request(EP, data=json.dumps({"query": q, "variables": v or {}}).encode(),
                                 headers={"Content-Type": "application/json", "Authorization": "Bearer " + key(), "User-Agent": UA})
    with urllib.request.urlopen(req, timeout=60) as r:
        out = json.load(r)
    if out.get("errors"):
        raise RuntimeError(json.dumps(out["errors"])[:800])
    return out["data"]


def prices(min_vram=16):
    d = gql("""{ gpuTypes { id displayName memoryInGb secureCloud communityCloud
      lowestPrice(input:{gpuCount:1}) { minimumBidPrice uninterruptablePrice stockStatus } } }""")
    rows = []
    for g in d["gpuTypes"]:
        lp = g.get("lowestPrice") or {}
        p = lp.get("uninterruptablePrice")
        if p is None or (g.get("memoryInGb") or 0) < min_vram:
            continue
        rows.append((float(p), g["id"], g["memoryInGb"], lp.get("stockStatus"), g["secureCloud"], g["communityCloud"]))
    return sorted(rows)


def pods():
    return gql("{ myself { clientBalance currentSpendPerHr pods { id name desiredStatus costPerHr runtime { uptimeInSeconds ports { ip isIpPublic privatePort publicPort type } } } } }")["myself"]


def create(name, gpu_id, image, pubkey, cloud="ALL", disk=40, ports="22/tcp", env=None, cuda=None, count=1):
    e = [{"key": "PUBLIC_KEY", "value": pubkey}, {"key": "SSH_PUBLIC_KEY", "value": pubkey}] + [{"key": k, "value": v} for k, v in (env or {}).items()]
    q = """mutation($i: PodFindAndDeployOnDemandInput!) { podFindAndDeployOnDemand(input: $i) { id name costPerHr machineId } }"""
    return gql(q, {"i": {"name": name, "gpuTypeId": gpu_id, "gpuCount": count, "cloudType": cloud, "imageName": image,
                         "containerDiskInGb": disk, "volumeInGb": 0, "ports": ports, "env": e, **({"allowedCudaVersions": cuda} if cuda else {})}})["podFindAndDeployOnDemand"]


def terminate(pid):
    return gql("mutation($i: PodTerminateInput!) { podTerminate(input: $i) }", {"i": {"podId": pid}})


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else "pods"
    if cmd == "prices":
        for r in prices(int(sys.argv[2]) if len(sys.argv) > 2 else 16)[:25]:
            print("%.3f/hr  %-38s %3sGB  %-8s secure=%s community=%s" % r)
    elif cmd == "pods":
        print(json.dumps(pods(), indent=1))
    elif cmd == "terminate":
        print(terminate(sys.argv[2]))
