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
