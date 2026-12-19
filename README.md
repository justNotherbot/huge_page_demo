# Huge page demo

This is a benchmark of 2mb anonymous huge pages on Linux
Why 2mb?
The probability of allocating a 1gb+ THP on consumer-grade hardware is close to 0 due to fragmentation. If you really want to allocate one, you need to use hugetlbfs, which isn't worth it for most software.
So 2mb pages are the cheapest solution to millions of TLB load-misses. And that's why I chose them for this benchmark.

## Setup

I used [google benchmark](https://github.com/google/benchmark/) and no other 3rd party libraries.
The requesting of memory happens in [paged arena](src/paged_arena.cpp). Warmup generates page faults, which is when all the memory is allocated.
If you run the benchmark, it will ask you to press enter to continue after memory is allocated.
Before pressing enter, verify that huge pages are allocated:
```console
\$ grep AnonHugePages /proc/PID/smaps_rollup
AnonHugePages:    344064 kB
```
You should see exactly 344064 kB. If not, you may need to adjust your [defragmentation settings](https://docs.kernel.org/admin-guide/mm/transhuge.html). I recorded the results with /sys/kernel/mm/transparent_hugepage/defrag set to madvise, but you may need to set it to always.

## Scenarios

The scenarios in this benchmark are ordered/unordered set insert/lookup + array bucket-wise iteration.

## Results

I've recorded 5 samples in the [samples](samples/) directory. There is also a [sample analyzer](samples/sample_analyzer.py), which displays useful statistics.
sample 1 and 2 were generated without random interleaving, so you can look at them manually.
I used the following commands to record the results:
```console
\$ ./hugetlb_bench --benchmark_perf_counters=DTLB_LOAD_MISSES:WALK_COMPLETED:u --benchmark_format=csv
```
```console
\$ ./hugetlb_bench --benchmark_perf_counters=DTLB_LOAD_MISSES:WALK_COMPLETED:u --benchmark_enable_random_interleaving --benchmark_format=csv
```
In a nutshell, I managed to get a 10-15% speedup in all scenarios except bucket-wise iteration - there the deviation of metrics was mainly due to noise.
