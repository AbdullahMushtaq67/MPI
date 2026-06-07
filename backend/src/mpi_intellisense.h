#pragma once

using MPI_Comm = int;
using MPI_Datatype = int;

struct MPI_Status {
    int MPI_SOURCE;
    int MPI_TAG;
    int MPI_ERROR;
};

inline constexpr MPI_Comm MPI_COMM_WORLD = 0;
inline constexpr MPI_Datatype MPI_INT = 0;
inline constexpr MPI_Datatype MPI_CHAR = 1;
inline constexpr int MPI_ANY_TAG = -1;

inline int MPI_Init(int*, char***) { return 0; }
inline int MPI_Comm_rank(MPI_Comm, int*) { return 0; }
inline int MPI_Comm_size(MPI_Comm, int*) { return 0; }
inline int MPI_Abort(MPI_Comm, int) { return 0; }
inline int MPI_Send(const void*, int, MPI_Datatype, int, int, MPI_Comm) { return 0; }
inline int MPI_Recv(void*, int, MPI_Datatype, int, int, MPI_Comm, MPI_Status*) { return 0; }
inline int MPI_Probe(int, int, MPI_Comm, MPI_Status*) { return 0; }
inline int MPI_Bcast(void*, int, MPI_Datatype, int, MPI_Comm) { return 0; }
inline int MPI_Finalize() { return 0; }