# dynamic-memory-management
Implement our own versions of malloc and free (smalloc and sfree) to manage memory on a process’s heap.


When you add a number to a pointer, you are not necessarily adding that number of bytes. You are advancing by that number of objects of the pointer's type.