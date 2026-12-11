# dynamic-memory-management
Implement our own versions of malloc and free (smalloc and sfree) to manage memory on a process’s heap.


When you add a number to a pointer, you are not necessarily adding that number of bytes. You are advancing by that number of objects of the pointer's type.

### Case 1: first-fit / no merge:

Overall: 
        Total Memory: 10.00 MB
        Requests: 50000
        Memory Requested: 756.85 MB
        Memory Allocated: 200.77 MB

Success Ratios: 
        Successful Allocations: 25248
        Successful Requests: 50.50%
        Successful Allocation (bytes): 26.53%

Before Heap Overflow (First Failure): 
        Requests: 1559
        Memory Allocated: 23.89 MB
        Free Memory at Failure: 2.28 MB (2333.88 KB)
        Request Size at Failure: 31.00 KB
        Memory Utilization at Failure: 0.77
        Bytes-to-Failure Turnover (BTF): 2.39 x MEM_SIZE

Freelist Length: 
        Final: 3611
        Maximum: 3612

External Fragmentation (1 - L/F): 
        Final: 0.9982
        Maximum: 0.9984

### Case 2: best-fit / no merge (in this, notice the BTF difference from first-fit):

Overall: 
        Total Memory: 10.00 MB
        Requests: 50000
        Memory Requested: 756.33 MB
        Memory Allocated: 464.56 MB

Success Ratios: 
        Successful Allocations: 39054
        Successful Requests: 78.11%
        Successful Allocation (bytes): 61.42%

Before Heap Overflow (First Failure): 
        Requests: 2669
        Memory Allocated: 40.36 MB
        Free Memory at Failure: 2.20 MB (2256.53 KB)
        Request Size at Failure: 29.00 KB
        Memory Utilization at Failure: 0.78
        Bytes-to-Failure Turnover (BTF): 4.04 x MEM_SIZE

Freelist Length: 
        Final: 2757
        Maximum: 2757

External Fragmentation (1 - L/F): 
        Final: 0.9955
        Maximum: 0.9962

### Case 3A: first-fit / merge enabled (in this case notice the fragmentation marker difference from the cases without merge): 

Overall: 
        Total Memory: 10.00 MB
        Requests: 50000
        Memory Requested: 756.64 MB
        Memory Allocated: 756.64 MB

Success Ratios: 
        Successful Allocations: 50000
        Successful Requests: 100.00%
        Successful Allocation (bytes): 100.00%

Before Heap Overflow (First Failure): 
        Requests: 50000
        Memory Allocated: 756.64 MB
        (No failure occurred)

Freelist Length: 
        Final: 95
        Maximum: 99

External Fragmentation (1 - L/F): 
        Final: 0.4557
        Maximum: 0.6010

### Case 3B: best-fit/ merge enabled (in this case notice the fragmentation marker difference from the cases without merge):

Overall: 
        Total Memory: 10.00 MB
        Requests: 50000
        Memory Requested: 760.79 MB
        Memory Allocated: 760.79 MB

Success Ratios: 
        Successful Allocations: 50000
        Successful Requests: 100.00%
        Successful Allocation (bytes): 100.00%

Before Heap Overflow (First Failure): 
        Requests: 50000
        Memory Allocated: 760.79 MB
        (No failure occurred)

Freelist Length: 
        Final: 94
        Maximum: 98

External Fragmentation (1 - L/F): 
        Final: 0.2903
        Maximum: 0.4775


Arena stress test 
Overall: 
        Total Memory: 10.00 MB
        Requests: 50000
        Memory Requested: 784.37 MB
        Memory Allocated: 9.92 MB

Success Ratios: 
        Successful Allocations: 1772
        Successful Requests: 3.54%
        Successful Allocation (bytes): 1.26%

Before Heap Overflow (First Failure): 
        Requests: 413
        Memory Allocated: 6.40 MB
        Free Memory at Failure: 3.59 MB (3676.22 KB)
        Request Size at Failure: 20.17 KB
        Memory Utilization at Failure: 0.64
        Bytes-to-Failure Turnover (BTF): 0.64 x MEM_SIZE

Freelist Length: 
        Final: 79
        Maximum: 80

External Fragmentation (1 - L/F): 
        Final: 0.0083
        Maximum: 0.5757

TINY: 0.0000 (free 999488 bytes, largest 999488 bytes)
SMALL: 0.9540 (free 5216 bytes, largest 240 bytes)
MEDIUM: 0.9242 (free 3168 bytes, largest 240 bytes)

Comparasion: The single heap satisfied every request. The three-arena allocator first failed on request \(414\), even though \(3.59\,\mathrm{MiB}\) remained free. The \(20.17\,\mathrm{KiB}\) request could only use MEDIUM, which had no sufficiently large contiguous block. Free space in the other arenas could not help satisfy it.

The three-arena allocator ended with lower overall fragmentation (\(0.0083\) versus \(0.2903\)). Its per-zone figures explain why. TINY had \(999{,}488\) free bytes in one block, while the largest free block in both SMALL and MEDIUM was only \(240\) bytes. That large TINY block drove down the overall figure even though SMALL and MEDIUM were heavily fragmented (\(0.9540\) and \(0.9242\)).


The two-thread allocator test passed with the global mutex enabled. Both threads verified their allocation contents, the free lists coalesced back to one block per arena, and ThreadSanitizer reported no data races during this run.

I compared global and per-arena locking over eight runs per workload, alternating which build ran first. With one thread per arena, separate locks allowed the workers to allocate concurrently, but median elapsed time increased from \(68.28\,\mathrm{ms}\) to \(95.78\,\mathrm{ms}\). When all three threads used TINY, median elapsed time fell from \(72.99\,\mathrm{ms}\) to \(67.19\,\mathrm{ms}\). Both builds shared one mutex in the TINY workload, so its improvement cannot be attributed to threads using different locks. On this machine, splitting the lock did not improve performance for the mixed workload it was designed to benefit.

