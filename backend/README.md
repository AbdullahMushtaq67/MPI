# MPI MapReduce Framework — PDC-401 Assignment
## Iqra University Islamabad | Spring 2026

---

## Overview

A distributed MapReduce system built with MPI (OpenMPI/MPICH) in C++.  
Supports **Word Count** and **Log Analysis** modes across multiple parallel processes.

---

## Prerequisites

```bash
sudo apt update
sudo apt install -y build-essential openmpi-bin libopenmpi-dev python3
```

---

## Compilation

```bash
mpic++ -O2 -o mapreduce src/main.cpp src/mapper.cpp src/reducer.cpp
```

---

## Generate Datasets

```bash
python3 generate_dataset.py
```

Creates:
- `input.txt` — 50,000 words (~300 KB), for quick tests
- `input_large.txt` — 500,000 words (~3 MB), for benchmarking
- `input_log.txt` — 20,000 log lines, for log analysis mode

---

## Running

### Word Count (4 processes)
```bash
mpirun -np 4 ./mapreduce input_large.txt
```

### Log Analysis (4 processes)
```bash
mpirun -np 4 ./mapreduce input_log.txt --log
```

### Different process counts (benchmarking)
```bash
mpirun -np 2 ./mapreduce input_large.txt
mpirun -np 6 ./mapreduce input_large.txt
mpirun -np 8 ./mapreduce input_large.txt
```

> On a single machine, use `--oversubscribe` if you exceed physical core count:
> `mpirun --oversubscribe -np 8 ./mapreduce input_large.txt`

---

## Output

Results are written to `output.txt` in the current directory, sorted by frequency.

Console shows per-worker progress, total pairs, and timing summary.

---

## Architecture Summary

```
Master (Rank 0)
 ├─ Reads input file
 ├─ Partitions into N chunks (one per worker)
 ├─ Sends chunks via MPI_Send (TAG_WORK)
 ├─ Collects mapped pairs from all workers (TAG_RESULT)
 ├─ Performs Reduce (aggregation)
 └─ Writes output.txt

Workers (Rank 1..N-1)
 ├─ Receive chunk from master
 ├─ Execute Map function (tokenize + emit key-value pairs)
 ├─ Local Combine (mini-reduce to reduce communication size)
 └─ Send combined pairs back to master
```

---

## Optional Extensions Implemented

- **Local Combiner**: each worker does a mini-reduce before sending, cutting communication cost
- **Log Analysis mode**: separate MAP function classifies log lines by severity

---

## File Structure

```
pdc_assignment/
├── src/
│   └── mapreduce_mpi.cpp   ← main source
├── docs/
│   ├── design_document.docx
│   └── report.docx
├── generate_dataset.py     ← dataset generator + benchmark helper
├── README.md
└── output.txt              ← generated after run
```
---
