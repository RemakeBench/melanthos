#!/bin/bash
# Idempotent pod setup (run ON the pod): C++/CUDA toolchain (nvcc 12.4, g++ 11, cmake, ninja), ffmpeg, rsync.
# Ends with a CUDA self-test; exits 9 if CUDA does not work on this host (then the host is bad: terminate and re-rent).
set -e; export DEBIAN_FRONTEND=noninteractive
dpkg -s cmake ninja-build ffmpeg rsync >/dev/null 2>&1 || { apt-get update -qq >/dev/null; apt-get install -y -qq cmake ninja-build g++ ffmpeg rsync xz-utils >/dev/null; }
grep -q cuda/bin /root/.bashrc || echo 'export PATH=/usr/local/cuda/bin:$PATH' >> /root/.bashrc
export PATH=/usr/local/cuda/bin:$PATH; mkdir -p /root/polis /root/cudatest; cd /root/cudatest
cat > t.cu <<'CU'
#include <cstdio>
__global__ void k(int* o){ *o = 42; }
int main(){ int* d; int h=0; if(cudaMalloc(&d,4)!=cudaSuccess){printf("CUDA FAIL\n");return 9;} k<<<1,1>>>(d); cudaMemcpy(&h,d,4,cudaMemcpyDeviceToHost);
 cudaDeviceProp p; cudaGetDeviceProperties(&p,0); printf("CUDA ok: %s sm_%d%d %.0f GB\n",p.name,p.major,p.minor,p.totalGlobalMem/1e9); return h==42?0:9; }
CU
nvcc -O2 -o t t.cu && ./t || { echo "CUDA does not work on this host"; exit 9; }
echo "pod ready: $(nvcc --version | tail -1), $(g++ --version | head -1), $(cmake --version | head -1)"
