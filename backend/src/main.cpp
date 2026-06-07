/**
 * main.cpp — MPI MapReduce Framework
 * Course: PDC-401 Parallel and Distributed Computing
 * Iqra University Islamabad
 *
 * Compile:
 *   mpic++ -O2 -o mapreduce main.cpp mapper.cpp reducer.cpp
 *
 * Run (word count):
 *   mpirun -np 4 ./mapreduce input.txt
 *
 * Run (log analysis):
 *   mpirun -np 4 ./mapreduce input_log.txt --log
 *
 * On single machine with more processes than cores:
 *   mpirun --oversubscribe -np 8 ./mapreduce input_large.txt
 */

#if __has_include(<mpi.h>)
#include <mpi.h>
#else
#include "mpi_intellisense.h"
#endif
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <chrono>
#include <iomanip>

#include "mapper.h"
#include "reducer.h"

// ─── MPI Tags ─────────────────────────────────────────────────────────────
#define MASTER    0
#define TAG_WORK  1   // master → worker: send data chunk
#define TAG_RESULT 2  // worker → master: send mapped pairs
#define TAG_DONE  3   // master → worker: shutdown

// ─── MPI Send/Recv helpers for variable-length strings ────────────────────
void mpiSendString(const std::string& s, int dest, int tag, MPI_Comm comm) {
    int len = (int)s.size();
    MPI_Send(&len, 1, MPI_INT, dest, tag, comm);
    if (len > 0)
        MPI_Send(s.c_str(), len, MPI_CHAR, dest, tag, comm);
}

std::string mpiRecvString(int src, int tag, MPI_Comm comm) {
    int len = 0;
    MPI_Status status;
    MPI_Recv(&len, 1, MPI_INT, src, tag, comm, &status);
    if (len <= 0) return "";
    std::string s(len, '\0');
    MPI_Recv(&s[0], len, MPI_CHAR, src, tag, comm, &status);
    return s;
}

// ─── Split file into N chunks (boundary-safe, no word splitting) ───────────
std::vector<std::string> splitIntoChunks(const std::string& text, int n) {
    std::vector<std::string> chunks(n);
    if (text.empty() || n <= 0) return chunks;
    size_t chunkSize = text.size() / n;
    size_t start = 0;
    for (int i = 0; i < n; ++i) {
        size_t end = (i == n - 1) ? text.size() : start + chunkSize;
        while (end < text.size() && !std::isspace((unsigned char)text[end]))
            ++end;
        chunks[i] = text.substr(start, end - start);
        start = end;
    }
    return chunks;
}

// ═══════════════════════════════════════════════════════════════════════════
//  MASTER
// ═══════════════════════════════════════════════════════════════════════════
void masterProcess(int worldSize, const std::string& inputFile, bool logMode) {
    auto wallStart = std::chrono::high_resolution_clock::now();

    // Read input file
    std::ifstream fin(inputFile);
    if (!fin.is_open()) {
        std::cerr << "[MASTER] ERROR: cannot open file: " << inputFile << std::endl;
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    std::string fileContent((std::istreambuf_iterator<char>(fin)),
                             std::istreambuf_iterator<char>());
    fin.close();

    int numWorkers = worldSize - 1;
    std::cout << "\n[MASTER] File loaded: " << fileContent.size()
              << " bytes | Workers: " << numWorkers << "\n\n";

    // Partition data
    std::vector<std::string> chunks = splitIntoChunks(fileContent, numWorkers);

    // Distribute to workers
    for (int w = 1; w <= numWorkers; ++w) {
        std::cout << "[MASTER] Sending chunk " << w
                  << " (" << chunks[w-1].size() << " bytes) → Rank " << w << "\n";
        mpiSendString(chunks[w-1], w, TAG_WORK, MPI_COMM_WORLD);
    }

    // Collect results (MAP phase output)
    auto shuffleStart = std::chrono::high_resolution_clock::now();
    std::vector<KeyValue> allPairs;
    for (int w = 1; w <= numWorkers; ++w) {
        std::string raw = mpiRecvString(w, TAG_RESULT, MPI_COMM_WORLD);
        auto pairs = deserializePairs(raw);
        allPairs.insert(allPairs.end(), pairs.begin(), pairs.end());
        std::cout << "[MASTER] Received " << pairs.size()
                  << " pairs from Rank " << w << "\n";
    }
    auto shuffleEnd = std::chrono::high_resolution_clock::now();

    // Shutdown workers
    for (int w = 1; w <= numWorkers; ++w) {
        int done = -1;
        MPI_Send(&done, 1, MPI_INT, w, TAG_DONE, MPI_COMM_WORLD);
    }

    // REDUCE phase
    auto reduceStart = std::chrono::high_resolution_clock::now();
    std::map<std::string, int> result = reduce(allPairs);
    auto reduceEnd = std::chrono::high_resolution_clock::now();

    auto wallEnd = std::chrono::high_resolution_clock::now();

    // Write output
    std::ofstream fout("output.txt");
    fout << "=== MapReduce Output (" << (logMode ? "Log Analysis" : "Word Count") << ") ===\n\n";
    std::vector<std::pair<std::string,int>> sorted(result.begin(), result.end());
    std::sort(sorted.begin(), sorted.end(),
              [](const auto& a, const auto& b){ return b.second < a.second; });
    for (const auto& kv : sorted)
        fout << std::left << std::setw(25) << kv.first << kv.second << "\n";
    fout << "\nTotal unique words: " << result.size() << "\n";
    fout.close();

    // Performance summary
    double wallTime    = std::chrono::duration<double>(wallEnd - wallStart).count();
    double shuffleTime = std::chrono::duration<double>(shuffleEnd - shuffleStart).count();
    double reduceTime  = std::chrono::duration<double>(reduceEnd - reduceStart).count();

    std::cout << "\n[MASTER] ============ PERFORMANCE SUMMARY ============\n";
    std::cout << "[MASTER] Total unique words : " << result.size()    << "\n";
    std::cout << "[MASTER] Total mapped pairs : " << allPairs.size()  << "\n";
    std::cout << "[MASTER] Shuffle/collect time: " << std::fixed << std::setprecision(4) << shuffleTime << " s\n";
    std::cout << "[MASTER] Reduce time         : " << reduceTime << " s\n";
    std::cout << "[MASTER] Total wall time      : " << wallTime   << " s\n";
    std::cout << "[MASTER] Results saved to output.txt\n";
    std::cout << "[MASTER] =============================================\n";
}

// ═══════════════════════════════════════════════════════════════════════════
//  WORKER
// ═══════════════════════════════════════════════════════════════════════════
void workerProcess(int rank, bool logMode) {
    while (true) {
        // Peek at next message tag
        MPI_Status probeStatus;
        MPI_Probe(MASTER, MPI_ANY_TAG, MPI_COMM_WORLD, &probeStatus);

        if (probeStatus.MPI_TAG == TAG_DONE) {
            int dummy;
            MPI_Recv(&dummy, 1, MPI_INT, MASTER, TAG_DONE, MPI_COMM_WORLD, &probeStatus);
            std::cout << "[WORKER " << rank << "] Shutdown received. Done.\n";
            break;
        }

        // Receive chunk
        std::string chunk = mpiRecvString(MASTER, TAG_WORK, MPI_COMM_WORLD);
        std::cout << "[WORKER " << rank << "] Got " << chunk.size() << " bytes. Mapping...\n";

        // MAP
        std::vector<KeyValue> pairs = logMode
            ? mapLogAnalysis(chunk)
            : mapWordCount(chunk);

        // LOCAL COMBINE (reduces data sent back to master)
        std::vector<KeyValue> combined = localCombine(pairs);

        std::cout << "[WORKER " << rank << "] " << pairs.size()
                  << " pairs → " << combined.size() << " after combine. Sending...\n";

        // Send to master
        mpiSendString(serializePairs(combined), MASTER, TAG_RESULT, MPI_COMM_WORLD);
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  MAIN
// ═══════════════════════════════════════════════════════════════════════════
int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank, worldSize;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);

    if (worldSize < 2) {
        if (rank == MASTER)
            std::cerr << "Need at least 2 processes (1 master + 1 worker).\n";
        MPI_Finalize();
        return 1;
    }

    // Parse args
    std::string inputFile = "input.txt";
    bool logMode = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--log") logMode = true;
        else                inputFile = arg;
    }

    // Broadcast logMode to all ranks
    int logFlag = logMode ? 1 : 0;
    MPI_Bcast(&logFlag, 1, MPI_INT, MASTER, MPI_COMM_WORLD);
    logMode = (logFlag == 1);

    if (rank == MASTER) {
        std::cout << "=== MPI MapReduce Framework ===\n";
        std::cout << "Mode      : " << (logMode ? "Log Analysis" : "Word Count") << "\n";
        std::cout << "Processes : " << worldSize << "\n";
        std::cout << "Input     : " << inputFile << "\n";
        masterProcess(worldSize, inputFile, logMode);
    } else {
        workerProcess(rank, logMode);
    }

    MPI_Finalize();
    return 0;
}
